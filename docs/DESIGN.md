# Rexz: design

Modelled on a polyrhythmic modulator pedal (four tempo-locked modulation sections, a 4-digit division display). Our own
code and art; the reference photos live outside the plugin and are never shipped. Name **Rexz**, uid `Rexz`, effect,
BENT **GC-90**. See `briefs/Rexz-brief.md` in the SDK checkout for the parameter list and the DSP.

## Face: real vs ours (3D route: tools/face_geom.py, face_paint.py, render_pedal.py, make_skin.py)

| Part | Real pedal | Rexz |
|---|---|---|
| Enclosure | cream die-cast box, 5.75 x 4.75 in, deep navy printed panel inside a thin gold rule | the same proportions and colours, modelled in Blender, cream enamel under a clear coat, navy print with gold rules round every section |
| VOL, TEMPO | big cream domed knobs, black line | the same, real geometry; the black line is a live film strip (127 frames) in the plate's perspective |
| DIVISION knobs (x4) | big black knob with a white round cap | big black glossy knob; the white dot (drop shadow, lit top) is a live film strip |
| DEPTH / FEEDBACK / RES (x6) | small black knurled knobs, white line | fluted (22 flutes) black knobs, white line as a live strip |
| PRESET SELECT/STORE | black knob, white dot cap | black knob with a white dot, decorative (no parameter) |
| Display | 4-digit green 7-segment in a black window | four film strips (10 frames each, lit over dim segments) warped onto the glass window from the anchors, bound to the four Division params, MOD TREM PAN FILTER left to right, like the real pedal |
| Note strip | cream strip of ten cells, OFF 0 and notes 1-9 | the same, drawn from code (whole, half, dotted quarter, quarter, triplet, dotted eighth, ...) |
| Mode lamps | PRESET / TEMPO / DIVISIONS plates with LEDs | the same plates; DIVISIONS is lit (the display shows divisions) |
| Shape bank | SELECT button, 4 yellow LEDs with saw / triangle / saw / square | the same; the LEDs follow MOD Shape, the SELECT button picks it as a Q-Link (double tap = list). Extra (ours): a small lit shape picture in every section's header window |
| Type / mode lamps | VIB FLN CHR PHS (green, yellow, red, white), LPF HPF BPF | the same colours; a tap on a lamp picks that value (touch radio), TYPE / MODE buttons pick the Q-Link |
| Buttons | small round TYPE, MODE, R INV, SHAPE, LOCK | rendered round buttons; R INV toggles (warm ring when on), LOCK is the Sync key, SHAPE / TYPE / MODE select the Q-Link and open the list on a double tap |
| Footswitches | two chrome switches, blue LED beside each | chrome switches (TAP = key, BYPASS = Engage), blue lamps: TAP blinks with the beat, BYPASS lit when engaged |
| Lettering | white sans caps, orange-gold section titles | the same (Barlow Semi Condensed, Archivo Black), 12-13 px labels |
| Artwork | ornate gold acanthus scrolls round an engraved cream wordmark, two logo badges, a script logo | **spin, the crown**: our own acanthus drawn from code (veined leaves on a curling stem, embossed gold), an engraved cream and gold serif REXZ, the Greasy.wtf mark (tools/gc_mark.py, flat gold, 68 units wide) above, "polyrhythmic modulator" below, a 45 record on one side and a crown on the other (0.1.1; 0.1.0 had a script text logo, user corrected 2026-12-18) |
| Jacks | on both side walls | three on the right wall |

Extras on the face that the real pedal lacks: four small amber LFO pulse lamps (bit mask of the section LFOs, left of each
section title) and the shape pictures in the section headers.

## Pages and Q-Links (vertical columns of four, read top to bottom)

- **REX**: the pedal (left), the deck (right): DIVISION (Mod, Trem, Pan, Filter) / DEPTH / SHAPE / MASTER (Volume, Tempo,
  Feedback, Resonance).
- **MORE** (ours): CLOCK (Clock, Tempo, Exp, Exp Mode) / OFFSET (four sections) / I-O (Input, Output, Mix, Smooth) / TONE
  (Low, Mod Type, Filter Mode, Volume), plus big TAP and SYNC keys. The page says which controls are not on the pedal.
- **BENT** (GC-90): the DSP board after a bender, royal-purple mask, a crown over a 45 in the copper. Two columns of
  four: Clock Pot, Bits, Jitter, Cross / Ring, Skip, Core, Bend.

## What still differs

- The TYPE and MODE buttons do not cycle on a tap (the MPC's Button widget sets one fixed step): tap a lamp to pick a
  value, or double tap the button for the list.
- SHAPE buttons and SELECT select the Q-Link; they do not step the shape (the list does).
- Label text is baked at 11.5-13 px (the pedal is dense: 4 sections on a 5.75 in face); titles are 16 px. Anything
  played live (knobs, footswitches) has 48+ px touch cells.
- The PRESET knob is decorative (the MPC's programs replace the 100 presets); LOCK is the Sync key.
- Radio zones on the lamp rows overlap the button row below them by a little; the buttons win the overlap.
- Not yet seen on an MPC screen.

## Sources (2026-12-18)

- Electro-Harmonix Mod Rex owner's manual (ehx.com, PDF; text in `briefs/ModRex-ref/manual.txt`): every control,
  the division table 0-9, the four shapes, signal path FILTER -> MOD -> TREM -> PAN, 10-500 BPM, tap behaviour (shift
  to the nearest quarter, hold = hard reset), EXP modes 1 / 2, blank-preset state, the CC chart and the 20 factory
  presets (pages 17-18, used as programs 1-20 with our names). Product photos from ehx.com in `briefs/ModRex-ref/`
  (reference only). Reviews: MusicRadar (2018): vibrato "reaches into pitch-shifting wobble", filter resonance stops
  short of self-oscillation. User's video: https://www.youtube.com/watch?v=hq0G2gNB8zc
- Tone3000: not searched (a time-varying modulator cannot be captured; see design-recipes.md).
- CC chart (manual p.16) is misaligned in the PDF text; our reading: 4 Exp, 7 Vol, 18 Mod Type, 19 Filter Type,
  20-23 Mod/Trem/Pan/Filter Shape, 24 Mod R-Inv, 25 Filter R-Inv, 26-29 the four Divisions, 30 Mod Feedback,
  31 Filter Res, 92-95 Trem/Mod/Pan/Filter Depth. Not implemented (the MPC maps its own controls).

## DSP: our readings where the manual gives no number

| Thing | Ours |
|---|---|
| LFO phase | read from the beat position every 16 samples (float increments between), so the four never drift apart; MPC playing = song position, bar 1 beat 1 = phase 0 for all |
| Shapes | 0..1; triangle starts at its low point, square starts high; Smooth one-pole 0.5-20 ms (default 1.8 ms) |
| Vibrato | DEPTH = a pitch amount: peak deviation 10 % x depth^1.6 (about +-1.7 semitones at full), sweep width worked out from the LFO frequency, capped at 55 ms; 4-point Hermite reads |
| Chorus | two voices (9 ms and 15 ms, right side 10.5 ms), second on the upside-down LFO, about 1.2 % detune at full, 50 / 50 with dry |
| Flanger | 0.25 ms x 2^(5.3 x depth x lfo), feedback 0.9 x knob through a rational tanh, 50 / 50 |
| Phaser | six first-order all-passes, 150 Hz x 2^((0.8 + 5.2 depth) x lfo), feedback 0.8 x knob, 50 / 50 |
| Filter | TPT state-variable; low point LOW (ours, default 283 Hz), top = LOW x (16 kHz / LOW)^depth; Q 0.67-8.3; LP/HP gain trimmed as Q rises, BP x 1.7 |
| Trem | gain 1 - d(1 - lfo); make-up = (mean square of the gain law)^-1/4 (half the dB back) |
| Pan | each input channel's position moves with the LFO, equal power, unity at the centre; mono out = trem on 1 - lfo |
| Exp | Speed Up x 2^(2e), Slow Down x 2^(-2(1-e)); not at rest = off the song grid |
| Level | VOL 50 % unity, +12 dB at full; wet-level governor (400 ms power, input held over 4 s, +0.5 dB ceiling, 60 ms down / 0.8 s up); knee transparent to 0.8, never past 0.95; NaN / inf input replaced by 0 |

Verified 2026-12-18 on the PC: `tools/run_tests.py` (bypass bit-exact, Bend Off bit-identical on all MOD types, every
division's period within 0.3 %, beat-grid lock and offsets, pan / mono out, filter R INV and modes, every MOD type
moves, tap tempo, all programs finite), stress test 0 / 0 (NaN recovery included), host_sim 19 / 0 / 0,
preset_report_check PASS, level_check (defaults -0.5 / -1.6 dB; programs' means within -5 .. +4, the rising-saw
"pump" programs lowest at about -4.3), wet_check 0 FAIL / 4 WARN (Royal Phase Chop, Polyglot, Triplet Swirl, Wide
Phase Halo: loudest-400 ms peaks of slow sweeps; long-term at or below the input), knobfx_check 0 errors. 32 demo
renders of a plucked riff in `build/demos/` (tests/render_demos.cpp). Not heard on an MPC.
