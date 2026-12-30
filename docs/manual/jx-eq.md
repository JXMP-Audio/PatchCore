# JX-EQ — Equalizer

A stereo equalizer with four bands. Drag the points on the display and watch the sound behind the curve.

20 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-eq-front.png" alt="JX-EQ front" height="380"> <img src="img/jx-eq-back.png" alt="JX-EQ back (sockets)" height="380">

## What it does

It makes parts of the sound louder or quieter: less mud in a pad, more bite in a lead, no rumble under a voice. The
bright line is what the bands do together, the filled shape behind it is the sound that comes out.

## How it works

```mermaid
flowchart LR
  I[IN L / R] --> A[1 LOW: shelf or low cut] --> B[2 LOW MID: bell] --> C[3 HIGH MID: bell] --> D[4 HIGH: shelf or high cut] --> L[LEVEL] --> O[OUT L / R]
  G[GAIN 1-4 CV] --> A & B & C & D
  F[FREQ 1-4 CV] --> A & B & C & D
```

- A shelf lifts or lowers everything beyond its frequency, a bell only the surroundings of its frequency.
- A cut takes away everything beyond its frequency, 12 dB per octave.
- With all gains at 0 and both ends on SHELF the sound passes untouched.

## Quick start

1. Sound → **IN L** (and **IN R**), **OUT L / R** to the console.
2. Drag point **2** or **3** up and slide it left and right until you hear the part you do not like.
3. Drag it below the middle line there. Press **ON** to compare.

## The display

| Mouse | What it does |
|---|---|
| Drag a point | Left and right: frequency, up and down: gain. `Ctrl` moves it finely. |
| Wheel over a point | Q: narrower or wider. |
| Double-click a point | Gain back to 0 dB. |

## Front panel

| Control | Range | What it does |
|---|---|---|
| FREQ | 20 Hz … 20 kHz (100, 400, 2500, 8000 Hz) | Where the band works. |
| GAIN | −18 … +18 dB (0) | Louder or quieter there. A CUT does not use it. |
| Q | 0.3 … 12 (0.7, 1, 1, 0.7) | Narrow (right) or wide (left). On a CUT, more Q adds a peak at the edge. |
| CUT / SHELF, left | switch (SHELF) | What band 1 does with the lows. |
| CUT / SHELF, right | switch (SHELF) | What band 4 does with the highs. |
| ON | button (on) | Off lets the sound through untouched. |
| LEVEL | −18 … +18 dB (0) | Loudness after the bands. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| IN L | Audio | Left (or mono) input; a polyphonic cable is summed. |
| IN R | Audio | Right input; empty = IN L. |
| GAIN 1 … 4 | CV | Adds to the gain of the band, 3 dB per volt. |
| FREQ 1 … 4 | CV | Moves the frequency of the band, 1 octave per volt. |
| OUT L, OUT R | Audio | The result, at most ±12 V. |

## Everything it can do

- Four bands with free frequency, gain and Q, drawn by hand in the display.
- Shelf or 12 dB cut at both ends.
- The live spectrum of the result behind the curve.
- ON compares, LEVEL evens out the loudness.
- CV for the gain and the frequency of every band.

## Patch ideas

- **Clean low end:** band 1 on CUT at 80 Hz for everything except the bass and the kick.
- **Room for a voice:** a pad with band 3 at 2.5 kHz, −4 dB, Q 0.8.
- **Slow movement:** [JX-LFO](jx-lfo.md) into FREQ 3 with +8 dB and Q 4: a soft phaser-like sweep.
- **Even drums:** JX-EQ before [JX-CMP](jx-cmp.md) with band 1 on CUT, so the deep notes do not pump the rest.

## Good to know

- Lifting makes the sound louder, and louder always seems better. Turn LEVEL down by about the same amount before you
  compare with ON.

## See also

[JX-CMP](jx-cmp.md) · [JX-FLT](jx-flt.md) · [JX-CONSOLE](jx-console.md)
