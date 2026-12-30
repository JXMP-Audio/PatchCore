# JX-CMP — Compressor

A stereo compressor: it turns the loud parts down, so the rest can be louder. With a cable in SIDECHAIN another sound,
such as a kick, decides when.

14 HP · Effect · Stereo · [all modules](README.md)

<img src="img/jx-cmp-front.png" alt="JX-CMP front" height="380"> <img src="img/jx-cmp-back.png" alt="JX-CMP back (sockets)" height="380">

## What it does

Everything louder than THRESHOLD is turned down by RATIO. Drums get denser, a bass gets even, and a pad can duck out of
the way of every kick. The needle shows how many dB are taken away right now.

## How it works

```mermaid
flowchart LR
  I[IN L / R] --> D[1.5 ms delay] --> G[gain, the same for both sides] --> X[MIX] --> O[OUT L / R]
  D --> X
  I -->|nothing in SIDECHAIN| K[LOW CUT]
  S[SIDECHAIN] --> K
  K --> P[peak above THRESHOLD, RATIO] --> T[ATTACK / RELEASE] --> G
  T --> C[GR CV]
```

- The sound comes out 1.5 ms late, so the gain is already down when a hit arrives.
- 0 dB is a peak of 5 V. The curve bends softly over 6 dB around THRESHOLD.
- Left and right always get the same gain, so the stereo picture stays in place.

## Quick start

1. Sound → **IN L** (and **IN R**), **OUT L / R** to the console.
2. Turn THRESHOLD left until the needle moves by 3 to 6 dB on the loud parts.
3. Bring the level back with MAKEUP.

## Front panel

| Control | Range | What it does |
|---|---|---|
| Meter | 0 … 20 dB | What is taken away now. |
| THRESHOLD | −40 … 0 dB (−18) | Louder than this gets turned down. |
| RATIO | 1 … 20 (4) | How much: at 4, 4 dB too loud become 1 dB. 20 is a wall. |
| MAKEUP | 0 … 24 dB (0) | Brings the level back up. |
| ATTACK | 0.1 … 100 ms (5) | How fast it turns down. Slow lets the start of a hit through. |
| RELEASE | 10 ms … 2 s (150 ms) | How fast it comes back. |
| MIX | 0 … 100 % (100) | Untouched to compressed. |
| LOW CUT | off, 20 … 500 Hz (off) | Makes the compressor deaf to deep notes; the sound itself is not cut. |
| LISTEN | button | Hear what the compressor listens to. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| IN L | Audio | Left (or mono) input; a polyphonic cable is summed. |
| IN R | Audio | Right input; empty = IN L. |
| SIDECHAIN | Audio | The sound that decides; empty = the input itself. |
| THRESH CV | CV | Adds to THRESHOLD, 4 dB per volt. |
| RATIO CV | CV | Adds to RATIO, 1 V per 10 % of the knob. |
| MAKEUP CV | CV | Adds to MAKEUP, 2.4 dB per volt. |
| OUT L, OUT R | Audio | The result, at most ±12 V. |
| GR CV | CV 0–10 V | What is taken away, 0 to 20 dB. |

## Everything it can do

- From gentle levelling to a hard wall, on mono or stereo sound.
- Another sound can decide through SIDECHAIN; LISTEN lets you hear it.
- LOW CUT keeps the bass from pumping everything else.
- MIX blends the untouched sound in, already in time.
- CV for THRESHOLD, RATIO and MAKEUP, and the gain reduction as a CV output.

## Patch ideas

- **Pumping pad:** a pad into IN L / R, the KICK output of [JX-DRM](jx-drm.md) into SIDECHAIN too. THRESHOLD −26 dB,
  RATIO 8, ATTACK 1 ms, RELEASE 130 ms.
- **Dense drums:** the MIX of [JX-DRM](jx-drm.md), THRESHOLD −26 dB, RATIO 4, ATTACK 0.5 ms, RELEASE 90 ms, MAKEUP 6 dB.
  Less MIX keeps more of the hit.
- **Even bass:** RATIO 4, ATTACK 10 ms, RELEASE 150 ms, 3 to 6 dB on the needle.
- **Filter that follows the drums:** GR CV into a CV of [JX-FLT](jx-flt.md).

## Good to know

- Mixed with the same sound that did not pass JX-CMP, the 1.5 ms delay makes the tone hollow. Use MIX instead: there
  both parts are equally late.

## See also

[JX-DRM](jx-drm.md) · [JX-CONSOLE](jx-console.md) · [JX-AMP](jx-amp.md)
