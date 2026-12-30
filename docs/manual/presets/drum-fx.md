# Drum Punch

Drums with weight, snap and a small room.

Preset · Effects · needs an audio input · [all presets](README.md)

<img src="img/drum-fx.jpg" alt="Drum Punch: the patch" width="100%">

## What it does

Shapes the drums and blends them with a strongly compressed copy: the hits stay sharp, and everything between them comes up.

## How it works

```mermaid
flowchart LR
  I[audio in, stereo] --> E[JX-EQ] --> C[JX-CMP: 70 % compressed] --> R[JX-REV: room] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Drum Punch**.
2. Connect your sound: standalone, choose the input in the audio settings; in a DAW, put **PatchCore FX** on the track.
3. Play a drum loop and turn PUNCH of JX-MACRO from 0 up.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **PUNCH** | Blends in the squashed copy. |
| **BOTTOM** | Weight of the kick. |
| **CRACK** | Snap of snare and hats. |
| **ROOM** | Amount of room. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Weight | JX-EQ | Band 1 | +3 dB below 75 Hz. |
| **2** | Cardboard | JX-EQ | Band 2 | −4 dB at 380 Hz. |
| **3** | Snap | JX-EQ | Bands 3, 4 | Snare and hats. |
| **4** | Punch | JX-CMP | MIX | Dry ↔ compressed. |
| **5** | Hardness | JX-CMP | THRESHOLD | Lower = more squashed. |
| **6** | Hits | JX-CMP | ATTACK | Longer lets more of each hit through. |
| **7** | Room | JX-REV | MIX | Amount of room. |
| **8** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- LOW CUT of JX-CMP keeps the lowest bass from pumping the rest.
- Louder always seems better: compare at the same loudness, with LEVEL of Host Audio.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-EQ](../jx-eq.md) · [JX-CMP](../jx-cmp.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
