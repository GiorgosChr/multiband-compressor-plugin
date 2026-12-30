# Multiband Compressor

Up to six bands of compression, expansion and upward compression. VST3, Audio Unit, LV2 and standalone, for macOS, Windows and Linux. Part of the [plugins](https://github.com/GiorgosChr/plugins) collection.

![Multiband Compressor](docs/screenshot.png)

[![Build](https://github.com/GiorgosChr/multiband-compressor-plugin/actions/workflows/build.yml/badge.svg)](https://github.com/GiorgosChr/multiband-compressor-plugin/actions/workflows/build.yml)

## Features

- 1 to 6 bands with draggable crossovers
- Each band compresses, expands or compresses upward
- Full controls per band: threshold, ratio, knee, range, attack, release, level
- Minimum-phase crossovers without latency, or linear-phase crossovers
- Lookahead, external sidechain, stereo link
- Bypass, mute and solo per band
- Phase-coherent mix
- Presets, undo, A/B comparison, resizable window, latency-compensated bypass
- 64-bit processing, 44.1 to 192 kHz, no allocations or locks on the audio thread

## Build

You need CMake 3.22 or newer and a C++20 compiler (Xcode 14, Visual Studio 2022 or GCC 11 and newer).

```sh
git clone --recursive --shallow-submodules https://github.com/GiorgosChr/multiband-compressor-plugin.git
cd multiband-compressor-plugin
cmake -B build
cmake --build build --config Release --parallel
```

The plugins appear under `build/multiband-compressor-plugin_artefacts/Release`. Add `-DPC_COPY_PLUGINS=ON` to the first `cmake` command to install them into your user plugin folders as well.

On Linux, install JUCE's dependencies first: `libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev`.

## Test

```sh
./build/multiband-compressor-plugin-tests            # everything, in parallel
./build/multiband-compressor-plugin-tests --filter=CPU
```

The latest recorded run passed 104 of 104 checks. Every measurement, with its limit, is in [docs/test-results.md](docs/test-results.md).

## Documentation

- [Manual](docs/manual.md)
- [Parameters and presets](docs/parameters.md)
- [DSP reference](docs/dsp.md)
- [Measured results](docs/test-results.md)
- [CLAUDE.md](CLAUDE.md): architecture, decisions, known issues, plans

## Licence

The source code in this repository is under the [MIT licence](LICENSE).

It is built with [JUCE](https://juce.com), whose modules are available under the AGPLv3 or a commercial JUCE licence. **Compiled plugins contain JUCE.** Without a commercial JUCE licence, distribute binaries under the terms of the AGPLv3, which includes offering the complete source. See [THIRD_PARTY.md](THIRD_PARTY.md).
