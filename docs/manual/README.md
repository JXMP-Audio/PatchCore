# JXMP modules — manual

**Modules** | [Presets](presets/README.md)

One page per module. In PatchCore, right-click a module and choose **Info › User manual**: its page opens here.

Every page has the same parts: *What it does*, *How it works* (with a signal-flow picture), *Quick start*, the
*Front panel* and *Back panel* tables, *Everything it can do*, *Patch ideas*, *Good to know* and *See also*.

**The rack has two sides.** JXMP modules have their knobs on the front and their sockets on the back: `Tab` turns the
rack (or `F1` front and `F2` back). Basic modules (Host MIDI, Host Audio, other plugins) have their sockets on the front;
a [patchbay](jx-pb.md) connects the two sides. `F3` opens the Mixer view of [JX-CONSOLE](jx-console.md), `F4` the
[Editor](jx-edit.md). All keys are in the top bar under **Shortcuts**.

**Turning knobs.** Drag a knob up or down. On Linux and Windows PatchCore hides the pointer while you drag, so the edge
of the screen never stops you. **View → Hide the pointer while dragging** switches that off.

**Learning.** **Learn** in the top bar holds 34 interactive lessons in six categories: 1 Basics, 2 Sound synthesis,
3 Rhythm and sequences, 4 Effects and mix, 5 Editor and song, 6 Advanced (polyphony, the sampler, FM, deeper modulation,
plugins in JX-NEST). Each step says why, what to do, and what
just happened; PatchCore checks your patch as you go. **View → Language** switches the lesson controls to Czech; the lesson texts are in English for now (more will follow).

## Sound sources

| | Module | What it is |
|---|---|---|
| <img src="img/jx-osc-front.png" height="90"> | [JX-OSC](jx-osc.md) · VCO | Oscillator: four shapes, morph, sub, unison up to 7 voices. |
| <img src="img/jx-str-front.png" height="90"> | [JX-STR](jx-str.md) · String | A plucked string without an oscillator; any sound can make it ring. |
| <img src="img/jx-wave-front.png" height="90"> | [JX-WAVE](jx-wave.md) · Wavetable | Walks smoothly through seven families of waves. |
| <img src="img/jx-bell-front.png" height="90"> | [JX-BELL](jx-bell.md) · Bell | Struck wood, vibes, kalimba, glass, bells and bowls. |
| <img src="img/jx-nse-front.png" height="90"> | [JX-NSE](jx-nse.md) · Noise | Seven colours of noise. |
| <img src="img/jx-drm-front.png" height="90"> | [JX-DRM](jx-drm.md) · Drums | Kick, snare, hi-hat, clap. |
| <img src="img/jx-smpl-front.png" height="90"> | [JX-SMPL](jx-smpl.md) · Sampler | 16 sample slots with editing, loops, envelopes and recording. |
| <img src="img/jx-nest-front.png" height="90"> | [JX-NEST](jx-nest.md) · Plugin host | A VST3 / CLAP / LV2 plugin inside the patch. |

## Filters and shapers

| | Module | What it is |
|---|---|---|
| <img src="img/jx-flt-front.png" height="90"> | [JX-FLT](jx-flt.md) · VCF | Ladder filter: LP, BP, HP, notch, 12 / 24 dB. |
| <img src="img/jx-fld-front.png" height="90"> | [JX-FLD](jx-fld.md) · Folder | Wavefolder. |
| <img src="img/jx-rng-front.png" height="90"> | [JX-RNG](jx-rng.md) · Ring | Ring modulator. |

## Envelopes and modulation

| | Module | What it is |
|---|---|---|
| <img src="img/jx-env-front.png" height="90"> | [JX-ENV](jx-env.md) · ADSR | Envelope with ADSR, AD and LOOP modes. |
| <img src="img/jx-lfo-front.png" height="90"> | [JX-LFO](jx-lfo.md) · LFO | Low-frequency oscillator with clock sync. |
| <img src="img/jx-rnd-front.png" height="90"> | [JX-RND](jx-rnd.md) · Random | Stepped and smooth random, sample & hold. |
| <img src="img/jx-slw-front.png" height="90"> | [JX-SLW](jx-slw.md) · Slew | Glide and slew limiter. |

## Sequencing and time

| | Module | What it is |
|---|---|---|
| <img src="img/jx-edit-front.png" height="90"> | [JX-EDIT](jx-edit.md) · Editor | Piano roll for whole songs (F4). |
| <img src="img/jx-clk-front.png" height="90"> | [JX-CLK](jx-clk.md) · Clock | Master clock with divisions and swing. |
| <img src="img/jx-arp-front.png" height="90"> | [JX-ARP](jx-arp.md) · Arpeggiator | Plays a held chord note by note: eight orders, ten rhythms, hold. |
| <img src="img/jx-seq-front.png" height="90"> | [JX-SEQ](jx-seq.md) · SEQ | Eight-step sequencer. |
| <img src="img/jx-euc-front.png" height="90"> | [JX-EUC](jx-euc.md) · Euclid | Four Euclidean rhythm tracks. |
| <img src="img/jx-qnt-front.png" height="90"> | [JX-QNT](jx-qnt.md) · Quantizer | Pitch to the nearest note of a scale. |
| <img src="img/jx-chord-front.png" height="90"> | [JX-CHORD](jx-chord.md) · Chord | One note becomes a chord of the chosen key, with its name in the window. |

## Effects

| | Module | What it is |
|---|---|---|
| <img src="img/jx-dly-front.png" height="90"> | [JX-DLY](jx-dly.md) · Delay | Mono delay up to 10 s. |
| <img src="img/jx-rev-front.png" height="90"> | [JX-REV](jx-rev.md) · Reverb | Stereo reverb: plate, hall, room. |
| <img src="img/jx-chr-front.png" height="90"> | [JX-CHR](jx-chr.md) · Chorus | Stereo chorus and ensemble. |
| <img src="img/jx-phase-front.png" height="90"> | [JX-PHASE](jx-phase.md) · Phaser | Phaser with 4 or 8 stages and flanger, with the notches in the window. |
| <img src="img/jx-cmp-front.png" height="90"> | [JX-CMP](jx-cmp.md) · Compressor | Stereo compressor with sidechain and a needle meter. |
| <img src="img/jx-eq-front.png" height="90"> | [JX-EQ](jx-eq.md) · Equalizer | Four bands, a curve to drag and the sound behind it. |
| <img src="img/jx-grn-front.png" height="90"> | [JX-GRN](jx-grn.md) · Grains | Granular texture from a sample or live sound, with freeze. |
| <img src="img/jx-vox-front.png" height="90"> | [JX-VOX](jx-vox.md) · Vocoder | A voice makes a synth speak; with built-in saws. |
| <img src="img/jx-tape-front.png" height="90"> | [JX-TAPE](jx-tape.md) · Tape | An old tape machine: warm, unsteady, and it can be stopped. |
| <img src="img/jx-glitch-front.png" height="90"> | [JX-GLITCH](jx-glitch.md) · Glitch | Slices on the beat: stutter, reverse, half speed, cut. |
| <img src="img/jx-loop-front.png" height="90"> | [JX-LOOP](jx-loop.md) · Loop | Stereo looper with layers, undo, half speed and reverse, always on the bar. |

## Mixing and routing

| | Module | What it is |
|---|---|---|
| <img src="img/jx-console-front.png" height="90"> | [JX-CONSOLE](jx-console.md) · Console 4–32 | The song mixer with EQ, sends and the Mixer view (F3). |
| <img src="img/jx-mix-front.png" height="90"> | [JX-MIX](jx-mix.md) · Mixer | Four-channel utility mixer. |
| <img src="img/jx-amp-front.png" height="90"> | [JX-AMP](jx-amp.md) · VCA | Two VCAs. |
| <img src="img/jx-sw-front.png" height="90"> | [JX-SW](jx-sw.md) · Switch | Sequential switch 4 → 1 and 1 → 4. |
| <img src="img/jx-pb4-front.png" height="90"> | [JX-PB4 / 8 / 16](jx-pb.md) · Patchbay | Front ↔ back connections. |

## Utilities

| | Module | What it is |
|---|---|---|
| <img src="img/jx-att-front.png" height="90"> | [JX-ATT](jx-att.md) · Attenuverter | Gain and offset, manual voltages. |
| <img src="img/jx-macro-front.png" height="90"> | [JX-MACRO](jx-macro.md) · Macro | Eight named knobs, each moves up to four knobs of other modules. |
| <img src="img/jx-lgc-front.png" height="90"> | [JX-LGC](jx-lgc.md) · Logic | AND, OR, XOR, NOT and a comparator. |
| <img src="img/jx-ply-front.png" height="90"> | [JX-PLY](jx-ply.md) · Poly | Split, merge, count voices, mult. |
| <img src="img/jx-scp-front.png" height="90"> | [JX-SCP](jx-scp.md) · Scope | Two-channel oscilloscope. |

## Presets

Ready-made instruments, effects and self-playing patches built from these modules, each with its own page: [all presets](presets/README.md).

| | Preset | What it is |
|---|---|---|
| <img src="presets/img/analog-bass.jpg" width="180"> | [Analog Bass](presets/analog-bass.md) | Classic synth bass with a clean low end. |
| <img src="presets/img/acid-bass.jpg" width="180"> | [Acid Bass](presets/acid-bass.md) | One saw into a squelchy filter, with accents and slides. |
| <img src="presets/img/mono-lead.jpg" width="180"> | [Mono Lead](presets/mono-lead.md) | Singing solo voice with glide, vibrato and echo. |
| <img src="presets/img/e-piano.jpg" width="180"> | [E-Piano](presets/e-piano.md) | FM electric piano, soft to barking. |
| <img src="presets/img/wurli.jpg" width="180"> | [Wurli](presets/wurli.md) | Reed electric piano of the early 1970s, with bark and tremolo. |
| <img src="presets/img/organ.jpg" width="180"> | [Organ](presets/organ.md) | Drawbar organ with percussion and a rotating speaker. |
| <img src="presets/img/glass-bells.jpg" width="180"> | [Glass Bells](presets/glass-bells.md) | Clear bells with a long, pure tail. |
| <img src="presets/img/guitar.jpg" width="180"> | [Guitar](presets/guitar.md) | Plucked guitar without any oscillator. |
| <img src="presets/img/harp.jpg" width="180"> | [Harp](presets/harp.md) | Concert harp that rings on. |
| <img src="presets/img/nylon-guitar.jpg" width="180"> | [Nylon Guitar](presets/nylon-guitar.md) | Soft fingerpicked guitar that rings on. |
| <img src="presets/img/synth-brass.jpg" width="180"> | [Synth Brass](presets/synth-brass.md) | 1980s brass stabs and fanfares. |
| <img src="presets/img/string-machine.jpg" width="180"> | [String Machine](presets/string-machine.md) | The 1970s string keyboard. |
| <img src="presets/img/soft-strings.jpg" width="180"> | [Soft Strings](presets/soft-strings.md) | Slow, dark strings for quiet songs. |
| <img src="presets/img/warm-pad.jpg" width="180"> | [Warm Pad](presets/warm-pad.md) | Soft, slowly breathing chords. |
| <img src="presets/img/voice-pad.jpg" width="180"> | [Voice Pad](presets/voice-pad.md) | Synthetic choir that sings from "ooo" to "aaa". |
| <img src="presets/img/echo-pluck.jpg" width="180"> | [Echo Pluck](presets/echo-pluck.md) | Short plucks with two echoes in time. |
| <img src="presets/img/guitar-fx.jpg" width="180"> | [Guitar Space](presets/guitar-fx.md) | Clean guitar with sustain, shimmer, echoes and a hall. |
| <img src="presets/img/drum-fx.jpg" width="180"> | [Drum Punch](presets/drum-fx.md) | Drums with weight, snap and a small room. |
| <img src="presets/img/master-fx.jpg" width="180"> | [Master Glue](presets/master-fx.md) | The last gentle touch on a whole mix. |
| <img src="presets/img/slow-garden.jpg" width="180"> | [Slow Garden](presets/slow-garden.md) | Soft chords and a harp that never repeat. |
| <img src="presets/img/night-drive.jpg" width="180"> | [Night Drive](presets/night-drive.md) | Drums, bass and arpeggio that find their own chords. |
| <img src="presets/img/falling-rain.jpg" width="180"> | [Falling Rain](presets/falling-rain.md) | Two strings plucked by chance. |
| <img src="presets/img/demo-song.jpg" width="180"> | [Demo Song](presets/demo-song.md) | A three-minute song made of the presets. |
| <img src="presets/img/wurli-jam.jpg" width="180"> | [Wurli Jam](presets/wurli-jam.md) | A soul-jazz song with a Wurli solo that lets go. |
| <img src="presets/img/lullaby.jpg" width="180"> | [Lullaby](presets/lullaby.md) | A slow song to fall asleep to: pad, nylon guitar, kalimba and strings. |

## A first voice

The smallest patch that plays notes from a keyboard or the Editor:

```mermaid
flowchart LR
  HM[Host MIDI] -->|V/OCT, GATE| PB[JX-PB4]
  PB --> OSC[JX-OSC] --> FLT[JX-FLT] --> AMP[JX-AMP] --> CON[JX-CONSOLE]
  PB --> ENV[JX-ENV]
  ENV --> FLT & AMP
  CON -->|MAIN L / R| PB2[JX-PB4] --> HA[Host Audio]
```

The [Cardinal modules](https://github.com/DISTRHO/Cardinal/blob/main/docs/CARDINAL-MODULES.md) page describes Host MIDI, Host Audio and the other basic modules.
