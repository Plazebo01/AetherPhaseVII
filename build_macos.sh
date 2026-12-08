#!/bin/bash
set -e
echo "=== Configurando Aether-Phase VII (descargando JUCE 8.0.4)... ==="
cmake -B build -DCMAKE_BUILD_TYPE=Release
echo "=== Compilando VST3, AU y Standalone en modo Release... ==="
cmake --build build --config Release -j$(sysctl -n hw.ncpu)
echo ""
echo "=== LISTO! Tu VST3 esta en: ==="
echo "build/AetherPhaseVII_artefacts/Release/VST3/Aether-Phase VII.vst3"
