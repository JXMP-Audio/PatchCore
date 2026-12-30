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
  C --> G[JX-GLITCH] --> O[audio out]
  C --> S[JX-SCP]
```

## Quick start

1. Press `F5` (Presets) and click **Demo Song**.
2. Press `Space`.

## Macros

The big knobs of JX-MACRO at the right end of the top row bend the whole song while it plays. As the song opens, they
stand where it sounds as it was made.

| Knob | To the left | To the right | Opens at |
|---|---|---|---|
| **BRIGHT** | Pad, pluck, strings and lead get dark, as if under water. | They open up. | 46 % |
| **BASS** | Soft and dark. | It growls: filter, resonance and drive. | 38 % |
| **KEYS** | A pure, clean electric piano. | Metallic, with a deep chorus. | 58 % |
| **LEAD** | Smoother. | Sharper, sliding from note to note. | 14 % |
| **DRUMS** | Short and dry. | Long and booming. | 38 % |
| **SPACE** | Almost no hall. | An enormous one, with more of the bells and the lead in it. | 47 % |
| **ECHO** | Almost no echoes. | They pile up. | 45 % |
| **GLITCH** | Off. | Chops the whole song in time. | 0 % |

To get the original sound back, open the song again or undo with `Ctrl+Z`.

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
| Top | JX-EDIT (the notes), JX-CONSOLE (the mix), JX-REV (send A), JX-DLY (send B), JX-GLITCH (over the whole song), JX-SCP, JX-MACRO |
| 2nd | Drums: JX-DRM played by the Editor |
| Below | One instrument per row: [Analog Bass](analog-bass.md), [E-Piano](e-piano.md), [Warm Pad](warm-pad.md), then [Echo Pluck](echo-pluck.md), [Glass Bells](glass-bells.md), [String Machine](string-machine.md) and [Mono Lead](mono-lead.md) |

The instruments have no reverb of their own here: they share the hall and the echo of the top row.

## Try

- Turn BRIGHT down before bar 21 and open it as the chorus starts.
- GLITCH at 30 to 50 % in a chorus.
- Solo the bass and drums, then add one instrument after another.
- Change the tempo at the bottom left. The echo stays at 450 ms, so set TIME of JX-DLY to 45 000 / BPM.
- Delete the notes of one track in the Editor and play your own.

## See also

[JX-EDIT](../jx-edit.md) · [JX-CONSOLE](../jx-console.md) · [JX-DRM](../jx-drm.md) · [JX-SCP](../jx-scp.md) ·
[JX-GLITCH](../jx-glitch.md) · [JX-MACRO](../jx-macro.md)
