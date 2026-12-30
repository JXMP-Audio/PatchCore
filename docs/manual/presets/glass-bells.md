# Glass Bells

Clear bells with a long, pure tail.

Preset · Bells · Up to 12 notes at once · [all presets](README.md)

<img src="img/glass-bells.jpg" alt="Glass Bells: the patch" width="100%">

## What it does

A strike with the overtones of metal that fade first, leaving a clean tone and a quiet octave above.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1: strike] --> A1[JX-AMP] -->|FM| O2[JX-OSC 2: bell] --> M[JX-MIX] --> A2[JX-AMP] --> C[JX-CHR] --> R[JX-REV]
  O3[JX-OSC 3: octave above] --> M
  E1[JX-ENV 1] --> A1
  E2[JX-ENV 2] --> A2
  V[velocity] --> A1 & A2
  W[mod wheel] --> C
```

JX-OSC 1 (3.5 × the note) bends JX-OSC 2 through its own envelope and velocity. JX-OSC 3 adds a sine an octave higher.

## Quick start

1. Press `F5` (Presets) and click **Glass Bells**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Deeper chorus. |
| Velocity | Brightness and loudness. |

- Play single notes or open chords above C4 and let them ring.
- Soft keys = glass, hard keys = metal.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **GLASS** | Soft glass ↔ hard metal. |
| **RING** | How long the bells ring, held and let go. |
| **CHORUS** | Amount of chorus. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Hardness of the strike | 2nd JX-OSC | FM | Less = glass, more = metal. |
| **2** | Length of the strike | Lower row, 1st JX-ENV | DECAY | How long the metallic part lasts. |
| **3** | Kind of bell | 1st JX-OSC | FREQ | Changes the ratio 3.5 : 1; small turns make very different bells. |
| **4** | Length of the tail | Lower row, 2nd JX-ENV | DECAY, RELEASE | While held / after the key. |
| **5** | Shimmer | JX-MIX | CH2 | The octave above. |
| **6** | Space | JX-REV | MIX, DECAY | Amount and length of the hall. |
| **7** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 12 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-ENV](../jx-env.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
