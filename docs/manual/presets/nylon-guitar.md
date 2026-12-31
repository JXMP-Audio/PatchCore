# Nylon Guitar

Soft fingerpicked guitar that rings on.

Preset · Plucked · Up to 12 notes at once · [all presets](README.md)

<img src="img/nylon-guitar.jpg" alt="Nylon Guitar: the patch" width="100%">

## What it does

A nylon string plucked by a fingertip. The notes ring on into each other in a hall: made for calm picking and lullabies.

## How it works

```mermaid
flowchart LR
  K[V/OCT, GATE, velocity] --> S[JX-STR: strings and box] --> M[JX-MIX] --> R[JX-REV: hall]
  W[mod wheel] -->|BRIGHT| S
```

The same module as in Guitar and Harp, set between them: duller strings than either, a soft finger, a long DAMP. The bright, dry
sound of a steel string is in [Guitar](guitar.md).

## Quick start

1. Press `F5` (Presets) and click **Nylon Guitar**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Brighter. |
| Velocity | Loudness and brightness. |

- Pick chords note by note, bass first: 1 – 5 – 8 – 10 – 8 – 5. The range of a guitar is E2 to E5.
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
| **2** | Ringing while held | JX-STR | DECAY | Several seconds now. |
| **3** | Roundness | JX-STR | POSITION | Right = rounder. |
| **4** | Finger | JX-STR | HARD | Right = more nail. |
| **5** | Brightness | JX-STR | BRIGHT | Right = metal strings. |
| **6** | Body | JX-STR | BOX | The wooden body; 0 = the bare string. |
| **7** | Volume | JX-MIX | CH1 | Before the hall. |
| **8** | Hall | JX-REV | MIX, DECAY | Amount and length. |
| **9** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 12 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-STR](../jx-str.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
