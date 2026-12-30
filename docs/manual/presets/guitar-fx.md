# Guitar Space

Clean guitar with sustain, shimmer, echoes and a hall.

Preset · Effects · needs an audio input · [all presets](README.md)

<img src="img/guitar-fx.jpg" alt="Guitar Space: the patch" width="100%">

## What it does

Evens out the picking, clears the low mids and puts the guitar into a wide space: a light chorus, a different echo on each
side, and a hall.

## How it works

```mermaid
flowchart LR
  I[audio in] --> M[JX-MIX: to mono] --> C[JX-CMP] --> E[JX-EQ] --> H[JX-CHR]
  H -->|left| D1[JX-DLY 375 ms] --> R[JX-REV: hall] --> O[audio out]
  H -->|right| D2[JX-DLY 500 ms] --> R
```

## Quick start

1. Press `F5` (Presets) and click **Guitar Space**.
2. Connect your sound: standalone, choose the input in the audio settings; in a DAW, put **PatchCore FX** on the track.
3. Play softly and turn SUSTAIN of JX-MACRO until quiet notes hang on.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **SUSTAIN** | More compression: quiet notes hang on longer. |
| **SHIMMER** | Amount of chorus. |
| **ECHO** | Loudness of both echoes. |
| **SPACE** | Size of the hall: amount and tail. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Sustain | JX-CMP | THRESHOLD, MAKEUP | Lower threshold = more sustain; make the loudness up on the right. |
| **2** | Rumble | JX-EQ | Band 1 | Cuts below 80 Hz. |
| **3** | Tone | JX-EQ | Bands 2 to 4 | Less mud, more pick, softer top. |
| **4** | Shimmer | JX-CHR | RATE, DEPTH, MIX | Speed, width and amount. |
| **5** | Echo time | Both JX-DLY | TIME | Left 45 000 / BPM, right 60 000 / BPM in ms (a dotted eighth and a beat); now for 120 BPM. |
| **6** | Echo amount | Both JX-DLY | FEEDBACK, MIX | Repeats and loudness. |
| **7** | Hall | JX-REV | MIX, DECAY | Amount and length. |
| **8** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- Both inputs are mixed to mono first, so a guitar plugged into only one of them sounds on both sides.
- It makes a clean sound. For distortion put your amp or pedal before it.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-CMP](../jx-cmp.md) · [JX-EQ](../jx-eq.md) · [JX-CHR](../jx-chr.md) · [JX-DLY](../jx-dly.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
