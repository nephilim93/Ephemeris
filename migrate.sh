#!/bin/bash
# EPHEMERIS restructure migration. Run from ~/audio/Ephemeris
# Assumes the restructure zip was unzipped into ./restructure/
set -e

echo "== Ephemeris restructure =="

if [ ! -d restructure ]; then
    echo "Expected ./restructure directory. Unzip the archive here first."
    exit 1
fi

# 1. Remove old layout (git has the history if we ever want it back)
rm -rf Source CMakeLists.txt build

# 2. Move new layout into place
mv restructure/CMakeLists.txt .
mv restructure/engine .
mv restructure/plugin .
rmdir restructure

# 3. Fresh configure + build
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j"$(sysctl -n hw.ncpu)"

# 4. Validate
auval -v aumi Ephm Jsma | tail -3

echo ""
echo "Done. Same plugin, new bones. Commit with:"
echo "  git add -A && git commit -m 'restructure: portable engine/ + plugin/ split'"
