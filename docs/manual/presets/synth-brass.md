# Synth Brass

1980s brass stabs and fanfares.

Preset · Brass · Up to 8 notes at once · [all presets](README.md)

<img src="img/synth-brass.jpg" alt="Synth Brass: the patch" width="100%">

## What it does

Two saws a few cents apart and a filter that swells open like a horn being blown.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1 saw] --> M[JX-MIX] --> F[JX-FLT 24 dB] --> A[JX-AMP] --> C[JX-CHR] --> R[JX-REV]
  O2[JX-OSC 2 saw] --> M
  E1[JX-ENV 1 × velocity] --> F
  W[mod wheel] --> F
  E2[JX-ENV 2] --> A
```

Channel 2 of JX-AMP multiplies the filter envelope by velocity before it reaches ENV of JX-FLT; channel 1 is the loudness.

## Quick start

1. **File → Open demo / example project**, choose **JXMP - Synth-Brass**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, 1.2 octaves. |
| Velocity | Brightness. |

- Play short chords with a bass note in the left hand.
- Hit harder and the "horns" blow harder: brighter, not much louder.
- Swell a held chord with the mod wheel.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Blow | JX-FLT | ENV | How far each note opens the filter. |
| Start of the blow | Lower row, 1st JX-ENV | ATTACK | Short = stab, long = swell. |
| Fall after the start | Lower row, 1st JX-ENV | DECAY, SUSTAIN | How fast and how far it darkens. |
| Brightness | JX-FLT | CUTOFF | The darkest point. |
| Width | Both JX-OSC | FREQ | Now 3 cents down and up; further = fatter. |
| Chorus | JX-CHR | MIX | Amount. |
| Volume | JX-AMP | LEVEL of channel 1 | Loudness of the sound. |
| Hall | JX-REV | MIX | Amount. |

## Good to know

- With more than 8 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-OSC](../jx-osc.md) · [JX-FLT](../jx-flt.md) · [JX-ENV](../jx-env.md) · [JX-CHR](../jx-chr.md)
