# Rexz

![Rexz](docs/screenshots/rexz.png)

A **polyrhythmic modulator** for Akai MPC standalones, by GreasyCratez. Four modulation sections run on one tempo,
each with its own note division and LFO shape, so they lock into cross-rhythms: a phaser on the whole note, a tremolo
on the quarter, an auto-pan on the dotted quarter and a filter on the eighth triplet, all landing together on the bar.

Modelled on a polyrhythmic modulator pedal (its owner's manual was the reference; nothing of its
code, art or name is used). Our own DSP, MIT licence.

## What it does

Signal path (as on the pedal): **FILTER -> MOD -> TREM -> PAN**.

| Section | What | Controls |
|---|---|---|
| MOD | Vibrato, Flanger, Chorus or Phaser | Division, Type, Shape, Depth, Feedback (flanger / phaser), R Inv |
| TREM | tremolo, down to silence at full depth | Division, Shape, Depth |
| PAN | auto-pan, up to hard left / hard right | Division, Shape, Depth |
| FILTER | swept low-pass, high-pass or band-pass | Division, Mode, Shape, Depth (top of the sweep), Resonance, R Inv |

- **Divisions**: Off, 1/1, 1/2, 1/4 dotted, 1/4, 1/4 triplet, 1/8 dotted, 1/8, 1/8 triplet, 1/16 (the pedal's 0-9).
  Off switches a section out.
- **Shapes**: rising saw (a side-chain pump on the trem), triangle, falling saw, square.
- **Clock**: MPC (the song tempo; while the MPC plays, every section is locked to the bar grid, so bar 1 beat 1 starts
  every cycle) or Internal (TEMPO 10-500 BPM and TAP, quarter notes; a tap shifts the LFOs to the nearest quarter
  instead of restarting them, like the pedal). **SYNC** restarts all four (the pedal's TAP held for a second).
- **R Inv**: the right channel's LFO upside down on MOD and FILTER, for stereo vibrato, flange, phase and filter.
- **Exp**: the pedal's expression input as a knob. Speed Up: heel = the tempo, toe = 4x. Slow Down: toe = the tempo,
  heel = a quarter. Away from its rest position it unhooks the LFOs from the song grid.

### Ours (not on the pedal)

- **Offset** per section: where in its cycle each LFO starts (a trem on the off-beat, a filter half a bar late).
- **Output Mono**: the pedal's mono output, where PAN becomes a second tremolo on the upside-down shape.
- **Input Mono** (L + R summed), **Mix** (dry / wet), **Smooth** (0.5-20 ms on square edges and saw resets: from
  choppy to soft, never a click), **Low** (the filter sweep's low point, 40 Hz - 2 kHz; the pedal's is fixed).
- **Level**: Volume 50 % is unity. Half the level a deep tremolo takes away comes back as make-up, and a wet-level
  governor keeps the effect from ever sitting louder than what comes in (the house level-match rule).

### BENT page (GC-90)

The DSP board after a circuit bender got to it: **Clock Pot** (sample rate drops), **Bits** (codec bits lifted),
**Jitter** (every LFO wanders off the grid), **Cross** (the sections' LFOs leak into each other's rates: polyrhythm
into chaos), **Ring** (an LFO-swept ring buzz), **Skip** (slices repeat), **Core** Stock / Overclk (every LFO x2) /
Brownout (random LFO restarts), **Bend** (off = the stock plugin, bit for bit).

## Pages and Q-Links

Q-Links in vertical columns of four.

- **REX**: the pedal + deck. DIVISION (Mod, Trem, Pan, Filter) / DEPTH (Mod, Trem, Pan, Filter) / SHAPE (Mod, Trem,
  Pan, Filter) / MASTER (Volume, Tempo, Feedback, Resonance). The display shows the four divisions as digits, like the
  pedal; TYPE, MODE, R INV, TAP and BYPASS are touch buttons on the pedal.
- **MORE**: CLOCK (Clock, Tempo, Exp, Exp Mode) / OFFSET (four sections) / I-O (Input, Output, Mix, Smooth) / TONE
  (Low, Mod Type, Filter Mode, Volume).
- **BENT**: two columns, Bend last.

**MPC Sample (Knob FX)**: Mod / Feedbk / Trem, SHIFT: Pan / Filter / Volume. Program 0 "Rex Init" has all four
sections running.

## Programs

31: Rex Init, the pedal's 20 factory presets (their numbers from the owner's manual, our names; Pump Phase and
Banquet get a higher volume to pass the level match), 6 of ours (Off-Beat Pump, Triplet Swirl, Helicopter, Wide Phase
Halo, Mono Twin Trem, Half Wet Shimmer) and 4 Bent programs.

## Not modelled

100 preset slots and LOCK (the MPC's own programs and project tempo do that job), Rate Knob Mode (a knob feel, not a
sound), the CLK/FC jack, MIDI CC (the MPC maps its own controls). The pedal's filter low point and the vibrato's
largest pitch swing are not published: ours are our readings (see `docs/DESIGN.md`).

## Install

Copy the folder `GreasyCratez - VST - Rexz` into a `VST2 Plugins` folder on a drive of the MPC. Needs **MPC OS
3.10.1 or later** with **Preferences -> Enhancements (Beta) -> Enable Enhancements and External Plugin Support** on.
It is an effect, so it also runs on the **MPC Sample** as Knob FX (firmware 1.4.0 or later; MIDI Config -> Dev
Enhancements (Beta) -> Custom Plug-In Support), installed through the microSD card in SD Card Access mode.

## Status

0.1.1 is the first public release. It is tested on the MPC Key 61 (MPC OS 3.11.0.12, see `tested.json`), and built and tested on a computer
(DSP tests, stress test, host sim, level and wet checks: 0 FAIL; 4 WARN are momentary peaks of slow phaser / trem
sweeps, long-term at or under the input). Expect a few percent of an MPC core (about 1 % of one PC core with all four
sections running). If you try it, please tell us how it goes (see Contact).

Build: `python tools/build_all.py`. Tests: `python tools/run_tests.py`.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence

MIT, see [LICENSE](LICENSE). All DSP is original. The skin uses Barlow Semi Condensed, Montserrat and Sedgwick Ave
(SIL Open Font License, [tools/fonts/](tools/fonts/)). Engineering notes: [docs/DESIGN.md](docs/DESIGN.md).

## Changes

* **0.1.2** (2027-01-01): Skin only: the pedal and its control deck now lie on a butcher-block desk.
* **0.1.1** (2026-12-18): First release: four tempo-locked modulation sections (MOD, TREM, PAN, FILTER) with their own
  divisions and shapes, tap tempo, expression warp, 30 programs, BENT page, 3D pedal face with the Greasy.wtf logo.
