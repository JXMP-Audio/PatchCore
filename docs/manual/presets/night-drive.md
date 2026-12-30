# Night Drive

Drums, bass and arpeggio that find their own chords.

Preset · Generative · plays by itself · [all presets](README.md)

<img src="img/night-drive.jpg" alt="Night Drive: the patch" width="100%">

## What it does

A steady beat with a bass on a five-in-sixteen rhythm. The chord changes every two bars by chance, and both the bass and the
arpeggio follow it.

## How it works

```mermaid
flowchart LR
  K[JX-CLK] -->|every 2 bars| N[JX-RND: chance] --> C[JX-CHORD: A minor] --> A[JX-ARP] --> S[JX-OSC, JX-FLT, JX-AMP] --> M[JX-MIX]
  K --> E[JX-EUC: rhythms] --> D[JX-DRM] --> M
  E --> B[JX-OSC, JX-FLT, JX-AMP: bass] --> M
  C -->|bass note| B
  M --> Y[2 × JX-DLY] --> R[JX-REV] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Night Drive**.
2. Nothing to connect or play: it starts by itself.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **NIGHT** | Opens the filter of the arpeggio. |
| **BASS** | Loudness of the bass. |
| **DRUMS** | Loudness of the drums. |
| **SPACE** | Reverb and echoes. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Tempo | JX-CLK | TEMPO | 104 BPM now. |
| **2** | Key and mood | JX-CHORD | SCALE, ROOT | Bass and arpeggio follow. |
| **3** | How far the chords wander | JX-RND | LEVEL | Left = stays near the root. |
| **4** | Arpeggio | JX-ARP | MODE, RATE | Order and speed. |
| **5** | Brightness | JX-FLT, top row | CUTOFF | Dusk ↔ neon. |
| **6** | Rhythms | JX-EUC | HITS | Kick, snare, hat and bass: how many hits in 16 steps. |
| **7** | Drum sound | JX-DRM | all knobs | Tune, decay and tone of each drum. |
| **8** | Balance | JX-MIX | CH1, CH2, CH3 | Arpeggio, bass, drums. |
| **9** | Reverb | JX-REV | MIX | Amount of reverb. |
| **10** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- The echoes are set for 104 BPM. After a tempo change set TIME of JX-DLY to 45 000 / BPM (left) and 30 000 / BPM (right).
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-CHORD](../jx-chord.md) · [JX-ARP](../jx-arp.md) · [JX-EUC](../jx-euc.md) · [JX-DRM](../jx-drm.md) · [JX-CLK](../jx-clk.md) · [JX-MACRO](../jx-macro.md)
