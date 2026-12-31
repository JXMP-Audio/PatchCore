# Soft Strings

Slow, dark strings for quiet songs.

Preset · Strings · Up to 10 notes at once · [all presets](README.md)

<img src="img/soft-strings.jpg" alt="Soft Strings: the patch" width="100%">

## What it does

Long strings that swell slowly and fade slowly, with a dark, round tone in a wide hall: the strings of [Lullaby](lullaby.md).

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1 saw] --> M[JX-MIX] --> F[JX-FLT 24 dB] --> A[JX-AMP] --> C[JX-CHR ensemble] --> R[JX-REV]
  O2[JX-OSC 2 saw, +1 octave] --> M
  E[JX-ENV] --> F & A
  W[mod wheel] --> F
```

Built like [String Machine](string-machine.md), with a slower bow, a darker 24 dB filter, fewer violins and more hall.

## Quick start

1. Press `F5` (Presets) and click **Soft Strings**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, 1.5 octaves. |
| Velocity | Not used. |

- Hold two to four notes and change them slowly; keep the notes two chords share.
- Press a key a little before the beat: the bow needs almost a second to speak.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Opens the filter. |
| **ENSEMBLE** | How many players; 0 = one. |
| **ATTACK** | Quick ↔ slow bow. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Orchestra | JX-CHR | MIX, DEPTH | MIX left = a plain organ-like tone, right = many players. |
| **2** | Violins | JX-MIX | CH2 | The octave above. |
| **3** | Cellos | JX-MIX | CH1 | The played octave. |
| **4** | Brightness | JX-FLT | CUTOFF | Right = more bow. |
| **5** | Bow speed | JX-ENV | ATTACK | Short = stabs, long = swells. |
| **6** | Fade out | JX-ENV | RELEASE | 1.8 s now. |
| **7** | Hall | JX-REV | MIX | Amount. |
| **8** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 10 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-CHR](../jx-chr.md) · [JX-FLT](../jx-flt.md) · [JX-MACRO](../jx-macro.md)
