# Retro Verb 480 - progress notes

- 2026-12-03: v1.0.0 project created at ~/workspace/vst-retro-verb-480/
  - Vendor keiso, manufacturer Keis, plugin code RV48, bundle ID
    com.keiso.retroverb480, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb 480" only - no "Lexicon", no "480L", no vendor name
    in the GUI.
  - Spec confirmed by user on 2026-12-03 (recommended plan; SPEC.md).
    Series: Retro Verb (224 = RV24 / QR = RVQR / RM = RVRM).
  - DSP (Source/Verb480Reverb.h, original implementation):
    full-bandwidth high-density tank (NO input band limit, no grit),
    tapped early reflections, 4 diffusion allpasses, cross-coupled
    feedback tank. Modulation is internal only: the first allpass
    per branch follows a smoothed random walk (random targets every
    0.3-0.7 s, ~2.5 Hz glide) at a fixed micro depth (~10 samples
    at 48 kHz); there is NO Chorus parameter. Shape / Spread shape
    the build-up: an onset-triggered envelope scales the tank feed
    and the wet output (Shape = how much early density is held back,
    Spread = build-up duration ~50 ms..1.0 s). Programs (Hall /
    Room / Plate / Ambience) switch tank tuning only. Damping =
    feedback lowpass, Bass Decay = low-band decay multiplier.
    Mix default 100 % (user uses sends). ON/OFF ~40 ms crossfade,
    DSP runs while bypassed.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before
    project()) and in the workflow configure step; runner
    macos-15-intel; workflow .github/workflows/build-mac.yml with
    the strict vtool minos check (FAILS if a value is
    empty/unparseable; limits Intel 10.13 / arm64 11.0), artifact
    name RetroVerb480-macOS. Workflow YAML parses (verified with
    PyYAML).
  - LICENSE: AGPL-3.0 full text, copied from vst-retro-verb-224 and
    verified identical (md5 eb1e647870add0502f8f010b19de32af for
    both). README licence section states Copyright (C) 2026 keiso
    and JUCE 8 used under AGPLv3.
- 2026-12-03: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's
    _deps/juce-src, JUCE 8.0.10) and the local X11 headers in
    ~/workspace/x11-headers (CPLUS_INCLUDE_PATH / C_INCLUDE_PATH),
    same as the siblings; the shipped CMakeLists still fetches
    JUCE 8.0.10 itself on GitHub Actions.
  - `cmake --build build` (Release, tests ON) succeeded with no
    errors: VST3 ("Retro Verb 480.vst3", .so 4.9 MB), Standalone
    ("Retro Verb 480", 5.6 MB) and the RetroVerb480Test harness
    all built. Code check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0,
    Shape 0 unless noted): ALL 25 checks PASSED (final run;
    measured values below).
    - Hall: Decay 0.5 s -> -60 dB tail 1.30 s; Decay 3.0 s ->
      2.85 s (monotonic; the 0.5 s value measures long because
      the window-RMS method counts the density build-up - sanity
      range, same behaviour as the siblings). Peaks 0.105,
      finite. Stereo diff/out RMS = 1.41 (uncorrelated).
    - Programs at Decay 2.8 s: render diff vs Hall Room 0.00105 /
      Plate 0.00111 / Ambience 0.00097 against base out RMS
      0.00085 (all > 0.3 x) - tank tuning audibly switches.
    - Shape (Spread 20): early RMS (0-0.15 s) Shape 0 = 0.00281
      vs Shape 90 = 0.00020 (held back to ~1/14); late/early
      ratio 0.043 -> 0.195 (x4.5) - high Shape genuinely swells.
    - Random modulation (direct DSP): live vs static (same depth,
      walk frozen) diff ratio = 0.627 - present, and below the
      224 full-Chorus level (0.89). See the measurement note
      below. Peaks finite.
    - Bass Decay: low-band (250 Hz LP) late RMS (2.5-4.0 s)
      x0.5 < 0.000001 vs x2.0 = 0.000006 - direction correct.
    - Damping: tail HF ratio (0.8-2.0 s) 2 kHz = 0.49 vs
      16 kHz = 0.98 - direction correct.
    - Bypass: peak 1.000, -60 dB tail 0.03 s (dry impulse at
      unity, no reverb tail). All renders finite (no NaN/inf).
  - Two findings during testing (thresholds were NOT loosened):
    (1) The first modulation run read diff ratio 0.833 against a
    "subtle" limit of 0.8. Halving the DSP depth (12 -> 6 base
    samples, ~10 at 48 kHz) did not change it (0.837), which
    exposed a MEASUREMENT flaw, not a DSP flaw: on/off diffing
    also measures the static read-centre shift (centre =
    length-1-depth), which decorrelates the tail at any depth.
    Fix on the measurement side: a setModulationStatic test hook
    keeps the same depth/centre with the walk frozen, and the
    test now diffs live vs static (time-varying part only):
    ratio 0.627, PASS. The halved depth was kept (genuinely
    subtler pitch wobble).
    (2) No other DSP flaws found.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 680x380, padding 16 -> content 648x348, y 16..344):
    title 30 + gap 6 + selector row 28 + gap 10 + row A 150 +
    gap 6 + row B 98 = 328, y 16..344. Selector row: 64+6+170+12
    +56+6+190 +76 (toggle) = 580 <= 648. Row A: Decay 200 + gap
    12 + 3 x 145 = 647 <= 648. Row B: 5 x 129 = 645 <= 648;
    row B text boxes are 84 wide, inside the 129-wide columns.
    Version label sits at y 364..378, below the content area
    (ends 344). No overflow.
- GitHub upload set for the new repo keiso2026/retro-verb-480-plugin
  (repo path = local path below; build/ and logs are excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/Verb480Reverb.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: PENDING - parent agent will do it via
  the signed-in browser route (same as Retro Verb 224 / RM / QR).
  Create keiso2026/retro-verb-480-plugin (Public), upload the 13
  files above, verify all present, then confirm Actions Run #1:
  success on macos-15-intel, artifact RetroVerb480-macOS containing
  VST3 + AU, and the vtool minos values actually printed in the log
  (VST3 / AU / Standalone, Intel 10.13 / arm64 11.0 expected). The
  workflow is already pinned to macos-15-intel.
- DAW check by user: not yet.

- 2026-12-03: PENDING common reverb fix (reported on Retro Verb 224,
  user decision: no rebuild for this alone; apply at the next build).
  Moving a parameter quickly (esp. Pre-Delay) produces a brief
  smeared / pitchy artefact. At the next build: (1) Pre-Delay uses a
  dual-tap crossfade (80-100 ms, taps static, fade starts when the
  change exceeds ~1-2 ms) instead of smoothing the delay time;
  (2) other parameters' smoothing lengthened to 100-150 ms;
  (3) Program change gets a short wet fade (50-100 ms).
  Full details in ~/workspace/vst-retro-verb-224/PROGRESS.md.
