# JX-GRN — Grains

Takes a sound apart into short pieces, grains, and plays many of them over each other: a held cloud, a shimmer, a
stutter. The sound is a sample of yours or whatever comes in live.

20 HP · Effect, sample player · Stereo · [all modules](README.md)

<img src="img/jx-grn-front.png" alt="JX-GRN front" height="380"> <img src="img/jx-grn-back.png" alt="JX-GRN back (sockets)" height="380">

## What it does

A sampler plays a recording from its start to its end. JX-GRN stays at one place of it, as long as you like, and can
change the pitch without changing the time. Move POSITION and you travel through the sound at your own speed.

## How it works

```mermaid
flowchart LR
  F[sample, LOAD] --> S{source}
  I[IN L / R] -->|the last 4 s, FREEZE holds them| S
  S --> G[up to 64 grains: POSITION, SIZE, DENSITY, SPRAY, PITCH] --> W[WIDTH] --> X[MIX] --> O[OUT L / R]
  I --> X
```

- Every grain fades in and out as a bell, so there are no clicks.
- With a cable in IN L or IN R the live sound is the source, otherwise the sample.
- The loudness stays about the same, however many grains there are.

## Quick start

1. Click LOAD and choose a sample, or drop a file on the module. **OUT L / R** to the console.
2. Move POSITION, or drag in the window.
3. SIZE up for a smooth cloud, down for a stutter. A little SPRAY makes it alive.

## Front panel

| Control | Range | What it does |
|---|---|---|
| Window | | The sound, the position (the small triangle) and every grain: above the line its left side, below its right side, the height is its loudness. Click or drag to move POSITION. |
| POSITION | 0 … 100 % (40) | Where the grains are taken from. Live: 100 % is now, 0 % is 4 s ago. |
| SIZE | 10 ms … 1 s (160 ms) | How long a grain is. |
| DENSITY | 1 … 100 per second (20) | How many grains start in a second. |
| SPRAY | 0 … 100 % (10) | Scatters the grains around POSITION (the glow in the window). |
| PITCH | −24 … +24 semitones (0) | Higher or lower, at the same speed. |
| DETUNE | 0 … 100 cents (0) | Each grain is up to this much off. 0 is exactly in tune. |
| REVERSE | 0 … 100 % (0) | How many of the grains play backwards. |
| WIDTH | 0 … 100 % (70) | Spreads the grains between left and right. |
| LOAD | button | Opens a WAV, FLAC, MP3 or OGG file, up to 60 s. It is kept in the patch. |
| FREEZE | button | Holds the last 4 s of the live sound. |
| TEST | button | Plays while held, also without a gate. |
| MIX | 0 … 100 % (100) | The input to the grains. |

Right click → *Clear the sample*.

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| V/OCT | CV | Pitch; 0 V (C4) = as recorded. New grains take it. |
| GATE | Gate | Grains start while it is high; empty = always. |
| IN L, IN R | Audio | Live sound; empty IN R = IN L. |
| POSITION CV, SPRAY CV, WIDTH CV, MIX CV | CV | Add 10 % per volt. |
| SIZE CV, DENSITY CV | CV | Add 10 % of the knob per volt. |
| PITCH CV | CV | Adds 1 semitone per volt. |
| FREEZE | Gate | Holds the live sound while it is high. |
| OUT L, OUT R | Audio | The result, at most ±10 V. |

## Everything it can do

- Up to 64 grains at once, from a sample or from live sound.
- Pitch and time are independent: stretch, freeze or walk through a sound.
- Played from a keyboard with V/OCT and GATE.
- Backwards grains, detuning and a wide stereo picture.
- CV for POSITION, SIZE, DENSITY, SPRAY, PITCH, WIDTH and MIX.

## Patch ideas

- **A pad from one note:** a sample of a harp or a piano, SIZE 400 ms, DENSITY 30, SPRAY 10 %, V/OCT and GATE from
  Host MIDI, then [JX-REV](jx-rev.md).
- **Octave shimmer:** [JX-STR](jx-str.md) into IN L, PITCH +12, POSITION 80 %, REVERSE 30 %, MIX 50 %.
- **Slow journey:** a slow [JX-LFO](jx-lfo.md) into POSITION CV.
- **Stutter:** SIZE 40 ms, DENSITY 12, SPRAY 0, and FREEZE on the beat.

## Good to know

- A grain cannot play what has not sounded yet: near 100 % the live sound comes out about one SIZE late.
- Low DENSITY with short grains leaves gaps on purpose. For an even sound keep DENSITY × SIZE above 2 (20 grains of 100 ms).
- For a sample in tune with the keyboard, it should sound at C4; otherwise set the difference with PITCH.
- The frozen live sound is not saved in the patch, a loaded sample is.

## See also

[JX-SMPL](jx-smpl.md) · [JX-REV](jx-rev.md) · [JX-DLY](jx-dly.md)
