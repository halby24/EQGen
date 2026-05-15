# EQGen

Measure frequency response of VST3 plugins (e.g. SoundID Reference) and export Equalizer APO GraphicEQ profiles.

## How it works

1. Loads a VST3 plugin
2. Sends an impulse signal through the plugin
3. Captures the impulse response (with latency compensation)
4. Performs FFT analysis to compute the frequency response
5. Outputs an Equalizer APO `GraphicEQ` format profile

## Requirements

- Windows (tested on Windows 10/11)
- [Equalizer APO](https://sourceforge.net/projects/equalizerapo/)
- [CMake](https://cmake.org/) 3.22+
- C++17 compiler (MSVC)

## Build

```bash
cmake -B build
cmake --build build --config Release
```

## Usage

```bash
# Basic (uses default SoundID Reference VST3 path)
EQGen

# Show GUI to select a profile manually
EQGen --gui

# Specify VST3 path and output file
EQGen --vst "D:\Plugins\SoundID.vst3" --output headphone_eq.txt

# Apply 1/3 octave smoothing
EQGen --smooth 0.333

# Test flat response (bypass plugin, verify FFT code)
EQGen --test-flat
```

### Options

| Option | Default | Description |
|--------|---------|-------------|
| `--vst <path>` | `C:/Program Files/Common Files/VST3/SoundID Reference VST3 Plugin.vst3` | VST3 plugin path |
| `--output <path>` | `eq_profile.txt` | Output file path |
| `--samplerate <hz>` | `48000` | Sample rate |
| `--blocksize <n>` | `512` | Block size |
| `--irlength <n>` | `65536` | Impulse response length (samples) |
| `--smooth <octaves>` | `0` | Frequency response smoothing width (octaves, 0 = off) |
| `--gui` | off | Show plugin editor for manual profile selection |
| `--help` | | Show help |
| `--test-flat` | off | Bypass plugin and analyze impulse directly (for debugging) |

## Output

The generated file uses Equalizer APO's `GraphicEQ` format with per-channel profiles:

```
Channel: L
Preamp: -2.3 dB
GraphicEQ: 20 -6.30; 21 -6.29; 22 -6.30; ...

Channel: R
Preamp: -2.1 dB
GraphicEQ: 20 -5.62; 21 -5.61; 22 -5.63; ...
```

Add this to your Equalizer APO `config.txt`:

```
Include: eq_profile.txt
```

## Project structure

```
EQGen/
├── Source/
│   ├── Main.cpp                # Entry point & CLI arg parsing
│   ├── PluginHost.h/cpp        # VST3 plugin loading & GUI management
│   ├── ImpulseResponse.h/cpp   # Impulse response capture
│   ├── FrequencyAnalyzer.h/cpp # FFT analysis & octave smoothing
│   └── EQProfileWriter.h/cpp   # Equalizer APO profile export
├── profiles/                   # Generated EQ profiles
├── CMakeLists.txt
└── README.md
```

## License

MIT
