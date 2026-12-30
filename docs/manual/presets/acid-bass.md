# Acid Bass

One saw into a squelchy filter, with accents and slides.

Preset · Bass · One note at a time · [all presets](README.md)

<img src="img/acid-bass.jpg" alt="Acid Bass: the patch" width="100%">

## What it does

The sound of the small silver bass boxes: a resonant filter that snaps shut on every note, hard keys as accents and notes that slide into each other.

## How it works

```mermaid
flowchart LR
  K[V/OCT] --> G[JX-SLW: slide] --> O[JX-OSC saw] --> F[JX-FLT 24 dB] --> A[JX-AMP] --> M[JX-MIX] --> D[JX-DLY] --> R[JX-REV]
  T[JX-ENV 1: is a key held?] --> G
  E[JX-ENV 2 × velocity] --> F
  W[mod wheel] --> F
  L[JX-ENV 3] --> A
  V[velocity] --> A
```

The first JX-ENV below stays up while keys overlap. It switches JX-SLW on only for the next note, so tied notes slide and separate ones do not. The second JX-ENV × velocity drives the filter, the third one the loudness.

## Quick start

1. Press `F5` (Presets) and click **Acid Bass**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, up to 2.5 octaves. |
| Velocity | Accent: brighter and louder. |

- **Slide:** hold a key and press the next one before letting go. Separate notes do not slide.
- **Accent:** hit a key hard.
- Turn the mod wheel slowly while a pattern runs: that is the acid sweep.
- For a hollow tone turn the rack round (`Tab`) and move the cable of JX-OSC from SAW to SQR.
- The echo is set for 124 BPM.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Where the filter sweep starts. |
| **SQUELCH** | Resonance: more whistle. |
| **LENGTH** | How long the snap of each note lasts. |
| **ECHO** | Amount of echo. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Squelch | JX-FLT | RESONANCE | More = more whistle. Near the top it gets loud. |
| **2** | Brightness | JX-FLT | CUTOFF | The starting point of the sweep. |
| **3** | Depth of the snap | JX-FLT | ENV | How far each note opens the filter. |
| **4** | Length of the snap | Lower row, 2nd JX-ENV | DECAY | Short = clicky, long = juicy. |
| **5** | Slide time | Lower row, JX-AMP | LEVEL of channel 1 | More = slower slide, 0 = none. |
| **6** | Dirt | JX-FLT | DRIVE | Warmer, then rougher. |
| **7** | Echo | JX-DLY | MIX, TIME | Amount and time (three sixteenths: 45 000 / BPM = ms). |
| **8** | Volume | JX-MIX | MASTER | Volume before the effects. |
| **9** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- One key at a time: a new note replaces the old one.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-FLT](../jx-flt.md) · [JX-SLW](../jx-slw.md) · [JX-ENV](../jx-env.md) · [JX-DLY](../jx-dly.md) · [JX-MACRO](../jx-macro.md)
