# Harp

Concert harp that rings on.

Preset · Plucked · Up to 16 notes at once · [all presets](README.md)

<img src="img/harp.jpg" alt="Harp: the patch" width="100%">

## What it does

JX-STR plucked near its middle by a soft finger, with long strings that keep ringing after the key, in a hall.

## How it works

```mermaid
flowchart LR
  K[V/OCT, GATE, velocity] --> S[JX-STR: strings and box] --> M[JX-MIX] --> R[JX-REV: hall]
```

The same module as in Guitar, only set differently: longer DAMP, POSITION near the middle, softer HARD.

## Quick start

1. Press `F5` (Presets) and click **Harp**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Not used. |
| Velocity | Loudness and brightness. |

- Roll chords from the bottom up and run up and down scales; the notes blend into each other.
- No sustain pedal is needed.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Dull ↔ fresh strings. |
| **NAIL** | Fingertip ↔ nail. |
| **RING** | How long the strings ring after the key. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Ringing after the key | JX-STR | DAMP | Left = dry, right = everything blends. |
| **2** | Ringing while held | JX-STR | DECAY | 9 s now. |
| **3** | Roundness | JX-STR | POSITION | Right = rounder. |
| **4** | Finger | JX-STR | HARD | Right = more nail. |
| **5** | Brightness | JX-STR | BRIGHT | Right = metal strings. |
| **6** | Volume | JX-MIX | CH1 | Before the hall. |
| **7** | Hall | JX-REV | MIX, DECAY | Amount and length. |
| **8** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 16 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-STR](../jx-str.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
