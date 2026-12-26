# ReviVerb 480 - progress notes

- 2026-12-03: v1.0.0 project created at ~/workspace/vst-retro-verb-480/
  - Vendor keiso, manufacturer Keis, plugin code RV48, bundle ID
    com.keiso.retroverb480, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb 480" only - no original maker / product names and
    no vendor name in the GUI.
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
  (repo path = local path below; build/ and logs are excluded;
  14 files since v1.1 added Source/ParameterSnapshot.h):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/Verb480Reverb.h
  - Source/ParameterSnapshot.h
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
- 2026-12-03: v1.1.0 - 10 presets added (SOURCE ONLY, user
  instruction: build later, on their say-so).
  - New presets (indices 5-14, 15 presets in total): Vocal Plate,
    Snare Plate, Fat Plate, Large Church, Jazz Hall, Music Club,
    Wood Room, Small & Bright, Large Ambience, Parking Hall.
    Names/uses inspired by the original hardware's program
    directory (public owner's manual); all values original for
    this parameter set.
    Each sets Program / Decay / Shape / Spread / Pre-Delay /
    Bass Decay / Damping / Diffusion explicitly; Mix / Output
    untouched. Full values in SPEC.md section 6.
  - Changed: Source/PluginProcessor.cpp (choice list +
    applyPresetIfChanged cases 5-14), Source/PluginProcessor.h
    (preset comment), Source/PluginEditor.cpp (presetBox items
    6-15), CMakeLists.txt (version 1.0.0 -> 1.1.0 in project
    VERSION, test app VERSION and JucePlugin_VersionString, so
    the GUI version label follows), SPEC.md, README.md.
  - Existing presets 0-4 unchanged. Local Linux compile check:
    configure + build succeeded (exit 0; plugin, VST3, Standalone
    and RetroVerb480Test targets all built; only warning is the
    pre-existing unused 'interval' parameter in makeLogRange).
    DSP test harness run: ALL TESTS PASSED. Code check only;
    it does not prove the macOS build.
  - GitHub upload / Mac build: PENDING user instruction. NOT
    pushed, NOT built. When that build does happen, the pending
    common reverb fix recorded below (Pre-Delay dual-tap
    crossfade etc.) is to be included in the same build.

- 2026-12-03: PENDING common reverb fix (reported on Retro Verb 224,
  user decision: no rebuild for this alone; apply at the next build).
  Moving a parameter quickly (esp. Pre-Delay) produces a brief
  smeared / pitchy artefact. At the next build: (1) Pre-Delay uses a
  dual-tap crossfade (80-100 ms, taps static, fade starts when the
  change exceeds ~1-2 ms) instead of smoothing the delay time;
  (2) other parameters' smoothing lengthened to 100-150 ms;
  (3) Program change gets a short wet fade (50-100 ms).
  Full details in ~/workspace/vst-retro-verb-224/PROGRESS.md.
  -> IMPLEMENTED in the v1.1 source pass below (same day).

- 2026-12-03: v1.1.0 - user presets + A/B comparison + the pending
  common reverb fix implemented (SOURCE ONLY; user instruction:
  build later, on their say-so; NOT pushed to GitHub, no Mac build).
  - User presets: named snapshots of all parameters except the
    preset selector, one JSON file per preset under
    userApplicationDataDirectory/keiso/Retro Verb 480/User Presets/.
    Editor preset menu is now managed manually (the ComboBox
    attachment was removed): factory 15, separator, "User: <name>"
    items, separator, "Save Current as User Preset..." (name prompt,
    overwrite confirmation) and "Delete User Preset..." (list prompt
    + confirmation). Factory selection still drives the preset
    parameter / applyPresetIfChanged exactly as before. All file IO
    on the message thread.
  - A/B comparison: processor-held slots A/B with auto-keep on
    switch (uninitialised incoming slot starts as a copy), A/B
    buttons in the selector row (active slot lit), both slots + the
    active flag persisted as an "ABState" child of the APVTS state
    (v1.0.0 state without the child loads with empty slots).
  - Common reverb fix: Pre-Delay dual-tap crossfade (90 ms, taps
    static, starts when the target moves > ~1.5 ms, retargetable
    mid-fade; delay-time smoothing removed), DSP parameter smoothing
    50 ms -> 120 ms, Program change wet fade (50 ms out, switch at
    the bottom, 50 ms in).
  - New file Source/ParameterSnapshot.h (snapshot struct, JSON
    serialisation, user preset file helpers) shared by the
    processor, the editor and the tests; CMakeLists lists it in both
    target_sources. GitHub upload set is now 14 files.
  - GUI layout re-verified arithmetically (680x380, content 648):
    selector row = Program 64+6+170, gap 12, Preset 56+6+168,
    gap 8, A 26 + 4 + B 26, gap 8, ON 76 = 630 <= 648 (slack 18).
    Preset combo narrowed 190 -> 168 to make room; rows A/B and the
    version strip are unchanged. No overflow.
  - Verification: local Linux compile SUCCEEDED (plugin, VST3,
    Standalone and RetroVerb480Test targets; exit 0). DSP test
    harness: ALL 41 CHECKS PASSED (25 existing DSP checks with
    thresholds unchanged + 16 new: snapshot JSON round-trip, user
    preset file round-trip (self-cleaning test preset, deleted
    afterwards), A/B capture/apply on a processor instance, A/B
    state persistence, v1.0.0-style state compatibility). Existing
    measurements are essentially unchanged (Hall tail 0.5 s ->
    1.33 s / 3.0 s -> 2.85 s, Shape early-RMS ratio and modulation
    ratio 0.627 identical); the only visible shift is the Decay
    0.5 s render peak 0.105 -> 0.085, because the test sets the
    Program after prepareToPlay, so the new program wet fade
    (50 ms out + 50 ms in) runs over the silent blocks just before
    the impulse at ~106 ms. No threshold was loosened.
  - GitHub upload / Mac build: PENDING user instruction.
- 2026-12-03: Product renamed "Retro Verb 480" -> "ReviVerb 480"
  (SOURCE ONLY - GitHub upload / Mac build NOT done; GitHub still
  carries the v1.1.0 build under the old name "Retro Verb 480").
  The user renamed the whole series from "Retro Verb" to
  "ReviVerb" (existing third-party products use similar names).
  Version stays 1.1.0.
  Same approach as the ReviVerb RM rename.
  - Changed: CMakeLists PRODUCT_NAME and the test target's
    JucePlugin_Name -> "ReviVerb 480" (plus the test-harness option
    description); GUI title label in PluginEditor.cpp -> "ReviVerb
    480"; user preset folder userApplicationDataDirectory / keiso /
    "ReviVerb 480" / "User Presets" (ParameterSnapshot.h
    getUserPresetDirectory; no migration - the user confirmed they
    have never saved a user preset); SPEC.md and README.md now use
    the new name for all current descriptions (README history
    section records the rename); source comments in
    PluginProcessor.h, ParameterSnapshot.h and TestMain.cpp updated.
  - Deliberately UNCHANGED: plugin code RV48, manufacturer code
    Keis, bundle ID com.keiso.retroverb480 (DAW recognition
    preserved), parameter IDs, state format (the "ABState" state
    child and v1.0.0 / v1.1.0 states still load), DSP behaviour,
    CMake project/target names (RetroVerb480 / RetroVerb480Test -
    internal identifiers only), C++ class names
    (RetroVerb480AudioProcessor etc.), the user-preset file format
    string "RetroVerb480UserPreset" (never shown to the user;
    loadUserPreset does not check it, so preset files stay
    interchangeable), the GitHub workflow artifact name
    RetroVerb480-macOS, and the GitHub repository name
    retro-verb-480-plugin.
  - Historical entries above keep the old name as the record of
    v1.0.0 / v1.1.0 at the time (including the v1.1 user-preset
    entry's old folder path); this entry is the rename record.
    The only other old-name mentions left in the docs are the
    rename notes themselves (SPEC.md section 1, README.md intro
    and history section).
  - Verification: local Linux build succeeded (exit 0; VST3
    "ReviVerb 480.vst3", Standalone "ReviVerb 480" and
    RetroVerb480Test all built; generated JuceHeader.h
    ProjectInfo::projectName is "ReviVerb 480", versionString
    still "1.1.0"). DSP test harness: ALL TESTS PASSED, output
    identical to the pre-rename run (thresholds unchanged; the
    rename does not touch DSP; the fresh test binary contains
    "ReviVerb 480" and no "Retro Verb 480"). Grep of the tree
    (excluding build/ and logs): no current/user-visible "Retro
    Verb 480" remains - the only hits are the historical entries
    above and the rename records in SPEC.md / README.md / this
    entry.

- 2026-12-03 (pending, for the next build): rename the GitHub
  repository retro-verb-480-plugin -> reviverb-480-plugin at the
  next build, per the user's instruction relayed from the ReviVerb
  RM chat (the series rename now also covers repo names; RM was
  renamed the same day). Not to be done separately in advance.
  GitHub redirects the old URL automatically. Note: this supersedes
  the "repository name unchanged" point in the rename entry above -
  that applied to the source-only rename step; the repo rename is
  scheduled together with the next build.

- 2026-12-03: v1.2.0 - A-to-B copy button added (SOURCE ONLY;
  GitHub upload / Mac build NOT done, per instruction; GitHub still
  carries the v1.1.0 ReviVerb 480 build).
  - Editor: a small right-arrow button ("→", tooltip and accessible
    title "Copy A to B") now sits between the A and B buttons in the
    selector row. It calls the new processor method
    copyABSlotAToB().
  - Behaviour: B := A, with B marked initialised. If A is the active
    slot, the live settings are first captured into A through the
    same captureParameterSnapshot() path used by setActiveABSlot();
    if A is still uninitialised (neither slot has been used), A is
    seeded from the live settings first, then copied. Copying never
    switches the active slot, never applies a snapshot, and never
    changes the live parameters / current sound. Because the copy
    goes through the existing abSlotB field, it persists through the
    existing "ABState" state save/load unchanged.
  - Layout re-verified arithmetically (window stays 680x380,
    content width 648): Program 64+6+170, gap 12, Preset 56+6+144,
    gap 8, A 26 + 4 + Copy 22 + 4 + B 26, gap 8, ON 76 = 632 <= 648
    (slack 16). The Preset combo was narrowed 168 -> 144 to fit the
    new button; rows A/B and the version strip are unchanged. No
    overflow.
  - Version bumped 1.1.0 -> 1.2.0 in CMakeLists (project VERSION,
    test app VERSION and JucePlugin_VersionString). The editor
    version label reads ProjectInfo::versionString and follows
    automatically - verified in the generated JuceHeader.h
    (versionString = "1.2.0").
  - Verification: local Linux build SUCCEEDED (exit 0; plugin, VST3,
    Standalone and RetroVerb480Test targets all built; only the
    pre-existing warnings). DSP test harness: ALL 49 CHECKS PASSED
    (41 existing checks with thresholds unchanged + 8 new A->B copy
    checks: uninitialised-A seeding, active-A live capture, stored B
    untouched by later edits, switching to B applies the copied
    values, copy while B is active leaves the active slot and live
    settings unchanged, and the copied B survives state save/load).
    Existing measurements unchanged (Hall tails 1.33 s / 2.85 s,
    modulation ratio 0.627).
  - Changed files: CMakeLists.txt, Source/PluginProcessor.h,
    Source/PluginProcessor.cpp, Source/PluginEditor.h,
    Source/PluginEditor.cpp, Test/TestMain.cpp, SPEC.md (section 1
    version + section 6b), README.md (A/B section + v1.2.0 changelog
    entry), PROGRESS.md (this entry).

- 2026-12-07 (pending note): the A->B copy button glyph. v1.2.0 as
  built uses "->" (U+2192); on ReviComp 2A the same glyph rendered
  as "..." in the DAW, so the source here has already been switched
  to ">" with the button widened to 28 px. User decision (via the
  main chat): wait and see - keep using v1.2.0 as is, no v1.2.1
  rebuild now. If the user's DAW check shows "...", build a fixed
  version at that point; otherwise the fix rides along with the
  next 480 change/build automatically.

- 2026-12-07: v1.2.1 - A->B copy button glyph fix (SOURCE ONLY;
  GitHub upload / Mac build NOT done - the Mac build follows
  separately, on instruction).
  - The user confirmed by DAW screenshot (2026-12-07) that the
    v1.2.0 copy button renders as "..." in Studio One, exactly the
    failure seen on ReviComp 2A: the "→" glyph (U+2192) is missing
    from the font the DAW uses. The fix that was already in the
    source (button text ">" and width 22 -> 28 px) is now the
    v1.2.1 change. This supersedes the wait-and-see note above -
    the "..." display is confirmed, so the fixed version is being
    prepared.
  - Version bumped 1.2.0 -> 1.2.1 in CMakeLists (project VERSION,
    test app VERSION and JucePlugin_VersionString). The generated
    JuceHeader.h reports versionString = "1.2.1", and the editor
    version label follows (visible as "v1.2.1" in the UI capture).
    SPEC.md section 1 version-display line updated to v1.2.1.
  - Layout re-verified from the actual resized() code (window
    680x380, content width 648): Program 64+6+170, gap 12, Preset
    56+6+144, gap 8, A 26 + 4 + Copy 28 + 4 + B 26, gap 8, ON 76
    = 638 <= 648 (slack 10). The wider copy button fits with NO
    further shrink of the Preset combo. The stale layout comment
    at the top of PluginEditor.cpp (still quoting copy 22 / total
    632) was corrected to 28 / 638.
  - Verification: local Linux build SUCCEEDED (exit 0; plugin,
    VST3 "ReviVerb 480.vst3", Standalone and RetroVerb480Test all
    built). DSP test harness: ALL TESTS PASSED - 47 PASS / 0 FAIL
    (that is every check() call in TestMain.cpp; thresholds
    unchanged; measured values identical to before, Hall tails
    1.33 s / 2.85 s, modulation ratio 0.627). Note: the "49 checks"
    figure in the v1.2.0 entry above was a miscount - the harness
    has 47 checks.
  - UI capture (standing rule): the Linux editor was rendered
    without a window frame to ui-capture.png (680x380) with a
    peerless snapshot harness, and the capture was inspected:
    the copy button clearly shows ">", the selector row fits with
    no overflow / overlap / clipped labels, all knob labels and
    value boxes are fully visible, and the version label reads
    "v1.2.1". No layout problem found.
  - README changelog: v1.2.1 entry added; the v1.2.0 entry's stale
    "source only / not built" wording was corrected (v1.2.0 WAS
    Mac-built and published on 2026-12-07).
  - Changed files: CMakeLists.txt, Source/PluginEditor.cpp,
    SPEC.md, README.md, PROGRESS.md, plus ui-capture.png (new).

## 2026-12-10 - Pending for next update: preset re-selection fix

- User decision (2026-12-10): port the preset re-selection fix
  (corrected pattern in ReviDrum V v1.2.2) into this plugin as part of its
  NEXT update. Do NOT rebuild or release for this fix alone.
- Defect: re-selecting the currently displayed preset does
  nothing - the ComboBox suppresses the change notification
  when the selected id is unchanged, and the processor's
  preset-apply poll skips unchanged selector values - so after
  tweaking knobs there is no way to re-apply the shown preset.
- Fix pattern (CORRECTED 2026-12-10): editor-side plain
  button trigger (PresetMenuButton -> openPresetMenu() showing
  the editor's own PopupMenu) plus processor-side
  requestPresetReapply() honoured by the apply poll, as
  implemented in ReviDrum V v1.2.2 and now in the shared
  template (~/workspace/vst-template/, see TEMPLATE-NOTES.md).
  Do NOT use the earlier v1.2.1 PresetComboBox showPopup()
  override: it latches JUCE ComboBox's private menuActive
  flag, so the menu opens only once (user-reported in DAW).
- Registration only: no source changes, no version bump.

## Pending for next update (recorded 2026-12-11, user request)
- README install section: Automator folder-action explanation added
  locally (auto-remove quarantine on copy into VST3/Components).
  Include README.md in the next GitHub upload/build; no standalone
  rebuild or upload for this alone.


## 元ネタ固有名詞のぼかし（保留・2026-12-13）

- 次回のソース修正・ビルド・GitHub反映のタイミングで、README.md / SPEC.md / PROGRESS.md / ソース・テスト内コメントに残る元ネタ実機のメーカー名・製品名等の固有名詞を、一般的な表現へぼかすか削除する（ユーザー指示 2026-12-13）。この作業だけのための単独アップロード・単独ビルドはしない。
- 型番だけの表記（オペアンプ型番、テープ型番など）はそのままでよい。ハース効果・Dattorro型のような学術・一般用語も残す。
- 免責文でメーカー名を挙げる形も対象。製品名・プラグインコード・バンドルID・パラメーターID・保存形式は変えない。

## Pending - at next build (noted 2026-12-14)
- Rename the build artifact RetroVerb480-macOS -> ReviVerb480-macOS (user rule 2026-12-14:
  renamed plugins' artifact names follow the new product name, past
  and future; fold into the next build, no standalone rebuild).
  Edit .github/workflows/build-mac.yml: the ditto zip name, the
  upload-artifact name, and the artifact path. Also update
  README/PROGRESS artifact-name mentions if any. Plugin contents
  unchanged.

## 2026-12-26 - v1.3.0 GUI redesign (mockup C) + pending items folded in (SOURCE ONLY)

- User approved design mockup C on 2026-12-26 ("C案で実装して"):
  dark charcoal panel with corner screws, green LCD-style
  displays, uppercase letter-spaced labels, red LEDs - the
  atmosphere of a classic hardware reverb remote, rotary knobs
  instead of sliders, original layout. Window 680x380 -> 720x420.
  Title "REVIVERB 480" centred; Program / Preset are LCD fields
  (small caption + large mono value, uppercase); A / ">" (28 px) /
  B panel buttons with a red LED on the active slot; ON is a red
  LED + caption (bypass crossfade unchanged); row A knobs
  (Decay / Shape / Spread / Pre-Delay) with LCD value boxes,
  row B knobs (Bass Decay / Damping / Diffusion / Mix / Output)
  with green value text; knobs have tick marks, green value arc,
  white pointer. Version label bottom-right from project VERSION
  (now 1.3.0 in CMakeLists, all places).
- Preset re-selection fix ported (pending since 2026-12-10):
  Program / Preset triggers are plain buttons (LcdMenuButton)
  showing the editor's own PopupMenu - no ComboBox anywhere in
  the selector row - and the processor honours
  requestPresetReapply() in applyPresetIfChanged(). User presets
  (User: <name>, Save / Delete) stay in the same menu. Program
  menu uses the same pattern; program-change wet fade unchanged.
- Public-text trademark scrub (pending since 2026-12-13) done:
  README.md / SPEC.md / PROGRESS.md / source & test comments no
  longer name the original maker / product (or the similarly
  named third-party products behind the series rename); generic
  wording throughout. Verified by grep over the upload file set:
  0 hits. README also switched to the ファクトリープリセット
  wording and the ">" button wording in current-state text.
- Artifact rename (pending since 2026-12-14) done in
  .github/workflows/build-mac.yml: ditto zip, upload-artifact
  name and path RetroVerb480-macOS -> ReviVerb480-macOS (YAML
  re-parsed OK); README download step updated. Workflow edit
  only - no build run.
- Tools/CaptureMain.cpp added (template capture tool, option
  RETRO_VERB_480_BUILD_CAPTURE) with a delete-before-write fix:
  JUCE FileOutputStream does not truncate an existing file, so
  overwriting a larger old ui-capture.png left trailing bytes
  (the first capture this round read back as the old 680x380
  image). The template tool has the same latent issue.
- Parameter IDs / order / state format / DSP unchanged; old
  projects load as before. One construction-order bug found and
  fixed during verification: refreshValueLabels() ran from the
  first slider attachment's onValueChange before later knobs had
  their parameterID set (null deref, segfault in test/capture);
  now guarded.
- Verification (local Linux, code check only): VST3 / Standalone
  / Test / Capture built (Release; first full build OOM-killed a
  compiler at -j4 under parallel load, completed at -j2).
  Test harness: ALL TESTS PASSED - 61 PASS / 0 FAIL (47 existing
  DSP / snapshot / A/B checks with unchanged measured values -
  Hall tails 1.33 s / 2.85 s, Shape late/early 0.043 -> 0.195 -
  plus 14 new editor-sequence checks: editor created at 720x420,
  preset menu opens 1st/2nd/3rd time through the presenter hook
  (no latch), choosing Vocal Plate applies, re-selecting the
  shown preset after an edit restores its values, dismissing
  (result 0) changes nothing, program menu choose/dismiss/reopen,
  A/B button clicks (triggerClick + dispatch loop; test target
  defines JUCE_MODAL_LOOPS_PERMITTED=1) keep edits across
  switches). UI capture rendered from the implemented editor to
  ui-capture.png (1440x840 at 2x) and inspected: matches mockup
  C, no overflow / overlap / clipped labels, ">" and red LEDs
  visible, version reads v1.3.0.
- Changed files: Source/PluginEditor.h, Source/PluginEditor.cpp,
  Source/PluginProcessor.h, Source/PluginProcessor.cpp,
  Test/TestMain.cpp, Tools/CaptureMain.cpp (new), CMakeLists.txt,
  .github/workflows/build-mac.yml, README.md, SPEC.md,
  PROGRESS.md, ui-capture.png.
- NOT done (awaiting user instruction): GitHub upload, Mac
  build, DAW check. The three pending items above (preset
  re-selection, trademark scrub, artifact rename) are now folded
  in and no longer pending; the README Automator explanation
  (2026-12-11) is in the local README and rides along with the
  next upload as before.
