# AETHER-PHASE VII — Binaural Phase Synthesizer (VST3 / AU / Standalone)

Sintetizador polifónico binaural de 16 voces con separación lineal exacta en hercios y estética de rack retro sci-fi años 70 con toques góticos (hierro forjado, latón envejecido, arcos ojivales, perillas de baquelita y osciloscopio CRT dual en tiempo real).

## Características
- **Motor Binaural Estricto (16 voces):** Dos osciladores senoidales puros aislados por canal (L / R) con desplazamiento lineal en hercios (`0.0 – 40.0 Hz`, por defecto `7.0 Hz`).
- **Dos modos de fase:** `CENTERED` ($f - \Delta/2$ | $f + \Delta/2$) y `BASE +d` ($f$ | $f + \Delta$).
- **Afinación de referencia A4:** Ajustable continuamente (`415 – 466 Hz`) con botones rápidos `440 Hz` y `432 Hz`.
- **Presets rápidos de pulso:** `4.5 Hz (DELTA)`, `6.0 Hz (THETA)`, `7.0 Hz (GAIA)`, `10.0 Hz (ALPHA)` y `14.0 Hz (BETA)`.
- **Envolvente ADSR completa + Aether Floor:** Capa opcional de ruido marrón estéreo decorrelado para textura atmosférica analógica.
- **Osciloscopio CRT Dual (L Ámbar / R Jade):** Visualización en tiempo real del batimiento de fase entre ambos canales + lámpara piloto reactiva al nivel RMS.

---

## Cómo compilar el `.vst3` (automático, sin instalar JUCE manualmente)

El archivo `CMakeLists.txt` descarga automáticamente **JUCE 8.0.4** mediante `FetchContent`. Solo necesitas tener instalado **CMake**, **Git** y el compilador de tu sistema (Visual Studio en Windows o Xcode Command Line Tools en macOS).

### En Windows (Visual Studio 2022)
Abre una terminal (PowerShell o CMD) dentro de esta carpeta y ejecuta:
```bat
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
*(O haz doble clic en `build_windows.bat`).*

El plugin compilado aparecerá en:
`build\AetherPhaseVII_artefacts\Release\VST3\Aether-Phase VII.vst3`

Cópialo en `C:\Program Files\Common Files\VST3\` y abre **Reason**.

### En macOS (Apple Silicon o Intel)
Abre la Terminal dentro de esta carpeta y ejecuta:
```bash
chmod +x build_macos.sh
./build_macos.sh
```
El plugin compilado aparecerá en:
- VST3: `build/AetherPhaseVII_artefacts/Release/VST3/Aether-Phase VII.vst3`
- AU: `build/AetherPhaseVII_artefacts/Release/AU/Aether-Phase VII.component`

Cópialo en `/Library/Audio/Plug-Ins/VST3/` y reinicia **Reason**.
