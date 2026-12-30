# Guitar

Plucked guitar without any oscillator.

Preset · Plucked · Up to 8 notes at once · [all presets](README.md)

<img src="img/guitar.jpg" alt="Guitar: the patch" width="100%">

## What it does

JX-STR is the strings and the wooden box; there is no filter and no envelope, because a string fades by itself.

## How it works

```mermaid
flowchart LR
  K[V/OCT, GATE, velocity] --> S[JX-STR: strings and box] --> R[JX-REV: room]
```

V/OCT, GATE and velocity go straight to JX-STR and from there to JX-REV.

## Quick start

1. Press `F5` (Presets) and click **Guitar**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Not used. |
| Velocity | Loudness and brightness. |

- Hold the keys: a string rings while its key is down and is damped when you let go.
- Pick chords note by note, or roll them quickly for a strum.
- Best between E2 and E5.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Dull ↔ fresh strings. |
| **PICK** | Soft finger ↔ hard pick. |
| **RING** | How long a held string rings. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Nylon ↔ steel | JX-STR | BRIGHT | Left = nylon, right = steel. |
| **2** | Finger ↔ pick | JX-STR | HARD | What plucks the string. |
| **3** | Place of the hand | JX-STR | POSITION | Left = thin at the bridge, right = round and hollow. |
| **4** | Ringing | JX-STR | DECAY | While the key is held. |
| **5** | Muting | JX-STR | DAMP | After the key; fully left = palm-mute feel. |
| **6** | Wooden box | JX-STR | BOX | 0 = solid body. |
| **7** | Room | JX-REV | MIX | Amount. |
| **8** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 8 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-STR](../jx-str.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
