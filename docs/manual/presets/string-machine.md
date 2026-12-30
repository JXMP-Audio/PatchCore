# String Machine

The 1970s string keyboard.

Preset · Strings · Up to 10 notes at once · [all presets](README.md)

<img src="img/string-machine.jpg" alt="String Machine: the patch" width="100%">

## What it does

One saw per note, a quieter one an octave up, and an ensemble effect that turns them into an orchestra.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1 saw] --> M[JX-MIX] --> F[JX-FLT 12 dB] --> A[JX-AMP] --> C[JX-CHR ensemble] --> R[JX-REV]
  O2[JX-OSC 2 saw, +1 octave] --> M
  E[JX-ENV] --> F & A
  W[mod wheel] --> F
```

Both saws → JX-FLT at 12 dB → JX-AMP → JX-CHR in ENSMBL mode, which is where the character comes from.

## Quick start

1. Press `F5` (Presets) and click **String Machine**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, 1.5 octaves. |
| Velocity | Not used. |

- Play wide chords, or a slow line in octaves.
- Every key is equally loud, as on the original.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Opens the filter. |
| **ENSEMBLE** | The typical wide shimmer; 0 = bare saws. |
| **ATTACK** | Quick ↔ slow bow. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Orchestra | JX-CHR | MIX, DEPTH | MIX left = a plain organ-like tone, right = many players. |
| **2** | Violins | JX-MIX | CH2 | The octave above. |
| **3** | Cellos | JX-MIX | CH1 | The played octave. |
| **4** | Brightness | JX-FLT | CUTOFF | Right = more bow. |
| **5** | Bow speed | JX-ENV | ATTACK | Short = stabs, long = swells. |
| **6** | Fade out | JX-ENV | RELEASE | 0.55 s now. |
| **7** | Hall | JX-REV | MIX | Amount. |
| **8** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 10 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-CHR](../jx-chr.md) · [JX-FLT](../jx-flt.md) · [JX-MACRO](../jx-macro.md)
