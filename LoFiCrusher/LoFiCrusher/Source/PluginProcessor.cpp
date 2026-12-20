#include "PluginProcessor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout LoFiCrusherAudioProcessor::createLayout()
{
    using namespace juce;

    AudioProcessorValueTreeState::ParameterLayout layout;

    // Bits: 16 = casi limpio, 1 = destruccion total. Acepta decimales (crush "suave").
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "bits", 1 }, "Bits",
        NormalisableRange<float> (1.0f, 16.0f, 0.01f), 8.0f,
        AudioParameterFloatAttributes().withLabel ("bit")));

    // Sample rate de destino: mientras mas bajo, mas aliasing / sonido metalico.
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "rate", 1 }, "Sample Rate",
        NormalisableRange<float> (500.0f, 48000.0f, 1.0f, 0.35f), 12000.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    // Jitter: hace que el "reloj" del sample rate tiemble, mas roto y menos mecanico.
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "jitter", 1 }, "Jitter",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    // Drive: distorsion digital (saturacion tipo tanh) antes del crusher.
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "drive", 1 }, "Drive",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "output", 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

//==============================================================================
LoFiCrusherAudioProcessor::LoFiCrusherAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout())
{
    bitsParam   = apvts.getRawParameterValue ("bits");
    rateParam   = apvts.getRawParameterValue ("rate");
    jitterParam = apvts.getRawParameterValue ("jitter");
    driveParam  = apvts.getRawParameterValue ("drive");
    mixParam    = apvts.getRawParameterValue ("mix");
    outputParam = apvts.getRawParameterValue ("output");
}

//==============================================================================
void LoFiCrusherAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;

    const double rampSeconds = 0.03;
    driveSmoothed.reset (sampleRate, rampSeconds);
    mixSmoothed.reset (sampleRate, rampSeconds);
    outputSmoothed.reset (sampleRate, rampSeconds);

    driveSmoothed.setCurrentAndTargetValue (driveParam->load() / 100.0f);
    mixSmoothed.setCurrentAndTargetValue (mixParam->load() / 100.0f);
    outputSmoothed.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    int seed = 1234;
    for (auto& ch : channels)
    {
        ch.held = 0.0f;
        ch.counter = 0.0f;
        ch.period = 1.0f;
        ch.rng.setSeed (seed++);
    }
}

bool LoFiCrusherAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

//==============================================================================
void LoFiCrusherAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = juce::jmin (buffer.getNumChannels(), (int) channels.size());

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // --- Parametros de este bloque ---
    const float bits     = bitsParam->load();
    const float targetHz = rateParam->load();
    const float jitter   = jitterParam->load() / 100.0f;

    // Cantidad de niveles de cuantizacion: bits=8 -> 128 pasos por lado
    const float halfLevels = std::pow (2.0f, bits - 1.0f);

    // Cada cuantas muestras del host se toma una nueva muestra (minimo 1 = sin reduccion)
    const float basePeriod = juce::jmax (1.0f, (float) (currentSampleRate / (double) targetHz));

    driveSmoothed.setTargetValue  (driveParam->load() / 100.0f);
    mixSmoothed.setTargetValue    (mixParam->load() / 100.0f);
    outputSmoothed.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    for (int i = 0; i < numSamples; ++i)
    {
        const float driveAmount = driveSmoothed.getNextValue();
        const float mix         = mixSmoothed.getNextValue();
        const float outGain     = outputSmoothed.getNextValue();

        // Drive 0% = casi lineal (g=0.1) ... 100% = saturacion fuerte (g=30)
        const float g       = 0.1f * std::pow (300.0f, driveAmount);
        const float gNorm   = 1.0f / std::tanh (g);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& state = channels[(size_t) ch];
            float* data = buffer.getWritePointer (ch);

            const float dry = data[i];

            // 1) Distorsion digital (saturacion)
            const float driven = std::tanh (dry * g) * gNorm;

            // 2) Reduccion de sample rate (sample & hold, con jitter opcional)
            state.counter += 1.0f;
            if (state.counter >= state.period)
            {
                state.counter -= state.period;

                // 3) Reduccion de bits (cuantizacion)
                state.held = std::round (driven * halfLevels) / halfLevels;

                const float wobble = 1.0f + jitter * (state.rng.nextFloat() * 2.0f - 1.0f) * 0.8f;
                state.period = juce::jmax (1.0f, basePeriod * wobble);
            }

            // 4) Mezcla seco/mojado y volumen de salida
            data[i] = (dry * (1.0f - mix) + state.held * mix) * outGain;
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* LoFiCrusherAudioProcessor::createEditor()
{
    // Interfaz generica de JUCE: muestra un slider por cada parametro.
    return new juce::GenericAudioProcessorEditor (*this);
}

void LoFiCrusherAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void LoFiCrusherAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LoFiCrusherAudioProcessor();
}
