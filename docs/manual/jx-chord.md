# JX-CHORD — Chords

One note in, a whole chord out, always in the chosen key. The window tells you its name and shows its keys.

14 HP · Sequencing / time · Polyphonic out · [all modules](README.md)

<img src="img/jx-chord-front.png" alt="JX-CHORD front" height="380"> <img src="img/jx-chord-back.png" alt="JX-CHORD back (sockets)" height="380">

## What it does

Play with one finger, or let a sequencer send single notes: JX-CHORD adds the rest of the chord from the scale. In
C major a C gives C major, a D gives D minor, a B gives B diminished, so any key fits.

## How it works

```mermaid
flowchart LR
  V[V/OCT + OCTAVE] --> Q[nearest note of SCALE and ROOT] --> C[CHORD: every second note of the scale] --> I[INVERSION, SPREAD] --> O[V/OCT, one voice per note]
  Q --> B[BASS, one octave down]
  G[GATE] --> S[STRUM] --> GO[GATE, one per note]
```

- Major or minor is not a choice here, it follows from the scale. The Roman numeral says which step of the scale plays.
- **SMOOTH** keeps the notes as close as possible to the chord before, like a pianist who barely moves the hand.
- Notes that would grind are avoided: where the scale only has a half step for SUS 2, you get SUS 4 (and the other way
  round), and a NINTH with a half step stays a SEVENTH.
- ALL MAJOR and ALL MINOR ignore the key: every note gets the same kind of chord.

## Quick start

1. Host MIDI (1 voice) **V/OCT** and **GATE** → JX-CHORD.
2. JX-CHORD **V/OCT** → an oscillator, **GATE** → its envelope. They become polyphonic by themselves.
3. Set SCALE and ROOT, turn INVERSION to SMOOTH and play single keys.

## Front panel

| Control | Range | What it does |
|---|---|---|
| SCALE | major, minor, dorian, phrygian, lydian, mixolydian, harmonic minor, all major, all minor | Where the notes come from. |
| ROOT | C … B (C) | The note the scale starts on. |
| OCTAVE | −2 … +2 (0) | Moves the whole chord. |
| CHORD | see below (TRIAD) | How many notes and which. |
| INVERSION | root, 1st, 2nd, 3rd, SMOOTH (root) | Which note is the lowest. |
| SPREAD | CLOSE, OPEN, WIDE (CLOSE) | OPEN moves the second note an octave up, WIDE every second one. |
| STRUM | −80 … +80 ms (0) | Time from note to note: right from the bottom up, left from the top down. |
| TEST | button | Plays the chord. |

| CHORD | Notes of the scale | On C in C major |
|---|---|---|
| TRIAD | 1 3 5 | C |
| SEVENTH | 1 3 5 7 | Cmaj7 |
| NINTH | 1 3 5 7 9 | Cmaj9 |
| ADD 9 | 1 3 5 9 | Cadd9 |
| SIXTH | 1 3 5 6 | C6 |
| SUS 2 | 1 2 5 | Csus2 |
| SUS 4 | 1 4 5 | Csus4 |
| POWER | 1 5 8 | C5 |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| V/OCT in | CV | The note the chord stands on. |
| GATE in | Gate | Plays the chord; empty = it always sounds, with a short gap at every change. |
| ROOT | CV, V/oct | Adds to ROOT: changes the key. |
| CHORD | CV | Adds to CHORD, 1 V per position. |
| V/OCT out | CV, poly | 3 to 5 notes, the lowest first. |
| GATE out | Gate 10 V, poly | One gate per note, delayed by STRUM. |
| BASS | CV | The note the chord stands on, one octave down. |

## Everything it can do

- Eight kinds of chords, three to five notes each, always from the scale.
- Nine scales in every key, ALL MAJOR and ALL MINOR for the same chord on every note.
- Inversions, SMOOTH voice leading, open and wide spreads.
- Strumming up or down, and a separate bass note.
- CV for the key and the kind of chord.

## Patch ideas

- **One-finger pads:** SEVENTH, SMOOTH, OPEN, into a slow envelope.
- **Guitar strum:** STRUM +25 ms into [JX-STR](jx-str.md).
- **A chord that plays itself:** V/OCT and GATE → [JX-ARP](jx-arp.md).
- **Song from a sequencer:** [JX-SEQ](jx-seq.md) sends one note per bar, BASS plays a second voice.

## Good to know

- In the window, `Am7/C` means A minor 7 with C as the lowest note.
- The black keys are always written with a sharp (A#, not Bb).

## See also

[JX-QNT](jx-qnt.md) · [JX-ARP](jx-arp.md) · [JX-PLY](jx-ply.md) · [JX-STR](jx-str.md)
