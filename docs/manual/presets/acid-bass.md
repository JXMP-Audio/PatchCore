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

1. **File → Open demo / example project**, choose **JXMP - Acid-Bass**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, up to 2.5 octaves. |
| Velocity | Accent: brighter and louder. |

- **Slide:** hold a key and press the next one before letting go. Separate notes do not slide.
- **Accent:** hit a key hard.
- Turn the mod wheel slowly while a pattern runs: that is the acid sweep.
- The echo is set for 124 BPM.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Squelch | JX-FLT | RESONANCE | More = more whistle. Near the top it gets loud. |
| Brightness | JX-FLT | CUTOFF | The starting point of the sweep. |
| Depth of the snap | JX-FLT | ENV | How far each note opens the filter. |
| Length of the snap | Lower row, 2nd JX-ENV | DECAY | Short = clicky, long = juicy. |
| Slide time | Lower row, JX-AMP | LEVEL of channel 1 | More = slower slide, 0 = none. |
| Dirt | JX-FLT | DRIVE | Warmer, then rougher. |
| Square instead of saw | JX-OSC (back) | SQR socket | Move the cable from SAW to SQR for a hollow tone. |
| Echo | JX-DLY | MIX, TIME | Amount and time (three sixteenths: 45 000 / BPM = ms). |
| Volume | JX-MIX | MASTER | Volume before the effects. |

## Good to know

- One key at a time: a new note replaces the old one.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-OSC](../jx-osc.md) · [JX-FLT](../jx-flt.md) · [JX-SLW](../jx-slw.md) · [JX-ENV](../jx-env.md) · [JX-DLY](../jx-dly.md)
