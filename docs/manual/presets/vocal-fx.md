# Vocal Polish

A voice made clear, even and present.

Preset · Effects · needs an audio input · [all presets](README.md)

<img src="img/vocal-fx.jpg" alt="Vocal Polish: the patch" width="100%">

## What it does

The usual studio chain in the usual order: clean the voice, even it out, then add a little thickness and a plate.

## How it works

```mermaid
flowchart LR
  I[audio in] --> M[JX-MIX: to mono] --> E[JX-EQ: clean up] --> C[JX-CMP: even out] --> D[JX-DLY 140 ms] --> R[JX-REV: plate] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Vocal Polish**.
2. Connect your sound: standalone, choose the input in the audio settings; in a DAW, put **PatchCore FX** on the track.
3. Sing or play your recording, and set EVEN of JX-MACRO so that JX-CMP shows 3 to 8 dB.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **EVEN** | More compression: quiet words come forward. |
| **AIR** | Presence and breath. |
| **DOUBLE** | A short echo that thickens the voice. |
| **SPACE** | Amount of plate reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Rumble, pops | JX-EQ | Band 1 | Cuts below 95 Hz. Higher for a high voice. |
| **2** | Boxiness | JX-EQ | Band 2 | −3 dB at 320 Hz. |
| **3** | Clarity | JX-EQ | Band 3 | Words are easier to understand. |
| **4** | Air | JX-EQ | Band 4 | Breath and shine. |
| **5** | Evenness | JX-CMP | THRESHOLD, MAKEUP | Lower threshold = more even. |
| **6** | Thickness | JX-DLY | TIME, MIX | A short, quiet echo. |
| **7** | Plate | JX-REV | MIX, DECAY | Amount and length. |
| **8** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- With a microphone use headphones, or the speakers feed back into it.
- Sharp "s" sounds: turn band 4 of JX-EQ down first.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-EQ](../jx-eq.md) · [JX-CMP](../jx-cmp.md) · [JX-DLY](../jx-dly.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
