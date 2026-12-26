# ReviVerb 480 - Specification v1.0 (Confirmed)

Status: Confirmed by user on 2026-12-03 (user approved the recommended
settings: "build with the recommended settings, details to be
reconsidered after trying it").
Date: 2026-12-03

## 1. Basic Information
- Name: ReviVerb 480 (renamed from "Retro Verb 480" on 2026-12-03;
  the whole series was renamed "Retro Verb" -> "ReviVerb" because
  existing products use similar names. Plugin code, manufacturer
  code and bundle ID are unchanged, so DAW recognition is preserved)
- Series: ReviVerb (224 = RV24 / 480 = RV48 / QR = RVQR / RM = RVRM)
- Type: Clean, full-bandwidth digital reverb in the style of a
  classic high-end hardware digital reverb. The product name, GUI
  and public text use neither the original maker's name nor its
  product name; the hardware is the sonic model only.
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
  the GUI, taken from the project version definition (v1.3.0)
- Licence: AGPLv3 (LICENSE file and README licence section, same as
  all other keiso plugins)

## 2. Differentiation from ReviVerb 224 (design axis)
| Item | ReviVerb 224 | ReviVerb 480 (this plugin) |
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

## 6. Presets (applied only on selection, program included)

v1.0 presets (values original):
- Init: Hall, the defaults above
- Vocal Hall: Hall / Decay 3.2 s / Shape 50 %
- Studio Room: Room / Decay 1.2 s
- Bright Plate: Plate / Decay 2.5 s / Damping 16 kHz
- Ambience: Ambience program / Decay 0.6 s

v1.1 additions (10 presets, 15 in total; added 2026-12-03, source
only - build pending user instruction). The names and uses are
inspired by the original hardware's program directory (Halls /
Rooms / Plates / Ambience banks and a rich-plates vocal plate, as
listed in its public owner's manual), but every parameter value below is original,
worked out for this plugin's parameter set - the real units'
per-program parameter values are not published, and none are copied.
Each new preset sets Program / Decay / Shape / Spread / Pre-Delay /
Bass Decay / Damping / Diffusion explicitly; Mix and Output are
never touched by presets.
- Vocal Plate: Plate / Decay 2.4 s / Shape 35 % / Spread 45 % /
  Pre-Delay 30 ms / Bass Decay 0.85 x / Damping 12 kHz / Diffusion 75 %
- Snare Plate: Plate / Decay 1.3 s / Shape 20 % / Spread 30 % /
  Pre-Delay 10 ms / Bass Decay 0.7 x / Damping 16 kHz / Diffusion 70 %
- Fat Plate: Plate / Decay 3.2 s / Shape 45 % / Spread 55 % /
  Pre-Delay 20 ms / Bass Decay 1.35 x / Damping 6.5 kHz / Diffusion 85 %
- Large Church: Hall / Decay 7.0 s / Shape 70 % / Spread 75 % /
  Pre-Delay 40 ms / Bass Decay 1.5 x / Damping 5.5 kHz / Diffusion 90 %
- Jazz Hall: Hall / Decay 3.6 s / Shape 55 % / Spread 55 % /
  Pre-Delay 25 ms / Bass Decay 1.1 x / Damping 6 kHz / Diffusion 85 %
- Music Club: Room / Decay 1.7 s / Shape 30 % / Spread 40 % /
  Pre-Delay 15 ms / Bass Decay 1.0 x / Damping 7 kHz / Diffusion 75 %
- Wood Room: Room / Decay 1.0 s / Shape 25 % / Spread 35 % /
  Pre-Delay 10 ms / Bass Decay 1.15 x / Damping 4.5 kHz / Diffusion 70 %
- Small & Bright: Room / Decay 0.85 s / Shape 20 % / Spread 30 % /
  Pre-Delay 5 ms / Bass Decay 0.75 x / Damping 17 kHz / Diffusion 65 %
- Large Ambience: Ambience / Decay 1.8 s / Shape 40 % / Spread 50 % /
  Pre-Delay 15 ms / Bass Decay 1.0 x / Damping 9 kHz / Diffusion 85 %
- Parking Hall: Hall / Decay 4.8 s / Shape 60 % / Spread 65 % /
  Pre-Delay 20 ms / Bass Decay 1.2 x / Damping 8 kHz / Diffusion 55 %

## 6a. User presets (v1.1, added 2026-12-03, source only)
- The user can save the current settings under a name. A user preset
  captures the plain values of ALL parameters except the preset
  selector itself (bypass, program, decay, shape, spread, preDelay,
  bassDecay, damping, diffusion, mix, output).
- Storage: one JSON file per preset in
  `juce::File::userApplicationDataDirectory / "keiso" /
  "ReviVerb 480" / "User Presets" / <sanitised name>.json`
  (sanitiser strips path separators / control characters).
- The editor's preset menu shows, in order: the 15 factory presets,
  a separator, the user presets labelled "User: <name>", a
  separator, then "Save Current as User Preset..." and
  "Delete User Preset...". Selecting a factory item drives the
  preset parameter exactly as before; selecting a user item applies
  the stored values. Save prompts for a name and confirms overwrite;
  delete offers a list prompt and a confirmation.
- All file IO happens on the message thread; the audio thread is
  untouched by this feature. Logic lives in
  Source/ParameterSnapshot.h (shared with the A/B slots and the
  tests).

## 6b. A/B comparison (v1.1; A-to-B copy added in v1.2)
- The processor holds two snapshots (same shape as a user preset)
  and an active-slot flag. Switching slots first captures the
  current values into the outgoing slot (edits are auto-kept); an
  uninitialised incoming slot is initialised with the pre-switch
  values (B starts as a copy of A), an initialised one is applied.
- The editor shows A / B buttons in the selector row (active slot
  marked with a red LED since v1.3.0), with a small ">" copy
  button (28 px) between them
  (tooltip / accessible name: "Copy A to B"). Clicking it copies
  slot A into slot B and marks B initialised. If A is active, the
  live settings are first captured into A using the same capture
  path as a slot switch; if A has not been initialised yet, it is
  seeded from the live settings first. Copying never switches the
  active slot and never changes the live settings or current sound.
- Selector row arithmetic (v1.3.0, window 720 x 420): Program LCD
  36..300 (264), gap 16, Preset LCD 316..520 (204), gap 12,
  A 44 + 6 + Copy 28 + 6 + B 44 (532..660), ON LED centred x 676.
  Right edge 704 <= 720.
- Both snapshots and the active slot are persisted in
  getStateInformation as an "ABState" child tree of the APVTS state
  (snapshots as JSON strings), so A/B - including a copied B -
  survives DAW save / reopen. State without that child (v1.0.0)
  loads with empty slots.

## 6c. Parameter-change behaviour (v1.1 common reverb fix)
Reported on ReviVerb 224: moving a parameter quickly (esp.
Pre-Delay) produced a brief smeared / pitchy artefact. Fixed here:
1. Pre-Delay: the delay time is never smoothed. When the target
   changes by more than ~1.5 ms, the old tap and the new tap are
   crossfaded over 90 ms, both taps held static (dual-tap crossfade,
   retargetable mid-fade from the effective current position).
2. Other DSP parameters (Decay / Damping / Bass Decay / Diffusion /
   Shape / Spread): smoothing lengthened 50 ms -> 120 ms.
3. Program change: the wet signal dips to zero over 50 ms, the tank
   tuning switches at the bottom, then fades back in over 50 ms.

## 7. GUI
- Title: "REVIVERB 480" only (no developer name in the GUI),
  uppercase and letter-spaced, centred at the top
- Design (v1.3.0, user-approved mockup C 2026-12-26): dark
  charcoal panel with corner screws, green LCD-style displays,
  uppercase letter-spaced labels, red LED indicators - the
  atmosphere of a classic hardware reverb remote, with rotary
  knobs instead of sliders and an original layout. No maker or
  product names of the original hardware appear in the GUI.
- Layout: Program / Preset LCD fields (click to open a menu),
  A / ">" / B buttons and the ON LED on the upper row;
  Decay / Shape / Spread / Pre-Delay (large knobs, LCD value
  boxes) on row A; Bass Decay / Damping / Diffusion / Mix /
  Output (small knobs, green value text) on row B. Knobs: dark
  body, tick marks, green value arc, white pointer line.
- Preset re-selection (v1.3.0): the Program / Preset triggers are
  plain buttons showing the editor's own PopupMenu (never a
  ComboBox - see PluginEditor.h for why), and the processor
  honours requestPresetReapply() in its apply poll, so choosing
  the already-shown factory preset re-applies its values.
  Dismissing a menu changes nothing.
- Version label: small, bottom-right, from the project version
- Size: 720 x 420 px. Verify before delivery that no knob row or
  label overflows the window (lesson from Simple FM Synth), and
  inspect the UI capture (ui-capture.png) at every local check.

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
