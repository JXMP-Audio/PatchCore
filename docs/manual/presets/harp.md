# Harp

Concert harp that rings on.

Preset · Plucked · Up to 16 notes at once · [all presets](README.md)

<img src="img/harp.jpg" alt="Harp: the patch" width="100%">

## What it does

JX-STR plucked near its middle by a soft finger, with long strings that keep ringing after the key, in a hall.

## How it works

```mermaid
flowchart LR
  K[V/OCT, GATE, velocity] --> S[JX-STR: strings and box] --> M[JX-MIX] --> R[JX-REV: hall]
```

The same module as in Guitar, only set differently: longer DAMP, POSITION near the middle, softer HARD.

## Quick start

1. **File → Open demo / example project**, choose **JXMP - Harp**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Not used. |
| Velocity | Loudness and brightness. |

- Roll chords from the bottom up and run up and down scales; the notes blend into each other.
- No sustain pedal is needed.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Ringing after the key | JX-STR | DAMP | Left = dry, right = everything blends. |
| Ringing while held | JX-STR | DECAY | 9 s now. |
| Roundness | JX-STR | POSITION | Right = rounder. |
| Finger | JX-STR | HARD | Right = more nail. |
| Brightness | JX-STR | BRIGHT | Right = metal strings. |
| Volume | JX-MIX | CH1 | Before the hall. |
| Hall | JX-REV | MIX, DECAY | Amount and length. |

## Good to know

- With more than 16 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-STR](../jx-str.md) · [JX-REV](../jx-rev.md)
