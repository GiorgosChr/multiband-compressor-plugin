# Multiband Compressor: manual

Up to six bands of compression, expansion and upward compression. See [parameters.md](parameters.md) for all ranges and defaults.

![Multiband Compressor](screenshot.png)

## Bands

| Gesture on the graph | Effect |
|---|---|
| Click a band | Select it; the knobs below follow |
| Drag a divider | Move the crossover |
| Drag a band up or down | Its level (Cmd/Ctrl for fine steps) |
| Double-click, or right-click > Split | Split the band there |
| Scroll wheel | Zoom the level scale |
| Right-click > Remove band | Merge it with its neighbour |

The coloured line is a band's level, the red line shows it with the momentary gain change.

## Modes

| Mode | Acts when the band is | Effect |
|---|---|---|
| Compress | above the threshold | Turns loud parts down |
| Expand | below the threshold | Turns quiet parts further down (hiss, bleed) |
| Upward | below the threshold | Turns quiet parts up; fades out below -70 dBFS so that silence stays silent |

**Range** limits how far the gain may move. **Bypass band** keeps the band in the signal unprocessed; **Mute** removes it; **Solo** plays it alone.

## Crossovers

**Minimum phase** (Linkwitz-Riley, 24 dB/oct) has no latency. The sum of all bands has a perfectly flat level but its phase turns around each crossover. **Linear phase** adds up to exactly the input, at the cost of latency (128 ms at 48 kHz) and possible pre-ringing on hard transients.

## Tips

- Start with two or three bands. Every crossover is a place where dynamics can pull the tone apart.
- Djent guitars: one band below about 190 Hz with a fast attack holds palm mutes together while the rest stays open.
- On a mix keep ranges at 3 to 4 dB.

## The window

| Control | Effect |
|---|---|
| Preset menu, `<` `>` | Factory presets, your own presets, save, show the preset folder |
| Undo, Redo | Parameter changes |
| A / B, Copy | Two complete settings to compare; Copy sends the current one to the other slot |
| Bypass | Click-free, with the delay kept, so the timing never jumps |
| Knobs | Drag, or type into the value; double-click resets |
| Level meters | Left input, right output, with peak hold; click to reset |
| Bottom right corner | Resizes the window; the size is saved with the project |

Hover over a control for an explanation.
