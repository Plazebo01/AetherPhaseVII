@echo off
echo === Configurando Aether-Phase VII (descargando JUCE 8.0.4)... ===
cmake -B build -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 pause & exit /b %errorlevel%

echo === Compilando VST3 y Standalone en modo Release... ===
cmake --build build --config Release
if %errorlevel% neq 0 pause & exit /b %errorlevel%

echo.
echo === LISTO! Tu VST3 esta en: ===
echo build\AetherPhaseVII_artefacts\Release\VST3\Aether-Phase VII.vst3
pause
