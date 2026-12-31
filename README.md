# PatchCore

PatchCore by JXMP Audio is a modular synthesizer that works like a real studio rack. Basic modules patch on
the front, our JXMP modules on the back: press `Tab` to turn the rack around, and a Patchbay links both sides.
It comes as a **standalone app** and as two **VST3 plugins**, **PatchCore** (instrument) and **PatchCore FX**
(effect), for Linux and Windows.

<p>
<img src="docs/screenshots/patchcore-rack.png" alt="PatchCore rack, front" width="32%">
<img src="docs/screenshots/patchcore-back.png" alt="PatchCore rack, back with cables" width="32%">
<img src="docs/screenshots/patchcore-mixer.png" alt="PatchCore Mixer view" width="32%">
</p>

## Features

- A rack with a back side for the cables of the JXMP modules (`Tab`), Patchbay 4 / 8 / 16 between front and back
- 40+ JXMP modules: oscillator, filter, envelopes, LFO, sequencers, quantizer, clock, Euclidean rhythms, drums, a 16-slot sampler,
  scope, delay, chorus, reverb, wavefolder, ring modulator, logic, switch, poly tools and a mixing console with a
  Mixer view (channel names and colours, 3-band EQ with a MID Q, sends, CLIP LEDs per channel and for the master)
- **JX-NEST**: a VST3 / CLAP / LV2 plugin inside the patch, with its own window and the DAW position passed on
- **JX-SMPL**: 16 sample slots with an editor in the display, loops (also ping-pong with SNAP), envelopes, recording
  and a browser for WAV / FLAC / MP3 / OGG
- **Editor** (JX-EDIT, `F4`, standalone): a piano roll for whole songs, eight tracks on MIDI channels, loop,
  metronome, recording from a MIDI keyboard, quantize, a scale guide, page follow, the other tracks' notes shown faint,
  arrows / Alt+drag / Ctrl+D to move and copy notes, `L` loops the selection, MIDI file (.mid) import and export
  (the whole song or one track)
- **Learn**: 34 interactive lessons in six categories, from the basics (the rack, cables and voltages, a first sound,
  playing notes) to synthesis, rhythm, effects, the Editor and advanced topics (polyphony, the sampler, FM, deeper
  modulation, plugins in JX-NEST); every step explains why and what just happened
- Quick search (right-click on the rack or `Enter`): `@jxmp` filters by brand, `#filter` by purpose
- Standalone: a double-click on a `.vcv` file opens it, once the file type is set to open with PatchCore
- Standalone: sound card settings in **Engine → Audio Settings…** (PipeWire/JACK or ALSA on Linux, WASAPI or ASIO
  on Windows), its own transport and a master meter
- VST3: a thin read-only bar with the host's tempo and position; MIDI goes through the Host MIDI modules

## Using it

| Key / mouse | Does |
|---|---|
| `Tab` | turn the rack around (front / back) |
| `F1` | the rack (front) |
| `F2` / `F3` | the back / the Mixer view |
| `F4` | the Editor (piano roll); `Esc` goes back to the rack |
| `F5` | the presets: search, categories, favourites, your own; a click opens one |
| `Enter`, right-click | find and add a module |
| `Space` | play / pause (standalone): a pause freezes everything where it is; Space twice quickly (or ■) stops and goes back to the start |
| double-click POSITION or TIME | back to the start, playing goes on |
| `Ctrl+Z` / `Ctrl+Shift+Z` | undo / redo |
| Shift+click, Shift+drag | add a module to the selection (again: take it out) / move it; Shift+right-click opens its menu |
| Ctrl+drag | select an area |
| mouse wheel | turn knobs: Ctrl+wheel finely (1/10), Ctrl+Shift+wheel very finely, Shift+wheel coarsely; Ctrl+wheel elsewhere zooms the rack |

Without Shift, knobs and jacks always work, even on a selected module.

## JXMP modules

A manual page per module ([docs/manual/](docs/manual/), grouped by category with pictures); in PatchCore right-click a
module and choose **Info › User manual**.

| Panel | Browser name | Manual |
|---|---|---|
| JX-OSC | VCO | [jx-osc](docs/manual/jx-osc.md) |
| JX-FLT | VCF | [jx-flt](docs/manual/jx-flt.md) |
| JX-LFO | LFO | [jx-lfo](docs/manual/jx-lfo.md) |
| JX-NSE | Noise | [jx-nse](docs/manual/jx-nse.md) |
| JX-MIX | Mixer | [jx-mix](docs/manual/jx-mix.md) |
| JX-SEQ | SEQ | [jx-seq](docs/manual/jx-seq.md) |
| JX-DLY | Delay | [jx-dly](docs/manual/jx-dly.md) |
| JX-QNT | Quantizer | [jx-qnt](docs/manual/jx-qnt.md) |
| JX-RND | Random | [jx-rnd](docs/manual/jx-rnd.md) |
| JX-SLW | Slew | [jx-slw](docs/manual/jx-slw.md) |
| JX-ATT | Attenuverter | [jx-att](docs/manual/jx-att.md) |
| JX-AMP | VCA | [jx-amp](docs/manual/jx-amp.md) |
| JX-ENV | ADSR | [jx-env](docs/manual/jx-env.md) |
| JX-CONSOLE | Console 4 / 8 / 16 / 32 | [jx-console](docs/manual/jx-console.md) |
| JX-SCP | Scope | [jx-scp](docs/manual/jx-scp.md) |
| JX-CLK | Clock | [jx-clk](docs/manual/jx-clk.md) |
| JX-EUC | Euclid | [jx-euc](docs/manual/jx-euc.md) |
| JX-ARP | Arpeggiator | [jx-arp](docs/manual/jx-arp.md) |
| JX-CHORD | Chord | [jx-chord](docs/manual/jx-chord.md) |
| JX-MACRO | Macro | [jx-macro](docs/manual/jx-macro.md) |
| JX-SMPL | Sampler | [jx-smpl](docs/manual/jx-smpl.md) |
| JX-NEST | Plugin host (VST3 / CLAP / LV2) | [jx-nest](docs/manual/jx-nest.md) |
| JX-STR | String (plucked, physical model) | [jx-str](docs/manual/jx-str.md) |
| JX-WAVE | Wavetable | [jx-wave](docs/manual/jx-wave.md) |
| JX-BELL | Bell (struck wood, glass, metal) | [jx-bell](docs/manual/jx-bell.md) |
| JX-EDIT | Editor (piano roll, F4) | [jx-edit](docs/manual/jx-edit.md) |
| JX-DRM | Drums | [jx-drm](docs/manual/jx-drm.md) |
| JX-REV | Reverb | [jx-rev](docs/manual/jx-rev.md) |
| JX-CHR | Chorus | [jx-chr](docs/manual/jx-chr.md) |
| JX-FLD | Folder | [jx-fld](docs/manual/jx-fld.md) |
| JX-CMP | Compressor | [jx-cmp](docs/manual/jx-cmp.md) |
| JX-EQ | Equalizer | [jx-eq](docs/manual/jx-eq.md) |
| JX-PHASE | Phaser, flanger | [jx-phase](docs/manual/jx-phase.md) |
| JX-GRN | Grains | [jx-grn](docs/manual/jx-grn.md) |
| JX-VOX | Vocoder | [jx-vox](docs/manual/jx-vox.md) |
| JX-TAPE | Tape | [jx-tape](docs/manual/jx-tape.md) |
| JX-GLITCH | Glitch | [jx-glitch](docs/manual/jx-glitch.md) |
| JX-LOOP | Looper | [jx-loop](docs/manual/jx-loop.md) |
| JX-RNG | Ring | [jx-rng](docs/manual/jx-rng.md) |
| JX-LGC | Logic | [jx-lgc](docs/manual/jx-lgc.md) |
| JX-SW | Switch | [jx-sw](docs/manual/jx-sw.md) |
| JX-PLY | Poly | [jx-ply](docs/manual/jx-ply.md) |
| JX-PB4 / PB8 / PB16 | Patchbay 4 / 8 / 16 | [jx-pb](docs/manual/jx-pb.md) |

## Presets

Sixteen instruments (basses, lead, two electric pianos, organ, bells, two guitars, harp, brass, two kinds of strings, pads, pluck), three effects
(guitar, drums, master), three patches that play by themselves and three three-minute demo songs, all
built from the JXMP modules: press `F5`. The main knobs of each are named on a JX-MACRO. Each has a manual page:
[docs/manual/presets/](docs/manual/presets/README.md).

## Building

Linux (in an environment with the usual audio/GL development packages):

```sh
git submodule update --init --recursive
make -j$(nproc) jack     # the standalone: bin/Cardinal
make -j$(nproc) vst3     # bin/CardinalSynth.vst3 (PatchCore), bin/CardinalFX.vst3 (PatchCore FX)
```

Windows builds are cross-compiled by the GitHub Actions workflow `patchcore` (Linux and Windows, started by hand).

## Licence and credits

PatchCore is free software under the GNU GPL version 3 or later ([LICENSE](LICENSE)). It is built on
[DISTRHO Cardinal](https://github.com/DISTRHO/Cardinal) (VCV Rack as a self-contained plugin) and
[DPF](https://github.com/DISTRHO/DPF), and includes the open-source modules that come with Cardinal, each under
its own licence. ASIO support uses Steinberg's ASIO SDK under its GPLv3 option. "VST" and "ASIO" are trademarks
of Steinberg Media Technologies GmbH.
