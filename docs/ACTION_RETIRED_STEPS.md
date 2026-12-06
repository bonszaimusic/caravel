# Retired steps of action-banks-android.yml (job `wasm`)

Owner decision 2026-11-30 (private metadata issue #101). These steps were written for 0.6.0 and do not run on the
FORMAT 2 basis (see also docs/release-110.md). Their source files stay in `experiments/`.
"Replacement" names registered checks of tools/validate_format2.py that touch the same area. It is NOT a claim of
equal coverage: it was mapped by name and a keyword search, not case by case.

| Retired step | Failure seen | Replacement | Not covered afterwards |
| --- | --- | --- | --- |
| STASIS layout and compact snapshot references (stasis_layout_test.c) | `st_layer` undeclared | ui_storage: uxl_* native pages, format2_performance; effects: stasis_* | exhaustive packed-reference round trip; 0.6.0 page order |
| MIDI CC owns a Random Morph parameter (random_midi_priority_test.c) | retired engine symbol `DX_FIRST` | synthesis_midi: midi_control (general MIDI only) | CC taking ownership from a running Random Morph |
| ENSEMBLE engine (ensemble_test.c) | pair with retired SAMPLE engine | ENSEMBLE presets step (kept); effects: audio, mod | ENSEMBLE is still shipped: its tables, controls, tail, Pair and project round trip as one test |
| ENSEMBLE layer recipes (ensemble_layers_test.c) | pair partner not allowed | none | layering, voice budget, two MIDI channels |
| MORPH JOURNEY from the panel (journey_panel_test.c) | expects 6 ACTION banks | ui_storage: uxl_shared_integration, uxl_shared_pages, evolve_save; kept JOURNEY steps | the old panel keys and SETUP knobs |
| HARM performance (harmony_panel_test.c) | page assertion at line 480, cause not determined | ui_storage: harmony_roles_ui, harmony_build_display; synthesis_midi: chordext, chordsource | physical key map, HOLD, queued moves, external clock under ASan/UBSan |
| 0.6.0 HOME/PAIR/ACTION emulator build | build.py `import` assertion | web_target: wasm-build | the standalone Android HTML |
| action_wasm, action_setup_wasm, action_snapshots_wasm | expect HOME double-tap ACTION | web_target: ux-layers-119; ui_storage: format2_performance | the HOME double-tap flows |
| stasis_granular_wasm, morph_safety_wasm | 0.6.0 expectations | effects: stasis_*; sound14/15 | not mapped case by case |
| stasis_antialias_audio_wasm | assertion on grain edge | effects: stasis_join*, stasis_continuity | the LONG/DRONE spectral check; cause of the failure not determined |
| home_wasm (HOME storage and audio) | ACTION profile expectation | storage_usb: storage; kept storage steps | not mapped case by case |
| Android audio worklet check, standalone HTML/license bundle, artifact upload | no HTML built | none | worklet JavaScript syntax; license bundle of that HTML |
