# JX-ARP — Arpeggiator

Hold a chord and JX-ARP plays its notes one after the other, in time. Eight orders, up to four octaves, ten rhythms.

18 HP · Sequencing / time · Polyphonic in · [all modules](README.md)

<img src="img/jx-arp-front.png" alt="JX-ARP front" height="380"> <img src="img/jx-arp-back.png" alt="JX-ARP back (sockets)" height="380">

## What it does

Three held keys become a running melody that always fits the chord. The window shows the next steps: each bar is a note
at its height, the bright one sounds now, the short marks below are the rhythm, and the names of the held notes are at
the bottom.

## How it works

```mermaid
flowchart LR
  V[V/OCT, GATE, VEL: held keys] --> L[list of notes] --> M[MODE, OCTAVES: which note] --> O[V/OCT, GATE, VEL out]
  H[HOLD] --> L
  T{tempo} --> R[RATE, SWING] --> P[RHYTHM: play or rest] --> M
  TR[transport] -->|SYNC| T
  OWN[TEMPO] -->|OWN| T
  C[CLOCK] -->|one pulse, one step| P
```

- SYNC takes the tempo of PatchCore or the DAW. While that plays, the steps sit on its beat; while it stands, the first
  key starts them. OWN takes the TEMPO knob.
- The first note waits 10 ms, so all fingers of a chord are down before the order is decided.
- A key pressed a little too late (less than a quarter of a step) still plays at once.
- A rest does not skip a note: the melody goes on with the next step that plays.

## Quick start

1. Host MIDI **V/OCT, GATE, VEL** → the same inputs of JX-ARP. Set Host MIDI to 4 voices or more.
2. JX-ARP **V/OCT** → an oscillator, **GATE** → its envelope.
3. Hold a chord. Try MODE, then OCTAVES 2.

## Front panel

| Control | Range | What it does |
|---|---|---|
| MODE | see below (UP) | The order of the notes. |
| OCTAVES | 1 … 4 (1) | Repeats the chord this many octaves up. |
| RHYTHM | see below (STRAIGHT) | Which steps play and which are rests. |
| TEMPO | 30 … 300 BPM (120) | Its own tempo, used with OWN. |
| RATE | 1/1 … 1/32 (1/8) | Length of a step, T = triplet. |
| GATE | 5 … 100 % (50) | Length of the notes. TIE joins them into one long note. |
| SWING | 50 … 75 % (50) | Delays every second step: 66 % is a triplet feel. |
| SYNC / OWN | switch (SYNC) | Where the tempo comes from. |
| HOLD | button | Goes on when the keys are let go. The next chord replaces the old one. |
| RESET | button | Back to the first note. |

| MODE | Order of C E G B |
|---|---|
| UP | C E G B |
| DOWN | B G E C |
| UP / DOWN | C E G B G E |
| DOWN / UP | B G E C E G |
| IN / OUT | C B E G |
| AS PLAYED | as the keys went down |
| RANDOM | any, never the same twice in a row |
| CHORD | all together, one octave higher each time |

| RHYTHM | Steps (x plays) |
|---|---|
| STRAIGHT | `x` |
| GALLOP | `x.xx` |
| TURNED | `xxx.` |
| OFFBEAT | `..x.` |
| TRESILLO | `x..x..x.` |
| CINQUILLO | `x.xx.xx.` |
| PULSE | `x.x.x.xx` |
| DOTTED | `x..x..x..x..x.x.` |
| CLAVE | `x..x..x...x.x...` |
| BOSSA | `x..x..x...x..x..` |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| V/OCT in | CV, poly | Pitch of the held keys. |
| GATE in | Gate, poly | Which keys are down; empty = every channel of V/OCT is held all the time. |
| VEL in | CV, poly | Velocity of the keys. |
| CLOCK | Clock | Every pulse is one step. TEMPO, RATE and SWING are not used then. |
| RESET | Trigger | Back to the first note. |
| HOLD | Gate | Holds like the button. |
| V/OCT out | CV | Pitch of the note; polyphonic only with CHORD. |
| GATE out | Gate 10 V | While the note sounds. |
| VEL out | CV | Velocity of the key the note belongs to. |

## Everything it can do

- Eight orders of the notes, ten rhythms, up to four octaves.
- Steps from 1/1 to 1/32 with triplets and swing, in time with PatchCore, the DAW, a clock cable or its own tempo.
- HOLD keeps a chord going, from the button or a gate.
- The velocity of every key goes with its note.

## Patch ideas

- **Classic trance line:** RATE 1/16, OCTAVES 2, UP, GATE 40 %, a saw through [JX-FLT](jx-flt.md) and
  [JX-DLY](jx-dly.md).
- **Strummed groove:** MODE CHORD, RHYTHM CLAVE or BOSSA.
- **Moving bass:** hold two keys an octave apart, AS PLAYED, GALLOP.
- **Locked to drums:** x4 and RESET of [JX-CLK](jx-clk.md) into CLOCK and RESET.

## Good to know

- One key alone repeats; with OCTAVES it jumps through the octaves.
- Bypass sends the keys straight through, as if JX-ARP were not there.

## See also

[JX-CLK](jx-clk.md) · [JX-SEQ](jx-seq.md) · [JX-EUC](jx-euc.md) · [JX-QNT](jx-qnt.md)
