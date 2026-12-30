# JX-STR — String

A plucked string without an oscillator: a short burst of noise runs round a delay line and becomes a tone. Guitar,
bass, harp, koto; or any sound of yours ringing in the string.

14 HP · Sound source · Polyphonic · [all modules](README.md)

<img src="img/jx-str-front.png" alt="JX-STR front" height="380"> <img src="img/jx-str-back.png" alt="JX-STR back (sockets)" height="380">

## What it does

An oscillator repeats one wave for ever. A real string gets one kick and is then left alone: it starts bright, the high
overtones die first and the tone gets rounder as it fades. JX-STR works the same way, so it needs no filter and no
envelope behind it.

## How it works

```mermaid
flowchart LR
  G[GATE] --> P[pluck: noise, one period long] --> SUM((+))
  A[AUDIO IN] --> SUM
  SUM --> D[delay line = one period] --> F[BRIGHT filter] -->|DECAY / DAMP| SUM
  D --> B[BOX] --> OUT
```

- The delay is as long as one period of the note, so V/OCT sets the pitch; the filter's own delay is taken off, so it
  stays in tune at any BRIGHT.
- Each round loses a little: DECAY while the key is held, DAMP after it is let go.
- POSITION takes away the overtones that a real string does not have when plucked at that place.
- BOX adds three wooden resonances (105, 215 and 410 Hz).
- With **AUDIO IN** patched, GATE no longer plucks: your sound drives the string instead.

## Quick start

1. Host MIDI V/OCT, GATE and VELOCITY → **V/OCT**, **GATE**, **VELOCITY**; **OUT** to the console.
2. Play, or press **PLUCK** to play without a keyboard.

## Front panel

| Control | Range | What it does |
|---|---|---|
| Window | | The string (slowed down for the eye), the plucked place and the note. |
| DECAY | 0.1 … 30 s (4.8) | How long it rings while the key is held. |
| BRIGHT | 0 … 100 % (60) | Low: nylon, bass. High: steel, harpsichord. |
| DAMP | 0.03 … 3 s (0.15) | How long it rings after the key is let go. |
| POSITION | bridge … middle (22 %) | Where it is plucked: thin and sharp, or round and hollow. |
| HARD | finger … pick (50 %) | What plucks it. |
| VELOCITY | 0 … 100 % (70) | How much VELOCITY (socket) changes loudness and brightness. |
| BOX | 0 … 100 % (50) | The wooden box; 0 = the bare string. |
| TUNE | −100 … +100 cents (0) | Fine tuning. |
| PLUCK | button | Plucks the first string; hold it to let it ring. It blinks at every pluck, also from a gate. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| V/OCT | CV, poly | Pitch, 0 V = C4. One string per channel. |
| GATE | Gate, poly | Its start plucks, its end damps. |
| VELOCITY | CV 0–10 V, poly | How hard it is plucked. |
| AUDIO IN | Audio, poly | A sound that makes the string ring instead of the pluck. Without GATE the string is always free. |
| DECAY CV | CV, poly | Adds to DECAY, 10 % per volt. |
| BRIGHT CV | CV, poly | Adds to BRIGHT, 10 % per volt. |
| POSITION CV | CV, poly | Moves the pluck, 10 V = bridge to middle; read at each pluck. |
| DAMP CV | CV, poly | Adds to DAMP, 10 % per volt. |
| OUT | Audio about ±5 V, poly | The string in its box. |

## Everything it can do

- One string per V/OCT channel, up to 16, each plucked a little differently.
- From a finger on nylon to a pick on steel, with or without the wooden box.
- Any sound can play the string instead of the pluck.
- CV for DECAY, BRIGHT, POSITION and DAMP, separately per note.

## Patch ideas

- **Bass:** play low, BRIGHT 30 %, HARD 30 %, BOX 30 %.
- **Harp:** DECAY 12 s, DAMP LONG, POSITION near the middle, then [JX-REV](jx-rev.md).
- **Singing drums:** [JX-DRM](jx-drm.md) into AUDIO IN, a note into V/OCT: the drums ring in that key.
- **Bowed wind:** quiet [JX-NSE](jx-nse.md) through a [JX-AMP](jx-amp.md) with a slow [JX-ENV](jx-env.md) into AUDIO IN.

## Good to know

- The string rings while its gate is high. For notes that ring on after the key, turn DAMP up instead of using a pedal.
- BRIGHT sets how fast the high overtones die in seconds, the same on every string, so a bass does not buzz.
- When a new note takes over a string that still rings, the finger stops half of the old sound.
- Presets with JX-STR: [Guitar](presets/guitar.md) and [Harp](presets/harp.md).

## See also

[JX-OSC](jx-osc.md) · [JX-NSE](jx-nse.md) · [JX-REV](jx-rev.md) · [JX-PLY](jx-ply.md)
