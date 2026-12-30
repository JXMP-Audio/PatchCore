# Master Glue

The last gentle touch on a whole mix.

Preset · Effects · needs an audio input · [all presets](README.md)

<img src="img/master-fx.jpg" alt="Master Glue: the patch" width="100%">

## What it does

Small moves only: no rumble, a little less mud, a little more air, and slow compression that ties the mix together.

## How it works

```mermaid
flowchart LR
  I[audio in, stereo] --> E[JX-EQ] --> C[JX-CMP 2 : 1] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Master Glue**.
2. Connect your sound: standalone, choose the input in the audio settings; in a DAW, put **PatchCore FX** on the track.
3. Play the loudest part of the song and set GLUE of JX-MACRO so that JX-CMP shows 1 to 3 dB.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **GLUE** | Compression that holds the mix together. |
| **MUD** | Takes out low mids. |
| **PRESENCE** | Brings voices and leads forward. |
| **AIR** | Opens the top. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Rumble | JX-EQ | Band 1 | Cuts below 28 Hz. |
| **2** | Mud | JX-EQ | Band 2 | −1.2 dB at 280 Hz. |
| **3** | Presence | JX-EQ | Band 3 | +1 dB at 3 kHz. |
| **4** | Air | JX-EQ | Band 4 | +1.8 dB above 11 kHz. |
| **5** | Glue | JX-CMP | THRESHOLD, RATIO | How much it holds the mix. |
| **6** | Loudness | JX-CMP | MAKEUP | Gives back what the compression took. |
| **7** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- It is not a limiter: keep the CLIP lamp dark, turn LEVEL of Host Audio down if it lights.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-EQ](../jx-eq.md) · [JX-CMP](../jx-cmp.md) · [JX-MACRO](../jx-macro.md)
