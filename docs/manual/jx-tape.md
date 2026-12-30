# JX-TAPE — Tape

An old tape machine: warm, a little unsteady, and it can be stopped.

14 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-tape-front.png" alt="JX-TAPE front" height="380"> <img src="img/jx-tape-back.png" alt="JX-TAPE back (sockets)" height="380">

## What it does

The sound goes through a tape that saturates, runs unevenly and has lost some of its top. STOP switches the motor off: the pitch falls
until the sound stands still.

## How it works

```mermaid
flowchart LR
  I[IN L / R] --> D[DRIVE: the tape saturates]
  D --> S[speed: WOW, FLUTTER, STOP]
  S --> H[+ HISS]
  H --> A[AGE: less top, more bass] --> L[LEVEL] --> O[OUT L / R]
```

- The window shows the way of the tape: left reel, roller, head, roller, right reel. It turns as fast as the motor does.
- When the tape starts again it catches up with the live sound, so it is back in time.

## Quick start

1. Any sound into **IN L** (and IN R), **OUT L / R** to the output.
2. DRIVE to the middle, WOW a little.
3. Press **STOP**, and press it again.

## Front panel

| Control | Range | What it does |
|---|---|---|
| DRIVE | 0 … 100 % (35) | Warm in the middle, thick at the top. Quiet sounds come up, loud ones are held. |
| WOW | 0 … 100 % (25) | Slow swaying of the pitch. |
| FLUTTER | 0 … 100 % (20) | Fast trembling of the pitch. |
| AGE | NEW … OLD (30 %) | Wears off the high end, thickens the bass. |
| HISS | 0 … 100 % (0) | The noise of the tape. |
| LEVEL | 0 … 150 % (100) | Output level. |
| STOP TIME | 0.1 … 4 s | How long it takes to stand still. |
| START TIME | 0.05 … 2 s | How long it takes to run again. |
| STOP | button | The motor. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| IN L | Audio | Left, or mono. |
| IN R | Audio | Right; empty = IN L. |
| STOP | Gate | Stops while it is high. |
| DRIVE CV | CV | Adds to DRIVE, 10 % per volt. |
| WOW CV | CV | Adds to WOW, 10 % per volt. |
| AGE CV | CV | Adds to AGE, 10 % per volt. |
| OUT L, OUT R | Audio | The stereo output. |

## Everything it can do

- From a little warmth to a worn-out cassette.
- WOW and FLUTTER, each with its own amount.
- A motor that stops and starts, by the button or a gate, with a time for each.
- Mono or stereo.
- CV for DRIVE, WOW and AGE.

## Patch ideas

- **End of a part:** the whole mix through JX-TAPE, STOP on the last beat.
- **Lo-fi keys:** an electric piano, WOW 50 %, AGE 60 %, a little HISS.
- **Drum glue:** drums with DRIVE 60 %, WOW and FLUTTER at 0.

## Good to know

- The tape adds a delay of 4 ms, up to 14 ms with WOW at 100 %. Do not mix its output with the dry sound: it would sound hollow.

## See also

[JX-FLD](jx-fld.md) · [JX-CMP](jx-cmp.md) · [JX-GLITCH](jx-glitch.md)
