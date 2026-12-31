# Lullaby

A slow song to fall asleep to: a pad, a picked nylon guitar, a kalimba with the melody and quiet strings.

63 BPM · 3/4 · 72 bars · 3:34 · F major · [all presets](README.md)

<img src="img/lullaby.jpg" alt="Lullaby: the patch" width="100%">

Everything you hear is made in the patch: no samples, no other plugins.

## How it works

```mermaid
flowchart LR
  E[JX-EDIT: the notes] --> P[Pad: JX-OSC, JX-FLT] --> C[JX-CONSOLE]
  E --> G[Nylon guitar: JX-STR] --> C
  E --> K[Kalimba: JX-BELL] --> C
  E --> B[Bass: JX-OSC sine] --> C
  E --> S1[Strings] --> C
  C -->|send A| R[JX-REV] --> C
  C --> O[audio out]
  C --> S[JX-SCP]
```

## Quick start

1. Press `F5` (Presets) and click **Lullaby**.
2. Press `Space`.

## The song

| Bars | Time | Part | What happens |
|---|---|---|---|
| 1–8 | 0:00 | Intro | Pad and guitar, the bass comes in at bar 5 |
| 9–24 | 0:23 | Verse | The kalimba sings the melody |
| 25–32 | 1:09 | Bridge | It climbs higher, the strings come in |
| 33–48 | 1:31 | Verse | The melody again, the strings answer it with long notes |
| 49–56 | 2:17 | Bridge | The strings in two octaves, the fullest place |
| 57–64 | 2:40 | Last verse | Quieter, without the strings |
| 65–72 | 3:03 | Falling asleep | It slows down and thins out to one long chord |

## Controls

| To do | How |
|---|---|
| Play / pause | `Space` or the play button; `Space` twice quickly stops |
| See and edit the notes | `F4`, the Editor: PAD, GUITAR, KALIMBA, BASS and STRINGS |
| Mix | `F3`, the Mixer: 6 named channels |

## What is where

| Row of the rack | What |
|---|---|
| Top | JX-EDIT (the notes), JX-CONSOLE (the mix), JX-REV (send A), JX-SCP |
| 2nd | The pad of [Slow Garden](slow-garden.md), slower and darker |
| 3rd | The guitar: the string of [Nylon Guitar](nylon-guitar.md) |
| 4th | The kalimba: one JX-BELL |
| 5th | The bass: a sine with a soft start |
| 6th | [String Machine](string-machine.md), slower and darker |

## Try

- Turn MATERIAL of JX-BELL to Glass or Bowl: another night, the same song.
- Tracks 6 to 8 of the Editor are free: add an instrument with its own Host MIDI in a new row.
- Switch the loop on in the transport and it plays all night.

## See also

[JX-EDIT](../jx-edit.md) · [JX-CONSOLE](../jx-console.md) · [JX-STR](../jx-str.md) · [JX-BELL](../jx-bell.md) · [Wurli Jam](wurli-jam.md)
