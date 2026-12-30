# Voice Pad

Synthetic choir that sings from "ooo" to "aaa".

Preset · Pad · Up to 8 notes at once · [all presets](README.md)

<img src="img/voice-pad.jpg" alt="Voice Pad: the patch" width="100%">

## What it does

Two saws are the vocal cords and three band-pass filters are the resonances of a mouth. It is a synth choir, not a recording.

## How it works

```mermaid
flowchart LR
  O[2 × JX-OSC saw: vocal cords] --> S[JX-MIX] --> F[3 × JX-FLT band-pass: mouth] --> M[JX-MIX 2] --> A[JX-AMP] --> C[JX-CHR] --> R[JX-REV]
  O -->|triangle: chest| M
  L[JX-LFO: vibrato] --> O
  W[mod wheel] --> G[JX-SLW] --> F
  E[JX-ENV] --> A
```

The wheel passes JX-SLW and moves the CUTOFF of each JX-FLT by a different amount (its first CV knob): 430 → 760, 800 → 1180 and 2500 → 2700 Hz.

## Quick start

1. **File → Open demo / example project**, choose **JXMP - Voice-Pad**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | The mouth: "ooo" → "aaa". |
| Velocity | Not used. |

- Hold slow chords around C3 to C5.
- Move the mod wheel during the chord: the choir opens its mouth. It follows smoothly, never in steps.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Vowel | Mod wheel | – | Down "ooo", up "aaa". |
| Vibrato speed | JX-LFO | RATE | 5.1 Hz now. |
| Vibrato depth | Both JX-OSC | FM | 0 = still voices. |
| Deep / middle / high part of the vowel | Top row, last JX-MIX | CH1 / CH2 / CH3 | Balance of the three resonances. |
| Chest | Top row, last JX-MIX | CH4 | Unfiltered warmth. |
| How much it "speaks" | All three JX-FLT | RESONANCE | More = clearer vowel, more synthetic. |
| Breath in / out | JX-ENV | ATTACK / RELEASE | Fade in and out. |
| Size of the choir | JX-CHR | MIX | More = more singers. |
| Church | JX-REV | MIX, DECAY | Amount and length. |

## Good to know

- With more than 8 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-OSC](../jx-osc.md) · [JX-FLT](../jx-flt.md) · [JX-SLW](../jx-slw.md) · [JX-CHR](../jx-chr.md)
