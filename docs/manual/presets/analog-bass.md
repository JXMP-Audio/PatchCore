# Analog Bass

A classic synth bass: a saw and a square through a snappy 24 dB filter, with a clean sine underneath.

Preset · Bass · One note at a time · [all presets](README.md)

<img src="img/analog-bass.jpg" alt="Analog Bass: the patch" width="100%">

## What it does

The saw and the square are almost in tune, so the tone moves slowly and sounds warm. The filter opens on every note
and closes again, which gives the bass its bite. The sine goes past the filter, so the low end stays firm whatever you
do with the brightness.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1 saw] --> M[JX-MIX] --> F[JX-FLT 24 dB] --> A[JX-AMP] --> B[JX-CONSOLE: BASS]
  O2[JX-OSC 2 square] --> M
  O1 -->|sine| A2[JX-AMP] --> S[JX-CONSOLE: SUB]
  E1[JX-ENV 1 × velocity] --> F
  W[mod wheel] --> F
  E2[JX-ENV 2] --> A
  E2 --> A2
```

## Quick start

1. Press `F5` (Presets) and click **Analog Bass**.
2. Play a MIDI keyboard, or a MIDI track in your DAW, between C1 and C3.

## Playing

| On the keyboard | Range | What it does |
|---|---|---|
| Mod wheel | 0 … +2 octaves | Opens the filter: push it for a build-up. |
| Velocity | soft … hard | Brightness of the bite; the loudness stays even. |

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Opens the filter: darker ↔ brighter. |
| **BITE** | How far each note opens the filter. |
| **LENGTH** | How long that bite lasts. |
| **RELEASE** | How long the note fades after the key. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Brightness | JX-FLT | CUTOFF | Right = brighter, left = darker. |
| **2** | Bite | JX-FLT | ENV | How far each note opens the filter. |
| **3** | Length of the bite | JX-ENV 1 (lower row, left) | DECAY | Short = plucky, long = "wow". |
| **4** | Fade after the key | JX-ENV 2 (lower row, right) | RELEASE | How long the note rings on. |
| **5** | Warm movement | JX-OSC 2 | FREQ | 4 cents up now; further = faster beating. |
| **6** | Low end | JX-CONSOLE (`F3`) | SUB fader | Level of the clean sine. |
| **7** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- One key at a time: a new note replaces the old one.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-FLT](../jx-flt.md) · [JX-ENV](../jx-env.md) · [JX-CONSOLE](../jx-console.md) · [JX-MACRO](../jx-macro.md)
