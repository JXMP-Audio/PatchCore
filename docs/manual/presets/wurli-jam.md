# Wurli Jam

A finished soul-jazz song: the [Wurli](wurli.md) with a bass, a jazz kit, a muted trumpet and strings, and a solo that lets go in the middle.

108 BPM · 85 bars · 3:08 · E minor · [all presets](README.md)

<img src="img/wurli-jam.jpg" alt="Wurli Jam: the patch" width="100%">

Everything you hear is made in the patch: no samples, no other plugins.

## How it works

```mermaid
flowchart LR
  E[JX-EDIT: the notes] --> D[2 x JX-DRM: the kit] --> C[JX-CONSOLE]
  E --> B[Analog Bass] --> C
  E --> W[Wurli: chords, solo and melody] --> C
  E --> T[Muted trumpet] --> C
  E --> S1[Strings] --> C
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
| 1–9 | 0:00 | Intro | The Wurli alone and slow, then the bass, then the drums |
| 10–25 | 0:20 | Theme, twice | The melody, the second time with more notes |
| 26–33 | 0:56 | Bridge | The strings hold the chords, the trumpet comes in at the end |
| 34–49 | 1:13 | Solo | Only Wurli, walking bass and drums: calm, then warmer, with three short answers of the trumpet |
| 50–61 | 1:49 | The peak of the solo | Fast runs, two notes at a time, a slide out of the key and back; the trumpet hits with the drums in the last four bars |
| 62–69 | 2:16 | Bridge | The melody is back, the bass still walks |
| 70–77 | 2:33 | Last theme | Everybody plays: the trumpet answers, then joins the melody |
| 78–85 | 2:51 | Outro | It calms down to one long chord |

## Controls

| To do | How |
|---|---|
| Play / pause | `Space` or the play button; `Space` twice quickly stops |
| See and edit the notes | `F4`, the Editor: DRUMS, BASS, WURLI, MELODY, TRUMPET and STRINGS |
| Mix | `F3`, the Mixer: 12 named channels |
| Change the Wurli | The 4th row of the rack; the knobs are the same as in [its page](wurli.md) |
| Change the drums | The two JX-DRM: kick, snare and foot hat on the left, ride, quiet snare and tom on the right |

## What is where

| Row of the rack | What |
|---|---|
| Top | JX-EDIT (the notes), JX-CONSOLE (the mix), JX-REV (send A), JX-SCP |
| 2nd | The kit: one JX-DRM for the main drums, one for the ride cymbal, the ghost notes and the tom |
| 3rd | [Analog Bass](analog-bass.md), darker and plucked, nearer to an upright bass |
| 4th | [Wurli](wurli.md): WURLI and MELODY both play it, on MIDI channel 3 |
| 5th | The trumpet: one JX-OSC, JX-FLT, and JX-EQ for the hump of the bell; the vibrato comes in on long notes |
| 6th | [String Machine](string-machine.md), slower and darker |

## Try

- Mute WURLI in the solo and play your own over the bass and drums from a MIDI keyboard on channel 3.
- Tracks 7 and 8 of the Editor are free: add an instrument with its own Host MIDI in a new row.
- Lower the tempo to 90 for a lazier groove.

## See also

[JX-EDIT](../jx-edit.md) · [JX-CONSOLE](../jx-console.md) · [JX-DRM](../jx-drm.md) · [JX-REV](../jx-rev.md) · [Demo Song](demo-song.md)
