# JX-LOOP — Looper

Records what you play and repeats it, layer over layer. It can start and end exactly on the bar, and the loop is saved
with the patch.

18 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-loop-front.png" alt="JX-LOOP front" height="380"> <img src="img/jx-loop-back.png" alt="JX-LOOP back (sockets)" height="380">

## What it does

Press REC, play, press REC again: what you played goes round. Press REC once more and add the next part on top. The ring
is the loop: one turn is one round, the bright line is where it plays.

## How it works

```mermaid
flowchart LR
  I[IN L / R] --> R[loop, up to 60 s] --> S[HALF, REVERSE] --> L[LOOP] --> O[OUT L / R]
  I --> D[INPUT] --> O
  R -->|KEEP| R
  B[bars: transport or CLOCK] --> R
```

- The first REC records, the second ends the loop and plays it at once. From then on REC adds layers (DUB).
- The end of the loop goes over into what sounded just before its start, so there is no click and the first hit stays
  sharp.
- With bars known, REC waits for the next bar. Press it again up to a quarter of a bar late and the loop still ends on
  the bar that has just gone.

## Quick start

1. Sound → **IN L** (and **IN R**), **OUT L / R** to the console.
2. Press **REC**, play, press **REC** at the end of the phrase.
3. Press **REC** again to add something, once more to stop adding. **UNDO** takes that layer back.

## Front panel

| Control | Range | What it does |
|---|---|---|
| REC / DUB | button | Records, ends the loop, then starts and ends a layer. Blinks while it waits for the bar. |
| PLAY | button | Stop, or play from the start. |
| UNDO | button | Takes the last layer back, once more and it is there again. After CLEAR it brings the loop back. |
| CLEAR | button | Empties the looper. |
| LOOP | 0 … 100 % (100) | Loudness of the loop. |
| INPUT | 0 … 100 % (100) | Loudness of what comes in, at the output. It is always recorded in full. |
| KEEP | 0 … 100 % (100) | What is left of the old layers after a round of DUB. Below 100 % they fade away. |
| LENGTH | FREE, 1, 2, 4, 8 bars (FREE) | Ends the recording by itself. |
| SYNC / FREE | switch (SYNC) | SYNC: on the bars of PatchCore or the DAW while it plays. FREE: at once. |
| HALF | button | Twice as slow and an octave lower. |
| REVERSE | button | Backwards. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| IN L | Audio | Left (or mono) input; a polyphonic cable is summed. |
| IN R | Audio | Right input; empty = IN L. |
| CLOCK | Clock | One pulse per bar, e.g. /4 of [JX-CLK](jx-clk.md); used instead of the transport. |
| REC, PLAY, UNDO | Trigger | Press the buttons. |
| OUT L, OUT R | Audio | The loop and the input, at most ±12 V. |
| START | Trigger | Each time the loop starts again. |

## Everything it can do

- Up to 60 s in stereo, with as many layers as you like.
- Starts and ends on the bar, by the transport or a clock cable, or freely.
- UNDO and redo of the last layer, KEEP for layers that fade away.
- Half speed and backwards, also while you record.
- Triggers for REC, PLAY and UNDO, and a START output for other modules.

## Patch ideas

- **Band of one:** LENGTH 4, SYNC, drums from [JX-DRM](jx-drm.md) running; bass, then chords, then a melody as layers.
- **Fading clouds:** DUB always on, KEEP 70 %, [JX-REV](jx-rev.md) behind it.
- **Bass from a guitar:** record a phrase, then HALF.
- **Loop as material:** OUT into [JX-GRN](jx-grn.md).

## Good to know

- 60 s is the most. A longer recording ends there and starts to play.
- If the tempo changes, the loop itself keeps its speed: it is cut at the bar, or silent until the next one.
- A layer recorded with HALF or REVERSE on is stored the way you hear it.
- Saving the patch saves the loop too, but not the layer that UNDO keeps.

## See also

[JX-DLY](jx-dly.md) · [JX-GRN](jx-grn.md) · [JX-SMPL](jx-smpl.md) · [JX-CLK](jx-clk.md)
