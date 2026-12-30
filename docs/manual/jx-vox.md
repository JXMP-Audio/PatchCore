# JX-VOX — Vocoder

A voice makes a synth speak: the robot voice, with saws of its own.

14 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-vox-front.png" alt="JX-VOX front" height="380"> <img src="img/jx-vox-back.png" alt="JX-VOX back (sockets)" height="380">

## What it does

A vocoder listens to a voice in twenty bands and opens the same twenty bands of a synth sound. The words come from the voice, the
notes from the synth.

## How it works

```mermaid
flowchart LR
  V[VOICE] --> G[GAIN] --> A[20 bands: how loud is each] --> F[FREEZE]
  C[CARRIER or built-in saws from V/OCT] --> B[20 bands, moved by FORMANT]
  N[HISS] --> B
  F --> X[each band opens its partner]
  B --> X --> W[WIDTH, LEVEL] --> O[OUT L / R]
  G -- VOICE knob --> O
```

- The window shows the twenty bands, low on the left. They follow the voice.
- With nothing in CARRIER the module plays saws from V/OCT, one for each note of a chord.

## Quick start

1. Something that speaks into **VOICE**: a recording from [JX-SMPL](jx-smpl.md), or a microphone (below).
2. A chord into **V/OCT**, for example from [JX-CHORD](jx-chord.md).
3. **OUT L / R** to the output. Turn GAIN up until the bars reach the upper half.

**A microphone:** choose it as *Input* in the sound settings (with PipeWire / JACK the system routes it), then patch the upper output of
Host Audio into VOICE. Use headphones: a microphone that hears the speakers howls.

## Front panel

| Control | Range | What it does |
|---|---|---|
| FORMANT | -12 … +12 semitones (0) | Moves the vowels, not the notes: a giant to the left, a dwarf to the right. |
| RELEASE | 10 … 400 ms | How fast the bands close. Short = clear words, long = a pad. |
| HISS | 0 … 100 % (50) | Noise in the high bands, for S, T and F. |
| WIDTH | 0 … 100 % (40) | Spreads the bands between left and right. |
| VOICE | 0 … 100 % (0) | Adds the voice itself. |
| LEVEL | 0 … 100 % (80) | Loudness of the vocoder. |
| GAIN | 0 … 30 dB (0) | Lifts a quiet microphone. |
| OCTAVE | -2 … +2 | Octave of the built-in saws. |
| FREEZE | button | Holds the vowel of this moment. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| VOICE | Audio | What speaks. |
| CARRIER | Audio | What is made to speak. Empty = the built-in saws. |
| V/OCT | 1 V/oct, polyphonic | Notes of the built-in saws. |
| GATE | Gate, polyphonic | Lets them sound while a key is held. Empty = always. |
| FORMANT CV | CV | Moves FORMANT, 12 semitones per 5 V. |
| FREEZE | Gate | Freezes while it is high. |
| OUT L, OUT R | Audio | The stereo output. |

## Everything it can do

- Twenty bands, with its own saws or any sound as the carrier.
- Whole chords, one note per V/OCT channel.
- FORMANT makes the voice bigger or smaller without changing the notes.
- FREEZE holds a vowel, from the button or a gate.
- GAIN for a microphone straight from the sound card.

## Patch ideas

- **Robot choir:** JX-SEQ → JX-CHORD → V/OCT, a recorded sentence into VOICE.
- **Talking drums:** a drum loop into VOICE, a pad into CARRIER.
- **A pad from one word:** RELEASE long, press FREEZE on a vowel.

## Good to know

- The carrier must be rich: a saw or noise speaks well, a sine hardly at all.
- The words are clearest with HISS above 40 % and RELEASE short.

## See also

[JX-CHORD](jx-chord.md) · [JX-SMPL](jx-smpl.md) · [JX-GRN](jx-grn.md)
