# Loop Station

Play, loop it, and play over yourself.

Preset · Effects · needs an audio input · [all presets](README.md)

<img src="img/loop-station.jpg" alt="Loop Station: the patch" width="100%">

## What it does

A looper with layers. The compressor before it keeps every layer equally loud; the reverb after it puts them all in one room.

## How it works

```mermaid
flowchart LR
  I[audio in] --> M[JX-MIX: to mono] --> C[JX-CMP] --> L[JX-LOOP] --> R[JX-REV] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Loop Station**.
2. Connect your sound: standalone, choose the input in the audio settings; in a DAW, put **PatchCore FX** on the track.
3. Press REC and play; press REC again at the end. The loop plays on.
4. Press REC once more to add a layer, and again to stop adding.
5. A bad layer: UNDO.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **LOOP** | Loudness of the loop. |
| **ME** | Loudness of what you play now. |
| **FADE** | How fast old layers fade; 0 = never. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Record | JX-LOOP | REC | Start, close the loop, add a layer. |
| **2** | Play / stop | JX-LOOP | PLAY | Stops the loop and starts it from the beginning. |
| **3** | Take back | JX-LOOP | UNDO | Removes the last layer; again = brings it back. |
| **4** | Start again | JX-LOOP | CLEAR | Empties the loop. |
| **5** | Balance | JX-LOOP | LOOP, INPUT | The loop against what you play now. |
| **6** | Fading layers | JX-LOOP | KEEP | Below 100 % old layers slowly disappear. |
| **7** | Length | JX-LOOP | LENGTH | FREE, or 1 to 8 bars. |
| **8** | Evenness | JX-CMP | THRESHOLD | Lower = more even. |
| **9** | Room | JX-REV | MIX | Amount of reverb. |
| **10** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- While PatchCore or the DAW is playing, REC waits for the bar. Switch SYNC of JX-LOOP to FREE to start at once.
- The loop is saved with the patch.
- To record by foot, send a pedal into REC on the back of JX-LOOP.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-LOOP](../jx-loop.md) · [JX-CMP](../jx-cmp.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
