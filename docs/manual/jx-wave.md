# JX-WAVE — Wavetable

An oscillator that walks smoothly through a whole family of waves.

14 HP · Sound source · Polyphonic · [all modules](README.md)

<img src="img/jx-wave-front.png" alt="JX-WAVE front" height="380"> <img src="img/jx-wave-back.png" alt="JX-WAVE back (sockets)" height="380">

## What it does

A wavetable is a row of waves, each a little different from the one before. POSITION chooses the place in the row, so turning it changes
the sound without a step: modern basses, moving pads.

## How it works

```mermaid
flowchart LR
  P[V/OCT, OCTAVE, FINE] --> W[the wave at this place]
  T[TABLE] --> W
  A[POSITION + MOVE + CV] --> W
  W --> M[+ SUB] --> L[LEVEL] --> O[OUT]
```

| Table | Waves |
|---|---|
| 1 CLASSIC | sine, triangle, saw, square |
| 2 PULSE | square to a very thin pulse |
| 3 FILTER | a saw behind a filter that opens |
| 4 VOWEL | U, O, A, E, I |
| 5 ORGAN | drawbars pulled one after another |
| 6 FM | a sine bent more and more |
| 7 SYNC | hard sync, rising |

The window shows the table as a landscape; the bright wave is the one you hear.

## Quick start

1. V/OCT from [JX-EDIT](jx-edit.md) or a keyboard into **V/OCT**, **OUT** through a [JX-AMP](jx-amp.md) with an envelope.
2. Turn POSITION.
3. Raise MOVE: it wanders by itself.

## Front panel

| Control | Range | What it does |
|---|---|---|
| POSITION | 0 … 100 % (40) | The place in the table. |
| TABLE | 1 … 7 | The family of waves. |
| SUB | 0 … 100 % (0) | A sine an octave below. |
| MOVE | 0 … 100 % (0) | How far the position wanders by itself. |
| RATE | 0.03 … 6 Hz | How fast it wanders. |
| CV | - … + (0) | How much POSITION CV moves it. |
| OCTAVE | -3 … +3 | Octave. |
| FINE | ±1 semitone | Fine tuning. |
| LEVEL | 0 … 100 % (100) | Output level. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| V/OCT | 1 V/oct, polyphonic | Pitch, 0 V = C4. |
| POSITION CV | CV, polyphonic | Moves POSITION through the CV knob. |
| MOVE CV | CV | Adds to MOVE, 10 % per volt. |
| TABLE CV | CV | Chooses the table, 1 V per table. |
| OUT | Audio, polyphonic | About ±5 V. |

## Everything it can do

- Seven tables, with a smooth way from wave to wave.
- Up to 16 notes at once, each with its own POSITION CV.
- MOVE lets the sound wander without an LFO.
- A sub oscillator an octave below.
- CV for POSITION, MOVE and TABLE.

## Patch ideas

- **Bass:** table 3, SUB 50 %, a short envelope into POSITION CV, CV at +60 %.
- **Pad:** table 4, MOVE 80 %, RATE 0.1 Hz, a long envelope, JX-REV.
- **Organ:** table 5, POSITION is the drawbars.

## Good to know

- It does not alias at any pitch: each wave exists in versions with fewer overtones for high notes.
- All waves are about equally loud.

## See also

[JX-OSC](jx-osc.md) · [JX-FLT](jx-flt.md) · [JX-ENV](jx-env.md)
