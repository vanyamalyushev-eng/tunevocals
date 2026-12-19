# tunevocals

Windows x64 VST3 vocal processor built with JUCE 8.

## Build

```powershell
cmake -S . -B build -A x64 "-DJUCE_DIR=C:/JUCE"
cmake --build build --config Release --parallel
```

The GitHub Actions workflow builds the VST3 and Windows installer automatically.
