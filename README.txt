4X ANGELIC TUNE  -  VST3 pitch-correction plugin for FL Studio
================================================================

WHAT'S IN THIS FOLDER
  Source/              the plugin code
  CMakeLists.txt       build file (downloads JUCE automatically)
  build_windows.bat    builds the plugin on Windows
  install_windows.bat  copies it where FL Studio finds it (run as administrator)
  build_mac.sh         builds + installs on macOS
  VST3/                appears after building: your finished "4X ANGELIC TUNE.vst3"

I could not build the finished .vst3 file for you inside this chat (no compiler or internet
access here), so you run the build once on your computer. It is two double-clicks.

WINDOWS - ONE-TIME SETUP (free)
  1. Visual Studio 2022 Community (or "Build Tools for Visual Studio 2022")
     https://visualstudio.microsoft.com/downloads/
     -> tick the "Desktop development with C++" workload.
  2. CMake   https://cmake.org/download   (tick "Add CMake to the PATH")
  3. Git     https://git-scm.com/download/win

WINDOWS - BUILD + INSTALL
  1. Double-click build_windows.bat   (needs internet the first time; takes a few minutes)
  2. Right-click install_windows.bat -> Run as administrator
  3. FL Studio: Options > Manage plugins > "Find installed plugins" (Start scan)
  4. Add "4X ANGELIC TUNE" as an effect on a vocal (Mixer insert slot > Select > 4X ANGELIC TUNE).

MAC
  Install Xcode command line tools and CMake (brew install cmake), then run ./build_mac.sh

IF THE BUILD SHOWS AN ERROR
  Copy the red error text and send it back to Claude - this code has not been compiled
  yet, so a small fix may be needed on the first build.

HOW TO USE
  Piano keys ......... click to allow / forbid notes (live note glows). Key/Scale menus set them for you.
  Tabs ............... HEAVEN (reverb / shimmer / air), EXPERIMENTAL (warp / crush / robot),
                       MELODIC (4X TUNE harmonies / spread / drift). Each tab has its own colours.
  Tab Preset ......... Default or Midnight sound for the current tab.
  Colour ............. Heaven, Melodic, Experimental, Midnight palettes.
  Pitch .............. shift the voice -12..+12 semitones (double-click = 0).
  Speed / Amount ..... retune time (0 = robot tune) / how hard notes snap.
  Note Stabilizer .... holds a note until you really move to the next one.
  Formant Lock ....... keeps the natural voice character when pitch moves; the Formant knob then
                       changes the voice character without changing the note.
  Orb ................ drag for Doubler width (left-right) and mix (up-down).
  Tuning (A) ......... reference pitch, 430-450 Hz.
