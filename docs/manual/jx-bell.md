# JX-BELL — Bell

Struck wood, vibes, kalimba, glass, bells and bowls, without a sample.

14 HP · Sound source · Polyphonic · [all modules](README.md)

<img src="img/jx-bell-front.png" alt="JX-BELL front" height="380"> <img src="img/jx-bell-back.png" alt="JX-BELL back (sockets)" height="380">

## What it does

A bar or a bell rings in several pure tones at once, and each dies at its own pace. JX-BELL computes these tones, tuned as the real thing
tunes them, and a mallet wakes them up.

## How it works

```mermaid
flowchart LR
  G[GATE, VEL] --> M[the mallet: HARD]
  A[AUDIO IN] --> B
  M --> B[4 to 10 tones of the MATERIAL]
  P[V/OCT, TUNE] --> B
  D[DECAY, BRIGHT, DAMP, POSITION] --> B --> O[OUT]
```

- The window shows the tones from low to high. Each shines as long as it rings.
- Wood is short, bells and bowls ring long. High notes ring shorter than low ones, as they do in reality.

## Quick start

1. V/OCT and GATE from [JX-ARP](jx-arp.md), [JX-EDIT](jx-edit.md) or a keyboard, **OUT** to [JX-REV](jx-rev.md).
2. Or only press **TEST**.
3. Turn MATERIAL.

## Front panel

| Control | Range | What it does |
|---|---|---|
| DECAY | 0.1 … 10 s | How long it rings. |
| MATERIAL | WOOD, VIBES, KALIMBA, GLASS, BELL, BOWL | What is struck. |
| BRIGHT | 0 … 100 % (50) | How strong the high tones are and how long they ring. |
| POSITION | MID … EDGE | Where it is struck: round in the middle, thinner at the edge. |
| HARD | FELT … WOOD | The mallet. |
| VELOCITY | 0 … 100 % (70) | How much VEL matters. |
| DAMP | SHORT … OFF | How long it rings after the key is let go. OFF = to its end. |
| TUNE | ±1 semitone | Fine tuning. |
| TEST | button | Strikes once. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| V/OCT | 1 V/oct, polyphonic | Pitch, 0 V = C4. |
| GATE | Gate, polyphonic | Strikes at its start, damps at its end. |
| VELOCITY | 0–10 V | How hard it is struck. |
| AUDIO IN | Audio | Any sound makes it ring. |
| DECAY CV, BRIGHT CV, POSITION CV | CV | Add 10 % per volt. |
| MATERIAL CV | CV | Chooses the material, 1 V per step. |
| OUT | Audio, polyphonic | About ±5 V. |

## Everything it can do

- Six materials, from a dry marimba to a long singing bowl.
- Up to 16 notes at once, one per V/OCT channel.
- Mallet, place of the blow and damping, as on the real thing.
- Any sound can make it ring instead of the mallet.
- CV for DECAY, BRIGHT, POSITION and MATERIAL.

## Patch ideas

- **Music box:** KALIMBA, a fast arpeggio, a large JX-REV.
- **Marimba:** WOOD, HARD 30 %, notes around C3 to C5.
- **Ringing drums:** JX-DRM into AUDIO IN, V/OCT on the key of the song.

## Good to know

- BELL has a tone an octave below the note, as church bells do.
- Each voice rings on until another note takes its channel.

## See also

[JX-STR](jx-str.md) · [JX-ARP](jx-arp.md) · [JX-REV](jx-rev.md)
