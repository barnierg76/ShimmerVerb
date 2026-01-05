# ShimmerVerb

A shimmer reverb VST3/AU plugin for macOS with organic, fluid visuals.

## Build Requirements

- macOS 10.13+
- CMake 3.22+
- Xcode Command Line Tools

## Building

```bash
# Create build directory
mkdir build && cd build

# Configure (fetches JUCE automatically)
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . --config Release

# Plugin will be copied to system plugin folders automatically
```

## Development Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .
```

## Plugin Locations

After building:
- VST3: `~/Library/Audio/Plug-Ins/VST3/ShimmerVerb.vst3`
- AU: `~/Library/Audio/Plug-Ins/Components/ShimmerVerb.component`

## Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Mix | 0-100% | 50% | Dry/wet balance |
| Decay | 0.1-10s | 2.0s | Reverb tail length |
| Shimmer | 0-100% | 30% | Pitch-shifted feedback amount |
| Pitch | -12 to +24 st | +12 st | Shimmer pitch shift |
| Damping | 0-100% | 50% | High frequency absorption |
| Pre-Delay | 0-200ms | 20ms | Initial reflection delay |
| Mod Depth | 0-100% | 20% | Chorus-like modulation depth |
| Mod Rate | 0.1-5Hz | 0.5Hz | Modulation speed |
| Width | 0-100% | 100% | Stereo width |
