# Multiband Compressor (multiband-compressor-plugin)

Up to six bands of compression, expansion and upward compression. One of nine plugins built on [plugin-core](https://github.com/GiorgosChr/plugin-core); the collection, development guides and Claude Code skills are in [plugins](https://github.com/GiorgosChr/plugins).

Keep this file, `docs/manual.md` and `docs/dsp.md` in step with the code. `docs/test-results.md`, `docs/parameters.md` and `docs/screenshot.png` are generated; never edit them by hand.

## Architecture

| File | Contents |
|---|---|
| `source/Processor.h`, `.cpp` | parameters, presets, band loop |
| `source/Editor.h`, `.cpp` | band graph, transfer curve, band panel |
| `tests/Tests.cpp` | Plugin-specific measurements, screenshot settings, list of transparent settings |
| `CMakeLists.txt` | One `pc_add_plugin` call |
| `libs/plugin-core` | Submodule: DSP, `PluginBase`, UI kit, test harness, `pc_add_plugin` |
| `libs/JUCE` | Submodule, pinned to 9.0.7 |

`Processor` derives from `pc::PluginBase` and overrides `prepare`, `clear`, `render`, `latency`, `maxLatency` and `createEditor`. The base class handles buses, state, presets, undo, A/B, bypass, metering and the 64-sample grid. `render()` works in place on at most 64 samples of 64-bit audio.

The plugin has an optional stereo sidechain bus; `render()` receives it as the second argument, or null when the host leaves it unconnected.

Parameters are declared in `layout()` at the top of `Processor.cpp` and read through `pc::ParamRef`. **IDs and choice orders are part of saved projects: append, never rename or reorder.** The plugin code `Mbcp` and manufacturer code `Gchr` must not change either.

`Editor` derives from `pc::EditorBase`. Its constructor must call `open()` as the last statement.

## DSP

### Crossovers

**Minimum phase:** fourth-order Linkwitz-Riley filters in a tree. Every branch passes through the all-pass equivalents of the crossovers it does not meet, so the sum of all bands is an all-pass: flat in level at every band count. Crossover moves are smoothed inside the filter state.

**Linear phase:** each low-pass is an FIR with the Linkwitz-Riley magnitude `1 / (1 + (f/fc)^4)`. Bands are differences of neighbouring low-passes, and the top band is the delayed input minus the rest. Whatever the kernels do, the bands add up to the delayed input exactly.

Changing the band count or the phase mode happens behind a 4 ms dip in level.

### Dynamics

Each band runs the shared detector and gain computer (soft knee after Giannoulis, Massberg and Reiss, JAES 2012). The lowest band has a longer detector fall and hold (10 ms each), which bridges the crests of low notes.

### Mix

The mix is applied inside each band: `x (1 + mix (g - 1))`. Mixing with the unfiltered input instead would comb-filter around every crossover in minimum-phase mode.

## Technical decisions

- One crossover slope (24 dB/oct) only: it is the one that sums flat in both modes.
- Band-count changes are masked by a short dip rather than by running two filter banks.
- Nothing from ZL-Audio's (A)GPL code is reused, so that this source can be MIT.

## Dependencies

JUCE 9.0.7 (AGPLv3 or commercial) and plugin-core (MIT, includes the Inter typeface under OFL 1.1). See `THIRD_PARTY.md`.

## Build

```sh
git submodule update --init            # not --recursive
cmake -B build && cmake --build build --config Release --parallel
```

When the plugin is part of the `plugins` workspace, that build supplies JUCE and plugin-core, and the submodules here stay empty.

## Testing

```sh
./build/multiband-compressor-plugin-tests                       # all cases, each in its own process; CPU cases last, alone
./build/multiband-compressor-plugin-tests --filter=CPU          # cases whose name contains the text
./build/multiband-compressor-plugin-tests --no-timing           # on shared machines: CPU figures without limits
./build/multiband-compressor-plugin-tests --report=docs/test-results.md
./build/multiband-compressor-plugin-tests --parameters=docs/parameters.md
./build/multiband-compressor-plugin-tests --screenshot=docs/screenshot.png
PC_RECORDINGS=~/some/audio ./build/multiband-compressor-plugin-tests     # adds real recordings, every preset
```

A failing measurement is a bug until proven otherwise: fix the code, or show that the expectation was wrong and write down why. Do not widen a limit to make a test pass.

## Actual results

2026-12-30, Apple Silicon, macOS: **104 of 104 checks passed**. pluginval 1.0.4 (VST3, strictness 10) and `auval -strict` (AU) passed. Selected figures; the full list is in `docs/test-results.md`:

| Measurement | Result |
|---|---|
| Minimum phase, 6 bands, 44.1 kHz: deviation from 0 dB, 20 Hz - 20 kHz | 2.28e-13 dB |
| Linear phase, 6 bands, 44.1 kHz: difference to the delayed input | -200.000 dBFS |
| Minimum phase: 50 Hz at -10 dBFS, threshold -30, 4:1 | -14.799 dB |
| Minimum phase, two crossovers sweeping +/- 1 octave: residue above 3 kHz | -121.843 dBFS |
| Two to five bands while playing: largest sample step (the tone itself: 0.004) | 0.005 |
| Stereo, 48 kHz: share of one core | 1.150 % |
| default settings, stereo, 48 kHz: share of one core | 0.632 % |
| default settings, stereo, 192 kHz: share of one core | 2.545 % |

## Known issues

- Minimum-phase crossovers rotate phase even with all bands idle. Use linear phase, or one band, when that matters.
- Binaries are not signed or notarised.

## Development history

- 1.0.0 (December 2026): first version.

## Future tasks

- Per-band mid/side
- Per-band sidechain source
- Variable crossover slopes
