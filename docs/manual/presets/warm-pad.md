# Warm Pad

Soft, slowly breathing chords.

Preset · Pad · Up to 10 notes at once · [all presets](README.md)

<img src="img/warm-pad.jpg" alt="Warm Pad: the patch" width="100%">

## What it does

Three soft saws and a slowly changing pulse per note, a filter that drifts on its own, an ensemble and a big hall.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1: three saws] --> M[JX-MIX] --> F[JX-FLT 24 dB] --> A[JX-AMP] --> C[JX-CHR] --> R[JX-REV]
  O2[JX-OSC 2: pulse] --> M
  L[JX-LFO] -->|pulse width| O2
  L --> M2[JX-MIX 2] --> F
  W[mod wheel] --> M2
  E1[JX-ENV 1] --> F
  E2[JX-ENV 2] --> A
```

JX-LFO moves the pulse width of the second oscillator and, together with the wheel in the lower JX-MIX, the filter cutoff.

## Quick start

1. Press `F5` (Presets) and click **Warm Pad**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Opens the filter, almost two octaves. |
| Velocity | Not used. |

- Hold chords of three or four notes and change them slowly; the notes overlap by themselves.
- Use the mod wheel to bring the pad forward in a chorus.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BRIGHT** | Opens the filter. |
| **ATTACK** | How slowly the chord comes in. |
| **DRIFT** | How much the tone wanders by itself. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Brightness | JX-FLT | CUTOFF | Right = brighter. |
| **2** | Width | 1st JX-OSC | DETUNE | How far its three saws are apart. |
| **3** | Fade in | Lower row, 2nd JX-ENV | ATTACK | 0.65 s now. |
| **4** | Fade out | Lower row, 2nd JX-ENV | RELEASE | 1.7 s now. |
| **5** | Drift | Lower row, JX-MIX | CH1 | How far the filter moves on its own; 0 = still. |
| **6** | Drift speed | JX-LFO | RATE | One sway takes about 8 s. |
| **7** | Range of the wheel | Lower row, JX-MIX | CH2 | How far the wheel opens the filter. |
| **8** | Space | JX-REV | MIX, SIZE | Amount and size. |
| **9** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 10 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-LFO](../jx-lfo.md) · [JX-FLT](../jx-flt.md) · [JX-CHR](../jx-chr.md) · [JX-REV](../jx-rev.md) · [JX-MACRO](../jx-macro.md)
