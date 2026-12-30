# Echo Pluck

Short plucks with two echoes in time.

Preset · Plucked · Up to 8 notes at once · [all presets](README.md)

<img src="img/echo-pluck.jpg" alt="Echo Pluck: the patch" width="100%">

## What it does

A filter that snaps shut and two delays, a dotted eighth on the left and a quarter on the right, so simple patterns become a web.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1 saw] --> M[JX-MIX] --> F[JX-FLT 24 dB] --> A[JX-AMP] --> D1[JX-DLY left] --> R[JX-REV]
  O2[JX-OSC 2 square, −1 octave] --> M
  A --> D2[JX-DLY right] --> R
  E1[JX-ENV 1 × velocity] --> F
  W[mod wheel] --> F
  E2[JX-ENV 2] --> A
  V[velocity] --> A
```

Saw + low square → JX-FLT (envelope × velocity) → JX-AMP → two JX-DLY side by side → left and right input of JX-REV.

## Quick start

1. Press `F5` (Presets) and click **Echo Pluck**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, 1.2 octaves. |
| Velocity | Brightness and loudness. |

- Play few notes and leave gaps for the echoes.
- The echoes are set for **110 BPM**. For another tempo set the left JX-DLY to 45 000 / BPM and the right one to 60 000 / BPM milliseconds (right-click TIME to type it).

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Opens the filter. |
| **LENGTH** | Short tick ↔ longer pluck. |
| **ECHO** | Loudness of both echoes. |
| **REPEATS** | How many times they repeat. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Echo times | 1st / 2nd JX-DLY | TIME | Left / right side. |
| **2** | Echo count | Both JX-DLY | FEEDBACK | More = longer trail. |
| **3** | Echo level | Both JX-DLY | MIX | 0 = dry. |
| **4** | Snap | Lower row, 1st JX-ENV | DECAY | Short = tick, long = "piaow". |
| **5** | Brightness | JX-FLT | CUTOFF, ENV | Where it starts, how far it opens. |
| **6** | Wood | JX-MIX | CH2 | The square an octave below. |
| **7** | Room | JX-REV | MIX | Amount. |
| **8** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 8 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-DLY](../jx-dly.md) · [JX-FLT](../jx-flt.md) · [JX-ENV](../jx-env.md) · [JX-MACRO](../jx-macro.md)
