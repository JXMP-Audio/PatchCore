# Guitar

Plucked guitar without any oscillator.

Preset · Plucked · Up to 8 notes at once · [all presets](README.md)

<img src="img/guitar.jpg" alt="Guitar: the patch" width="100%">

## What it does

JX-STR is the strings and the wooden box; there is no filter and no envelope, because a string fades by itself.

## How it works

```mermaid
flowchart LR
  K[V/OCT, GATE, velocity] --> S[JX-STR: strings and box] --> R[JX-REV: room]
```

V/OCT, GATE and velocity go straight to JX-STR and from there to JX-REV.

## Quick start

1. **File → Open demo / example project**, choose **JXMP - Guitar**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Not used. |
| Velocity | Loudness and brightness. |

- Hold the keys: a string rings while its key is down and is damped when you let go.
- Pick chords note by note, or roll them quickly for a strum.
- Best between E2 and E5.

## Controls

| To change | Module | Control | What it does |
|---|---|---|---|
| Nylon ↔ steel | JX-STR | BRIGHT | Left = nylon, right = steel. |
| Finger ↔ pick | JX-STR | HARD | What plucks the string. |
| Place of the hand | JX-STR | POSITION | Left = thin at the bridge, right = round and hollow. |
| Ringing | JX-STR | DECAY | While the key is held. |
| Muting | JX-STR | DAMP | After the key; fully left = palm-mute feel. |
| Wooden box | JX-STR | BOX | 0 = solid body. |
| Room | JX-REV | MIX | Amount. |

## Good to know

- With more than 8 notes the oldest one gives way.
- The cables are on the back of the rack: `Tab` turns it round.
- Volume of the whole preset: **Level** on Host Audio, at the right end.

## See also

[JX-STR](../jx-str.md) · [JX-REV](../jx-rev.md)
