# Retro Verb 480 - Specification v1.0 (Confirmed)

Status: Confirmed by user on 2026-12-03 (user approved the recommended
settings: "build with the recommended settings, details to be
reconsidered after trying it").
Date: 2026-12-03

## 1. Basic Information
- Name: Retro Verb 480
- Series: Retro Verb (224 = RV24 / 480 = RV48 / QR = RVQR / RM = RVRM)
- Type: Clean, full-bandwidth digital reverb (Lexicon 480L type). The
  product name and GUI do not use "Lexicon" or "480L" (trademark);
  the hardware is the sonic model only.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RV48
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
  (macos-15-intel, universal binary)
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later,
  fixed in both CMakeLists.txt (before project()) and the workflow;
  verified with vtool after the build. An empty/unparseable vtool
  result counts as unverified, not passed.
- Bundle ID: com.keiso.retroverb480
- Version display: small version label in the bottom-right corner of
  the GUI, taken from the project version definition (v1.0.0)
- Licence: AGPLv3 (LICENSE file and README licence section, same as
  all other keiso plugins)

## 2. Differentiation from Retro Verb 224 (design axis)
| Item | Retro Verb 224 | Retro Verb 480 (this plugin) |
|---|---|---|
| Bandwidth | ~8-15 kHz, dark | Full bandwidth, no band limit |
| Grit / degradation | early-digital character | None, clean |
| Modulation | Chorus knob (tail undulation) | No knob; internal random micro-modulation (smoothed random walk, not a periodic LFO) |
| Attack shape | none | Shape / Spread build-up shaping (the signature) |
| Decay maximum | 12 s | 20 s |

## 3. DSP
- Signal flow: input -> Pre-Delay -> early reflections + build-up
  shaping (Shape / Spread) -> high-density tank (full bandwidth,
  random micro-modulation) -> Bass Decay / Damping per-band decay
  -> Mix (default 100 %) -> Output.
- Shape / Spread implementation: an onset starts a build-up envelope
  on the tank-input side. The envelope scales the tank feed and the
  wet output while the tank keeps recirculating. Shape sets how much
  the early density is held back (0 % = dense from the start,
  100 % = swells, then becomes dense); Spread sets the build-up
  duration (100 % = ~50 ms, 0 % = ~1.0 s). The DSP test verifies
  that a higher Shape lowers the early energy and raises the
  late/early ratio.
- Random modulation: the modulated allpass read positions follow
  smoothed random targets (new random target every 0.3-0.7 s, glide
  ~2.5 Hz), fixed micro depth (~10 samples at 48 kHz). No Chorus
  parameter exists.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay.
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Programs (v1.0: 4 programs)
Program changes only switch the tank tuning (sizes, diffusion and
modulation scaling, ER/tank balance). Parameters stay as set.
- Hall (default)
- Room
- Plate
- Ambience (short, thin "room air")

## 5. Parameters
| Parameter    | Range              | Default | Notes |
|--------------|--------------------|---------|-------|
| Program      | Hall/Room/Plate/Ambience | Hall | Tank tuning only |
| Decay        | 0.3-20.0 s (log)   | 2.8 s   | Main control |
| Shape        | 0-100 %            | 50 %    | Build-up contour |
| Spread       | 0-100 %            | 50 %    | Build-up speed (100 % = ~50 ms, 0 % = ~1.0 s) |
| Pre-Delay    | 0-250 ms           | 20 ms   | |
| Bass Decay   | 0.25-2.0 x         | 1.0 x   | Low-band decay multiplier |
| Damping      | 1-20 kHz (log)     | 8 kHz   | High-frequency decay |
| Diffusion    | 0-100 %            | 80 %    | Tail density / smoothness |
| Mix          | 0-100 %            | 100 %   | Default 100 %: user uses sends (preference set 2026-12-02) |
| Output       | -24 to +12 dB      | 0 dB    | |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

Not in v1.0 (revisit in v1.1 or later if wanted):
Chorus knob (differentiation from 224), Freeze, Gate, any 224-style
band limiting or degradation, MIDI Learn.

## 6. Presets (all original; applied only on selection, program included)
- Init: Hall, the defaults above
- Vocal Hall: Hall / Decay 3.2 s / Shape 50 %
- Studio Room: Room / Decay 1.2 s
- Bright Plate: Plate / Decay 2.5 s / Damping 16 kHz
- Ambience: Ambience program / Decay 0.6 s

## 7. GUI
- Title: "Retro Verb 480" only (no developer name in the GUI)
- Layout: Program / Preset selectors and ON/OFF on the upper row;
  Decay (large, LED-style seconds display) + Shape / Spread /
  Pre-Delay on row A; Bass Decay / Damping / Diffusion / Mix /
  Output on row B
- Version label: small, bottom-right, from the project version
- Size: 680 x 380 px. Verify before delivery that no knob row or
  label overflows the window (lesson from Simple FM Synth).

## 8. Confirmed decisions (2026-12-03, recommended plan approved)
1. Modulation: no Chorus knob, internal random micro-modulation only.
2. Programs: the 4 listed in section 4.
3. Shape and Spread: both included.
4. Decay maximum: 20 s (224 is 12 s).

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity tests: tail follows Decay, Program differences, Shape
  effect, random modulation present but subtle, Bass Decay / Damping
  direction, bypass dry-only, no NaN / divergence.
- Mac build on GitHub Actions (macos-15-intel).
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user is still required after delivery; do not
  call the plugin finished before that confirmation.
