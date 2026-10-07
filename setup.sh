#!/bin/bash
# EPHEMERIS — one-shot setup. Run from ~/audio/Ephemeris
set -e

echo "== Ephemeris setup =="

# 1. Sanity checks
command -v cmake >/dev/null || { echo "cmake missing: brew install cmake"; exit 1; }
xcodebuild -version || { echo "Xcode not configured: sudo xcode-select -s /Applications/Xcode.app/Contents/Developer"; exit 1; }

# 2. Git + JUCE submodule (pinned to a stable release)
if [ ! -d .git ]; then git init; fi
if [ ! -d JUCE/.git ]; then
    git submodule add https://github.com/juce-framework/JUCE.git 2>/dev/null || true
    git submodule update --init --recursive
fi
cd JUCE && git fetch --tags && git checkout 8.0.4 && cd ..

# 3. Configure + build (Release)
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j"$(sysctl -n hw.ncpu)"

# 4. Verify the AU registered
echo ""
echo "== auval check =="
auval -v aumi Ephm Jsma || echo "If auval failed, try: killall -9 AudioComponentRegistrar && auval -v aumi Ephm Jsma"

echo ""
echo "Done. Open Logic > software instrument track > MIDI FX slot > Audio Units > JoseMa > Ephemeris"
