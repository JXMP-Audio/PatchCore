# Wurli Jam

A finished soul-jazz song: the [Wurli](wurli.md) with a bass and a jazz kit, and a solo that lets go in the middle.

108 BPM · 80 bars · 2:57 · E minor · [all presets](README.md)

<img src="img/wurli-jam.jpg" alt="Wurli Jam: the patch" width="100%">

Everything you hear is made in the patch: no samples, no other plugins.

## How it works

```mermaid
flowchart LR
  E[JX-EDIT: the notes] --> D[2 x JX-DRM: the kit] --> C[JX-CONSOLE]
  E --> B[Analog Bass] --> C
  E --> W[Wurli: chords, solo and melody] --> C
  C -->|send A| R[JX-REV] --> C
  C --> O[audio out]
  C --> S[JX-SCP]
```

## Quick start

1. Press `F5` (Presets) and click **Wurli Jam**.
2. Press `Space`.

## The song

| Bars | Time | Part | What happens |
|---|---|---|---|
| 1–4 | 0:00 | Intro | The Wurli alone, bass and drums join in bar 3 |
| 5–20 | 0:09 | Theme, twice | The melody, the second time with more notes |
| 21–28 | 0:44 | Bridge | Other chords, longer notes |
| 29–44 | 1:02 | Solo | Only Wurli, walking bass and drums: calm, then warmer |
| 45–56 | 1:38 | The peak of the solo | Fast runs, two notes at a time, a slide out of the key and back |
| 57–64 | 2:04 | Bridge | The melody is back, the bass still walks |
| 65–72 | 2:22 | Last theme | The fullest part |
| 73–80 | 2:40 | Outro | It calms down to one long chord |

## Controls

| To do | How |
|---|---|
| Play / pause | `Space` or the play button; `Space` twice quickly stops |
| See and edit the notes | `F4`, the Editor: DRUMS, BASS, WURLI and MELODY |
| Mix | `F3`, the Mixer: 9 named channels |
| Change the Wurli | The bottom row of the rack; the knobs are the same as in [its page](wurli.md) |
| Change the drums | The two JX-DRM: kick, snare and foot hat on the left, ride, quiet snare and tom on the right |

## What is where

| Row of the rack | What |
|---|---|
| Top | JX-EDIT (the notes), JX-CONSOLE (the mix), JX-REV (send A), JX-SCP |
| 2nd | The kit: one JX-DRM for the main drums, one for the ride cymbal, the ghost notes and the tom |
| 3rd | [Analog Bass](analog-bass.md), darker and plucked, nearer to an upright bass |
| 4th | [Wurli](wurli.md): WURLI and MELODY both play it, on MIDI channel 3 |

## Try

- Mute WURLI in the solo and play your own over the bass and drums from a MIDI keyboard on channel 3.
- Tracks 5 to 8 of the Editor are free: add strings or a lead with their own Host MIDI.
- Lower the tempo to 90 for a lazier groove.

## See also

[JX-EDIT](../jx-edit.md) · [JX-CONSOLE](../jx-console.md) · [JX-DRM](../jx-drm.md) · [JX-REV](../jx-rev.md) · [Demo Song](demo-song.md)
