#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

if [ ! -d "JUCE" ]; then
    echo "JUCE not found. Cloning JUCE framework..."
    git clone --depth 1 --branch 7.0.9 https://github.com/juce-framework/JUCE.git JUCE
fi

BUILD_TYPE="${1:-Release}"
echo "Building AI VST Plugin ($BUILD_TYPE)..."

mkdir -p build
cd build

cmake .. -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build . --config "$BUILD_TYPE" -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

echo ""
echo "Build complete!"
echo ""
echo "Plugin locations:"

if [ -d "AIVST_artefacts/$BUILD_TYPE/VST3" ]; then
    echo "  VST3: $(pwd)/AIVST_artefacts/$BUILD_TYPE/VST3/"
    ls -la "AIVST_artefacts/$BUILD_TYPE/VST3/" 2>/dev/null || true
fi

if [ -d "AIVST_artefacts/$BUILD_TYPE/AU" ]; then
    echo "  AU: $(pwd)/AIVST_artefacts/$BUILD_TYPE/AU/"
    ls -la "AIVST_artefacts/$BUILD_TYPE/AU/" 2>/dev/null || true
fi

if [ -d "AIVST_artefacts/$BUILD_TYPE/Standalone" ]; then
    echo "  Standalone: $(pwd)/AIVST_artefacts/$BUILD_TYPE/Standalone/"
    ls -la "AIVST_artefacts/$BUILD_TYPE/Standalone/" 2>/dev/null || true
fi

echo ""
echo "To install the VST3 plugin:"
echo "  Linux:   cp -r AIVST_artefacts/$BUILD_TYPE/VST3/*.vst3 ~/.vst3/"
echo "  macOS:   cp -r AIVST_artefacts/$BUILD_TYPE/VST3/*.vst3 ~/Library/Audio/Plug-Ins/VST3/"
echo "  Windows: Copy to C:\\Program Files\\Common Files\\VST3\\"
