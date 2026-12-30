# Demo Song

A finished three-minute song played by the presets, drums and a mixer in one patch.

100 BPM · 76 bars · 3:02 · [all presets](README.md)

<img src="img/demo-song.jpg" alt="Demo Song: the patch" width="100%">

Everything you hear is made in the patch: no samples, no other plugins. Open it to see how a whole song can be put
together, or change it into your own.

## How it works

```mermaid
flowchart LR
  E[JX-EDIT: the notes] --> D[JX-DRM: drums] --> C[JX-CONSOLE: 16 channels]
  E --> I[7 instruments, one per row] --> C
  C -->|send A| R[JX-REV] --> C
  C -->|send B| Y[JX-DLY] --> C
  C --> O[audio out]
  C --> S[JX-SCP]
```

## Quick start

1. Press `F5` (Presets) and click **Demo Song**.
2. Press `Space`.

## Controls

| To do | How |
|---|---|
| Play / pause | `Space` or the play button; `Space` twice quickly stops |
| See and edit the notes | `F4`, the Editor: one track per instrument |
| Mix | `F3`, the Mixer: faders, EQ, pan and sends of all 16 channels |
| Listen to one instrument | `F3`, then its solo button |
| Change an instrument | Its own row of the rack; the knobs are the same as in the preset's page |
| Watch the sound | JX-SCP in the top row |

## What is where

| Row of the rack | What |
|---|---|
| Top | JX-EDIT (the notes), JX-CONSOLE (the mix), JX-REV (send A), JX-DLY (send B), JX-SCP |
| 2nd | Drums: JX-DRM played by the Editor |
| Below | One instrument per row: [Analog Bass](analog-bass.md), [E-Piano](e-piano.md), [Warm Pad](warm-pad.md), then [Echo Pluck](echo-pluck.md), [Glass Bells](glass-bells.md), [String Machine](string-machine.md) and [Mono Lead](mono-lead.md) |

The instruments have no reverb of their own here: they share the hall and the echo of the top row.

## Try

- Solo the bass and drums, then add one instrument after another.
- Change the tempo at the bottom left. The echo stays at 450 ms, so set TIME of JX-DLY to 45 000 / BPM.
- Delete the notes of one track in the Editor and play your own.

## See also

[JX-EDIT](../jx-edit.md) · [JX-CONSOLE](../jx-console.md) · [JX-DRM](../jx-drm.md) · [JX-SCP](../jx-scp.md)
