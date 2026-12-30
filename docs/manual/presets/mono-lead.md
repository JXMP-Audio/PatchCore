# Mono Lead

Singing solo voice with glide, vibrato and echo.

Preset · Lead · One note at a time · [all presets](README.md)

<img src="img/mono-lead.jpg" alt="Mono Lead: the patch" width="100%">

## What it does

Two saws, the second one an octave lower, through a mellow filter: full, not shrill.

## How it works

```mermaid
flowchart LR
  K[V/OCT] --> G[JX-SLW: glide] --> O1[JX-OSC 1 saw] --> M[JX-MIX] --> F[JX-FLT] --> A[JX-AMP] --> D[JX-DLY] --> R[JX-REV]
  G --> O2[JX-OSC 2 saw, −1 octave] --> M
  L[JX-LFO × mod wheel] -->|vibrato| O1 & O2
  E1[JX-ENV 1] --> F
  E2[JX-ENV 2] --> A
  V[velocity] --> A
```

V/OCT passes JX-SLW, so the pitch glides. JX-LFO × mod wheel (the JX-AMP below) goes to FM of both oscillators.

## Quick start

1. **File → Open demo / example project**, choose **JXMP - Mono-Lead**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Vibrato, up to about 18 cents. |
| Velocity | Loudness. |

- Play a melody, one note at a time.
- Let a long note start straight, then push the mod wheel: vibrato comes in like a singer's.
- The echo is a dotted eighth at 100 BPM.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Glide | JX-SLW | RISE, FALL | Time to reach a higher / lower note (28 ms); left = none. |
| Vibrato speed | JX-LFO | RATE | 5.5 Hz now. |
| Vibrato depth | Lower row, JX-AMP | LEVEL of channel 1 | The most the wheel can add. |
| Brightness | JX-FLT | CUTOFF | Right = more cutting. |
| Body | JX-MIX | CH2 | Level of the saw an octave below. |
| Attack | Lower row, 2nd JX-ENV | ATTACK | Longer = softer start. |
| Echo | JX-DLY | TIME, FEEDBACK, MIX | Dotted eighth = 45 000 / BPM in ms. |
| Room | JX-REV | MIX | Amount of reverb. |

## Good to know

- One key at a time: a new note replaces the old one.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-SLW](../jx-slw.md) · [JX-OSC](../jx-osc.md) · [JX-FLT](../jx-flt.md) · [JX-LFO](../jx-lfo.md) · [JX-DLY](../jx-dly.md)
