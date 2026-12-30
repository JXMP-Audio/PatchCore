# Organ

Drawbar organ with percussion and a rotating speaker.

Preset · Keys · Up to 10 notes at once · [all presets](README.md)

<img src="img/organ.jpg" alt="Organ: the patch" width="100%">

## What it does

Four sines are the drawbars, a fifth is the click of the percussion, and the sound goes through a speaker whose rotor needs time to speed up.

## How it works

```mermaid
flowchart LR
  B[4 × JX-OSC sine: the drawbars] --> M1[JX-MIX 1] --> M2[JX-MIX 2] --> C[JX-CHR: horn]
  P[JX-OSC 5: percussion] --> M2
  E1[JX-ENV 1, 2] --> M2
  C --> L[JX-MIX 3 left] --> R[JX-REV]
  C --> Q[JX-MIX 4 right] --> R
  W[mod wheel] --> S[JX-SLW: heavy rotor] --> C
  S --> F[2 × JX-LFO] --> L & Q
```

The mod wheel goes through JX-SLW to RATE of JX-CHR (pitch sway) and to both JX-LFO. The second JX-LFO is inverted, so the last two JX-MIX open left and right in turn: the sound goes round.

## Quick start

1. **File → Open demo / example project**, choose **JXMP - Organ**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Rotating speaker: slow → fast. |
| Velocity | Not used, as on a real organ. |

- **Vibrato / rotating speaker:** the mod wheel. Down = slow (0.7 turns a second), up = fast (about 6.4). It takes about a second to speed up and longer to slow down, as the real rotor did.
- Push the wheel up on a held chord and pull it back for the next phrase.
- Every key is equally loud; play short and long notes for expression.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Drawbar 16' | Top row, 1st JX-MIX | CH1 | An octave below: weight. |
| Drawbar 8' | Top row, 1st JX-MIX | CH2 | The played note. |
| Drawbar 5⅓' | Top row, 1st JX-MIX | CH3 | A fifth above: the hollow organ colour. |
| Drawbar 4' | Top row, 1st JX-MIX | CH4 | An octave above: brightness. |
| Percussion | Top row, 2nd JX-MIX | CH2 | The "tock" at the start of a note; 0 = off. |
| Percussion length | Middle row, 2nd JX-ENV | DECAY | 0.3 s now. |
| Slow speed of the rotor | Both JX-LFO (set them the same) | RATE | 0.7 Hz now. |
| How much faster with the wheel | Both JX-LFO (set them the same) | RATE CV | More = faster at the top. |
| Speeding up / slowing down | JX-SLW | RISE / FALL | How heavy the rotor is. |
| Vibrato depth | JX-CHR | DEPTH | How far the pitch sways. |
| Tremolo depth | Middle row, last two JX-MIX | CH2 | How much the loudness swings; 0 = none. |
| Room | JX-REV | MIX | Amount. |

## Good to know

- With more than 10 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-OSC](../jx-osc.md) · [JX-MIX](../jx-mix.md) · [JX-SLW](../jx-slw.md) · [JX-CHR](../jx-chr.md) · [JX-LFO](../jx-lfo.md)
