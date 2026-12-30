# Wurli

Reed electric piano of the early 1970s, through a small amp with tremolo.

Preset · Keys · Up to 10 notes at once · [all presets](README.md)

<img src="img/wurli.jpg" alt="Wurli: the patch" width="100%">

## What it does

A struck metal reed: almost pure when you play softly, hollow and barking when you dig in. A small amp that is about to
break up and a slow tremolo finish the sound.

## How it works

```mermaid
flowchart LR
  O1[JX-OSC 1: reed] --> A1[JX-AMP] --> M[JX-MIX × velocity]
  O2[JX-OSC 2: edge] --> A1
  E1[JX-ENV 1] --> A1
  E2[JX-ENV 2] --> A1
  M -->|FM| O3[JX-OSC 3 sine] --> A2[JX-AMP] --> T[JX-TAPE: amp] --> A3[JX-AMP: tremolo] --> R[JX-REV]
  E3[JX-ENV 3] --> A2
  V[velocity] --> A2
  L[JX-LFO × depth] --> A3
  W[mod wheel] --> D[JX-ATT: depth] --> L
```

JX-OSC 1 runs at the played pitch and gives every overtone, JX-OSC 2 an octave higher adds the hollow edge that dies away
first. Velocity opens both in JX-MIX, and the sum goes to FM (LIN) of JX-OSC 3, which is what you hear.

## Quick start

1. Press `F5` (Presets) and click **Wurli**.
2. Play a MIDI keyboard, or a MIDI track in your DAW.

## Playing

| On the keyboard | What it does |
|---|---|
| Mod wheel | Deeper tremolo. |
| Velocity | Bark and loudness. |

- Short chords on the off-beats with a bass note on the beat: that is its home.
- Play accents clearly harder than the rest. The bark comes only then.

## Macros

The quickest way to change the sound: the big knobs of JX-MACRO, **M** in the picture.

| Knob | What it does |
|---|---|
| **BARK** | How much a hard key barks. |
| **DIRT** | Clean ↔ an amp turned up too far. |
| **TREMOLO** | How deep the tremolo is. |
| **SPACE** | Amount of reverb. |

## Controls

The numbers are those in the picture at the top.

| No. | To change | Module | Control | What it does |
|---|---|---|---|---|
| **1** | Bark | 3rd JX-OSC | FM | How much the other two bend the tone. 0 = plain sine. |
| **2** | Reed | JX-MIX | CH1 | Warm overtones. |
| **3** | Edge | JX-MIX | CH2 | The hollow bite at the start of a note. |
| **4** | Length of the note | Lower row, 3rd JX-ENV | DECAY, RELEASE | While the key is held / after it. |
| **5** | Dirt | JX-TAPE | DRIVE | Clean ↔ an amp turned up too far. Chords get dirtier than single notes. |
| **6** | Age of the speaker | JX-TAPE | AGE | To the right darker. |
| **7** | Speed of the tremolo | JX-LFO | RATE | 5.6 Hz now, as on the real one. |
| **8** | Depth of the tremolo | JX-ATT | OFFSET, row 1 | Without the wheel; 0 = none. |
| **9** | Room | JX-REV | MIX | Amount of reverb. |
| **10** | Volume of the whole preset | Host Audio | Level | The last knob before your speakers or DAW. |

## Good to know

- With more than 10 notes the oldest one gives way.
- WOW and FLUTTER of JX-TAPE are at 0, so it stays in tune. A little WOW makes an old, tired instrument of it.
- The cables are on the back of the rack: `Tab` turns it round.

## See also

[JX-OSC](../jx-osc.md) · [JX-ENV](../jx-env.md) · [JX-TAPE](../jx-tape.md) · [JX-LFO](../jx-lfo.md) · [JX-MACRO](../jx-macro.md)
