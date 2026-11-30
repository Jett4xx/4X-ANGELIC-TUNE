#!/bin/bash
# 4X ANGELIC TUNE - macOS build + install
cd "$(dirname "$0")" || exit 1
command -v cmake >/dev/null || { echo "[!] Install CMake first: brew install cmake"; exit 1; }
command -v git   >/dev/null || { echo "[!] Install Xcode command line tools: xcode-select --install"; exit 1; }

echo "[1/3] Configuring (downloads JUCE the first time, needs internet)..."
cmake -B build -DCMAKE_BUILD_TYPE=Release || exit 1
echo "[2/3] Building..."
cmake --build build --config Release || { echo "[!] Build failed. Send the error text back to Claude."; exit 1; }

echo "[3/3] Collecting + installing..."
rm -rf VST3 && mkdir VST3
cp -R "build/AngelicTune_artefacts/Release/VST3/4X ANGELIC TUNE.vst3" VST3/ 2>/dev/null \
  || cp -R "build/AngelicTune_artefacts/VST3/4X ANGELIC TUNE.vst3" VST3/
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3"
cp -R "VST3/4X ANGELIC TUNE.vst3" "$HOME/Library/Audio/Plug-Ins/VST3/"
echo "DONE. Installed to ~/Library/Audio/Plug-Ins/VST3 and copied to ./VST3"
