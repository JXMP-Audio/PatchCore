# Grain Cloud

Turns any sound into a floating cloud.

Preset · Effects · needs an audio input · [all presets](README.md)

<img src="img/grain-cloud.jpg" alt="Grain Cloud: the patch" width="100%">

## What it does

JX-GRN keeps the last seconds of what comes in and plays it back in many small overlapping pieces, some of them backwards.
A large hall melts them together.

## How it works

```mermaid
flowchart LR
  I[audio in, stereo] --> G[JX-GRN: live grains] --> R[JX-REV: large hall] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Grain Cloud**.
2. Connect your sound: standalone, choose the input in the audio settings; in a DAW, put **PatchCore FX** on the track.
3. Play a few notes, then turn FREEZE of JX-MACRO right up: the cloud stays and you can play over it.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **CLOUD** | Dry sound ↔ cloud. |
| **PAST** | How far back in time the grains are taken. |
| **GRAIN** | Short sparks ↔ long, smooth grains. |
| **SPACE** | Amount of reverb. |
| **FREEZE** | Past half way the cloud holds what it has. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Place in time | JX-GRN | POSITION, SPRAY | Right = just now, left = seconds ago; spray scatters it. |
| **2** | Grain length | JX-GRN | SIZE | Short = sparkling, long = smooth. |
| **3** | Thickness | JX-GRN | DENSITY | Grains per second. |
| **4** | Pitch | JX-GRN | PITCH | +12 = an octave above the dry sound. |
| **5** | Backwards | JX-GRN | REVERSE | Share of reversed grains. |
| **6** | Hold | JX-GRN | FREEZE | Keeps the present sound. |
| **7** | Dry ↔ cloud | JX-GRN | MIX | Left = only your sound, right = only grains. |
| **8** | Hall | JX-REV | MIX, DECAY | Amount and length. |
| **9** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- Whole octaves and fifths (±12, ±7) stay in tune with what you play.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-GRN](../jx-grn.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
