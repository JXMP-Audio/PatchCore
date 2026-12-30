# JX-PHASE — Phaser

The classic sweep for guitar and electric piano: phaser with 4 or 8 stages, and a flanger.

14 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-phase-front.png" alt="JX-PHASE front" height="380"> <img src="img/jx-phase-back.png" alt="JX-PHASE back (sockets)" height="380">

## What it does

A phaser cuts a few narrow notches into the sound and moves them up and down. A flanger does the same with a very short moving delay,
which makes many notches in a row: the jet plane.

## How it works

```mermaid
flowchart LR
  I[IN L / R] --> P[4 or 8 stages, or a delay of 0.1 to 12 ms]
  R[RATE, DEPTH, CENTER] --> P
  P -- FEEDBACK --> P
  P --> M[MIX] --> O[OUT L / R]
  I --> M
```

- The window shows what each frequency gets right now: the left side bright, the right side dim.
- Changing the mode fades over, without a click.

## Quick start

1. A chord sound into **IN L**, **OUT L / R** to the output.
2. PHASER 4, RATE slow, MIX in the middle.
3. Turn FEEDBACK to the right to make it sharper.

## Front panel

| Control | Range | What it does |
|---|---|---|
| RATE | 0.03 … 6 Hz | How fast it sweeps. |
| DEPTH | 0 … 100 % (60) | How far. At 0 it stands still. |
| CENTER | LOW … HIGH (50 %) | Where it sweeps. |
| FEEDBACK | - … + (+30 %) | Sharpens it. To the left hollow, to the right ringing. |
| STEREO | 0 … 100 % (50) | The right side sweeps behind the left one. |
| MIX | DRY … WET (50 %) | Deepest in the middle. |
| MODE | PHASER 4 / PHASER 8 / FLANGER | Soft and classic, richer, or the jet plane. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| IN L | Audio | Left, or mono. |
| IN R | Audio | Right; empty = IN L. |
| RATE CV | CV | Adds to RATE, 10 % per volt. |
| DEPTH CV | CV | Adds to DEPTH, 10 % per volt. |
| CENTER CV | CV | Adds to CENTER, 10 % per volt. |
| OUT L, OUT R | Audio | The stereo output. |

## Everything it can do

- Two phasers and a flanger, mono or stereo in, always stereo out.
- Feedback in both directions: hollow or ringing.
- Sweeps by itself or, with DEPTH at 0, by hand and by CV.
- CV for RATE, DEPTH and CENTER.

## Patch ideas

- **Electric piano:** PHASER 4, RATE 0.3 Hz, FEEDBACK 20 %.
- **Jet on drums:** FLANGER, RATE 0.05 Hz, FEEDBACK 60 %.
- **By hand:** DEPTH 0 and an envelope or LFO into CENTER CV.

## Good to know

- It needs something to cut: bright sounds with many overtones show it best.

## See also

[JX-CHR](jx-chr.md) · [JX-DLY](jx-dly.md) · [JX-REV](jx-rev.md)
