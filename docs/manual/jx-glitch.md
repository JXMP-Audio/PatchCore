# JX-GLITCH — Glitch

Cuts the sound into slices on the beat and plays some of them wrong.

14 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-glitch-front.png" alt="JX-GLITCH front" height="380"> <img src="img/jx-glitch-back.png" alt="JX-GLITCH back (sockets)" height="380">

## What it does

Every slice either passes as it is, stutters, plays backwards, runs at half speed or is cut in half. Which slice gets what is a pattern,
so it can repeat every bar and become a rhythm.

## How it works

```mermaid
flowchart LR
  I[IN L / R] --> B[the last 10 s]
  T[CLOCK or the transport] --> S[slices: SLICE]
  S --> C{CHANCE}
  C -- no --> O[OUT L / R]
  C -- yes --> A[REPEAT, REVERSE, SLOW or CUT] --> O
  B --> A
```

- All changes are cross-faded, so nothing clicks.

## The window

Every box is one slice of the bar, from left to right. The bright box is the one that plays now.

| Icon | Colour | Name | What happens to the slice | Knob |
|---|---|---|---|---|
| <img src="img/jx-glitch-pass.svg" alt="Untouched"> | green | Untouched | The slice passes as it is. | CHANCE |
| <img src="img/jx-glitch-repeat.svg" alt="Repeat"> | yellow | Repeat | It stutters: its beginning plays two or four times. | REPEAT |
| <img src="img/jx-glitch-reverse.svg" alt="Reverse"> | blue | Reverse | The slice before plays backwards. | REVERSE |
| <img src="img/jx-glitch-slow.svg" alt="Slow"> | violet | Slow | It runs at half speed, an octave lower. | SLOW |
| <img src="img/jx-glitch-cut.svg" alt="Cut"> | red | Cut | Its second half is silent. | CUT |

The icons change when you turn CHANCE or one of the four knobs, or press **NEW**.

## Quick start

1. Drums into **IN L**, **OUT L / R** to the output.
2. Press play, or patch x4 of [JX-CLK](jx-clk.md) into **CLOCK**.
3. Raise CHANCE, press **NEW** until you like the pattern.

## Front panel

| Control | Range | What it does |
|---|---|---|
| CHANCE | 0 … 100 % (40) | How many slices are played wrong. |
| SLICE | 1/2, 1/4, 1/8, 1/16 (1/8) | Length of a slice. |
| PATTERN | 1, 2, 4 bars, FREE | When the same glitches come again. FREE = never. |
| REPEAT | 0 … 100 % (100) | How often a slice stutters. |
| REVERSE | 0 … 100 % (50) | How often the slice before is played backwards. |
| SLOW | 0 … 100 % (40) | How often a slice runs at half speed. |
| CUT | 0 … 100 % (40) | How often the second half is silent. |
| MIX | 0 … 100 % (100) | Dry to glitched. |
| NEW | button | Rolls another pattern. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| IN L | Audio | Left, or mono. |
| IN R | Audio | Right; empty = IN L. |
| CLOCK | Trigger | A pulse every 1/16. Empty = the transport; when that stands, its own clock at the same tempo. |
| CHANCE CV | CV | Adds to CHANCE, 10 % per volt. |
| NEW | Trigger | Rolls another pattern. |
| OUT L, OUT R | Audio | The stereo output. |

## Everything it can do

- Four kinds of glitches, mixed in any proportion.
- Slices from 1/2 to 1/16 in time with the transport or a clock cable.
- A pattern that comes back after 1, 2 or 4 bars, or never.
- NEW rolls another pattern, also from a trigger.
- CV for CHANCE, so glitches can come only where you want them.

## Patch ideas

- **Fill at the end of a phrase:** CHANCE 0 and a gate on the last beat into CHANCE CV.
- **Broken melody:** an arpeggio, SLICE 1/16, only REVERSE and SLOW up.
- **Always different:** /16 of JX-CLK into NEW.

## Good to know

- REPEAT, REVERSE, SLOW and CUT are shares: with only one of them up, every glitch is that one.
- The pattern is saved with the patch.

## See also

[JX-CLK](jx-clk.md) · [JX-DRM](jx-drm.md) · [JX-LOOP](jx-loop.md)
