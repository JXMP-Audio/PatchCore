# Falling Rain

Two strings plucked by chance.

Preset · Generative · plays by itself · [all presets](README.md)

<img src="img/falling-rain.jpg" alt="Falling Rain: the patch" width="100%">

## What it does

The smallest patch that plays forever: chance picks a voltage, JX-QNT turns it into a note of the scale, a string is plucked.
Twice, at two speeds.

## How it works

```mermaid
flowchart LR
  N1[JX-RND: fast] --> Q1[JX-QNT] --> S1[JX-STR] --> M[JX-MIX] --> D[2 × JX-DLY] --> R[JX-REV] --> O[audio out]
  N1 -->|pluck| S1
  N2[JX-RND: slow] --> Q2[JX-QNT, −1 octave] --> S2[JX-STR] --> M
  N2 -->|pluck| S2
```

## Quick start

1. Press `F5` (Presets) and click **Falling Rain**.
2. Nothing to connect or play: it starts by itself.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **DROPS** | Slow drops ↔ a shower. |
| **GLASS** | Dull ↔ glassy strings. |
| **DEPTH** | Loudness of the low string. |
| **SPACE** | Reverb and echoes. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | How often it drops | Both JX-RND | RATE | The two speeds never line up. |
| **2** | Range | Both JX-RND | LEVEL | More = notes further apart. |
| **3** | Scale | Both JX-QNT | SCALE, ROOT | Set both the same. |
| **4** | Tone | Both JX-STR | BRIGHT | Dull ↔ glassy. |
| **5** | Length | Both JX-STR | DECAY | How long each drop rings. |
| **6** | Balance | JX-MIX | CH1, CH2 | High and low string. |
| **7** | Echoes | Both JX-DLY | TIME, FEEDBACK | Rhythm and number of the repeats. |
| **8** | Hall | JX-REV | MIX | Amount of reverb. |
| **9** | Volume of the whole preset | Host Audio, right end | Level | The last knob before your speakers or DAW. |

## Good to know

- There is no clock: each JX-RND runs at its own RATE, so the tempo and the play button of PatchCore change nothing here.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-RND](../jx-rnd.md) · [JX-QNT](../jx-qnt.md) · [JX-STR](../jx-str.md) · [JX-DLY](../jx-dly.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
