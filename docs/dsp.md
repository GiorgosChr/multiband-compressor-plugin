# Multiband Compressor: DSP reference

Shared building blocks (filters, detector, oversampler, crossovers, linear-phase convolution) live in [plugin-core](https://github.com/GiorgosChr/plugin-core/blob/main/docs/dsp.md); this page covers how the Multiband Compressor uses them. Measurements are in [test-results.md](test-results.md).

## Crossovers

**Minimum phase:** fourth-order Linkwitz-Riley filters in a tree. Every branch passes through the all-pass equivalents of the crossovers it does not meet, so the sum of all bands is an all-pass: flat in level at every band count. Crossover moves are smoothed inside the filter state.

**Linear phase:** each low-pass is an FIR with the Linkwitz-Riley magnitude `1 / (1 + (f/fc)^4)`. Bands are differences of neighbouring low-passes, and the top band is the delayed input minus the rest. Whatever the kernels do, the bands add up to the delayed input exactly.

Changing the band count or the phase mode happens behind a 4 ms dip in level.

## Dynamics

Each band runs the shared detector and gain computer (soft knee after Giannoulis, Massberg and Reiss, JAES 2012). The lowest band has a longer detector fall and hold (10 ms each), which bridges the crests of low notes.

## Mix

The mix is applied inside each band: `x (1 + mix (g - 1))`. Mixing with the unfiltered input instead would comb-filter around every crossover in minimum-phase mode.

## Shared conventions

- Processing is 64 bit, in blocks of at most 64 samples cut on a grid that starts with the stream. Results therefore do not depend on the host's buffer size.
- Parameter changes are smoothed; nothing allocates, locks or waits on the audio thread.
- Bypass crossfades to a dry signal with the same latency.
- Input that is not a finite number is replaced by silence.
