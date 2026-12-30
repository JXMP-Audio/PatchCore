# E-Piano

FM electric piano, soft to barking.

Preset · Keys · Up to 10 notes at once · [all presets](README.md)

<img src="img/e-piano.jpg" alt="E-Piano: the patch" width="100%">

## What it does

A pure sine bent by two others: one for the warm body, one for the short metallic "ting" of the hammer.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1: body] --> A1[JX-AMP] --> M[JX-MIX × velocity]
  O2[JX-OSC 2: ting] --> A1
  E1[JX-ENV 1] --> A1
  E2[JX-ENV 2] --> A1
  M -->|FM| O3[JX-OSC 3 sine] --> A2[JX-AMP] --> C[JX-CHR] --> R[JX-REV]
  E3[JX-ENV 3] --> A2
  V[velocity] --> A2
  W[mod wheel] --> C
```

JX-OSC 1 runs at the played pitch, JX-OSC 2 at 14 × that. Each has its own envelope, velocity opens both in JX-MIX, and the sum goes to FM (LIN) of JX-OSC 3, which is what you hear.

## Quick start

1. Press `F5` (Presets) and click **E-Piano**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Deeper chorus. |
| Velocity | Brightness and loudness. |

- Play softly for a round tone and hard for the bark; this preset lives from velocity.
- The mod wheel makes the chorus wider.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BARK** | How much a hard key barks. |
| **TINE** | The metallic hammer; 0 = none. |
| **CHORUS** | Amount of chorus. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Bark | 3rd JX-OSC | FM | How much the two modulators bend the tone. 0 = plain sine. |
| **2** | Body | JX-MIX | CH1 | Warm overtones. |
| **3** | Ting | JX-MIX | CH2 | The metallic hammer; 0 = soft, no clink. |
| **4** | Length of the ting | Lower row, 2nd JX-ENV | DECAY | Shorter = a dry tick. |
| **5** | Length of the note | Lower row, 3rd JX-ENV | DECAY, RELEASE | While the key is held / after it. |
| **6** | Chorus | JX-CHR | RATE, DEPTH, MIX | Speed, width and amount. |
| **7** | Room | JX-REV | MIX | Amount of reverb. |
| **8** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 10 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-ENV](../jx-env.md) · [JX-MIX](../jx-mix.md) · [JX-CHR](../jx-chr.md) · [JX-MACRO](../jx-macro.md)
