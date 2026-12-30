# Slow Garden

Soft chords and a harp that never repeat.

Preset · Generative · plays by itself · [all presets](README.md)

<img src="img/slow-garden.jpg" alt="Slow Garden: the patch" width="100%">

## What it does

Every eight beats chance picks a chord of the scale. A pad plays it, a harp wanders over its notes, and a sine holds the bass.

## How it works

```mermaid
flowchart LR
  K[JX-CLK] -->|every 8 beats| N[JX-RND: chance] --> C[JX-CHORD: D Dorian] --> P[JX-OSC, JX-FLT, JX-AMP: pad] --> M[JX-MIX]
  C --> A[JX-ARP: random] --> S[JX-STR: harp] --> M
  C -->|bass| B[JX-OSC: sine] --> M --> D[2 × JX-DLY] --> R[JX-REV] --> O[audio out]
```

## Quick start

1. Press `F5` (Presets) and click **Slow Garden**.
2. Nothing to connect or play: it starts by itself.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **TEMPO** | 40 … 120 BPM. |
| **LIGHT** | Brightness of pad and harp. |
| **HARP** | Loudness of the harp. |
| **SPACE** | Reverb and echoes. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Tempo | JX-CLK | TEMPO | 66 BPM now. |
| **2** | Key and mood | JX-CHORD | SCALE, ROOT | Every note follows. Try Lydian for a brighter garden. |
| **3** | Colour of the chords | JX-CHORD | TYPE | Triad = plain, Ninth = richer. |
| **4** | How far the chords wander | JX-RND | LEVEL | Left = stays near the root. |
| **5** | What the harp plays | JX-ARP | MODE, OCTAVES | Order and range of its notes. |
| **6** | Speed of the harp | JX-ARP | RATE | 1/8 now. |
| **7** | Harp sound | JX-STR | BRIGHT, DECAY | Tone and length. |
| **8** | Balance | JX-MIX | CH1, CH2, CH3 | Pad, harp, bass. |
| **9** | Hall | JX-REV | MIX | Amount of reverb. |
| **10** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- Record it in your DAW, or with your system: each pass is different.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-CHORD](../jx-chord.md) · [JX-ARP](../jx-arp.md) · [JX-RND](../jx-rnd.md) · [JX-STR](../jx-str.md) · [JX-CLK](../jx-clk.md) · [JX-MACRO](../jx-macro.md)
