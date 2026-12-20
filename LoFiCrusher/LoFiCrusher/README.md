# LoFi Crusher

Plugin de audio (VST3) que degrada el sonido a propósito: distorsión digital, reducción de bits y reducción de sample rate. Funciona en Ableton Live, FL Studio y cualquier DAW que cargue VST3 en Windows.

## Controles

| Control | Qué hace |
|---|---|
| **Bits** | Resolución del audio. 16 = casi limpio, 8 = estilo consola vieja, 1-4 = destrucción total. Acepta decimales. |
| **Sample Rate** | Frecuencia de muestreo de destino (Hz). Mientras más baja, más sonido metálico y "aliasing". |
| **Jitter** | Hace temblar el reloj del sample rate. Suena más roto y menos mecánico. |
| **Drive** | Distorsión digital (saturación) que entra antes del crusher. |
| **Mix** | Mezcla entre el sonido limpio (0%) y el degradado (100%). |
| **Output** | Volumen de salida. El efecto suele subir el volumen, bajalo si hace falta. |

---

## Cómo obtener el plugin (sin instalar programas pesados)

GitHub compila el plugin por vos, en la nube y gratis.

### 1. Crear la cuenta
Entrá a https://github.com/signup y creá una cuenta gratis.

### 2. Crear el repositorio
1. Arriba a la derecha tocá el botón **+** y elegí **New repository**.
2. En *Repository name* escribí `lofi-crusher`.
3. Dejalo en **Public** (es lo más simple y no tiene límites de uso).
4. Tocá **Create repository**.

### 3. Subir los archivos
1. Descomprimí el zip de este proyecto en tu PC.
2. En la página del repositorio nuevo, tocá el link **uploading an existing file**.
3. Abrí la carpeta descomprimida y arrastrá **todo su contenido** (no el zip) a la ventana del navegador. Incluí las carpetas `Source`, `.github` y `copia-workflow`, y los archivos sueltos.
4. Esperá a que termine de cargar, bajá y tocá **Commit changes**.

> **Ojo con la carpeta `.github`:** a veces el navegador no la sube. Si después no aparece la pestaña de compilación (paso 4), creá el archivo a mano: **Add file → Create new file**, escribí el nombre `.github/workflows/build.yml` (con las barras, GitHub crea las carpetas solo) y pegá adentro el contenido del archivo `copia-workflow/build.yml`. Después **Commit changes**.

### 4. Esperar la compilación
1. Entrá a la pestaña **Actions** del repositorio.
2. Si te pide habilitar los workflows, aceptá.
3. Vas a ver **Build Windows VST3** corriendo (círculo amarillo). La primera vez tarda entre 10 y 20 minutos. Cuando termina, aparece un tilde verde.
4. Si no arrancó solo: tocá **Build Windows VST3** a la izquierda → **Run workflow**.

### 5. Descargar el plugin
1. Entrá a la compilación que terminó (tilde verde).
2. Bajá hasta la sección **Artifacts** y descargá **LoFiCrusher-Windows**.
3. Descomprimí el zip. Adentro está `LoFi Crusher.vst3` (y un `.exe` para probarlo solo, sin DAW).

> Si Windows bloquea el zip descargado: clic derecho → Propiedades → tildá **Desbloquear** → Aceptar.

### 6. Instalar
Copiá la carpeta `LoFi Crusher.vst3` a:

```
C:\Program Files\Common Files\VST3
```

### 7. Usarlo en tu DAW
- **Ableton Live:** Preferencias → Plug-ins → activá **Use VST3 Plug-in System Folders** y tocá **Rescan**. Aparece en Plug-ins → VST3.
- **FL Studio:** Options → Manage plugins → **Find installed plugins** (con "Verify plugins" activado). Después buscalo en un slot de efectos (Mixer → Select → More plugins, o en el Plugin database → Installed → Effects).

---

## Cómo cambiar el sonido más adelante
Todo el procesado está en `Source/PluginProcessor.cpp`, dentro de `processBlock`. Si editás el archivo en GitHub (ícono del lápiz → Commit), se vuelve a compilar solo y tenés un plugin nuevo en Actions.
