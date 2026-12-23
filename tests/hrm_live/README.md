# HRM live test

Human-speed simulation of the real `bangedorrunt.c` home-row config
(real `speculative_hold` + `tap_flow` modules, chordal + permissive hold).
Key events are injected at 40–250 wpm (staccato and rollover, ~110 ms
finger down-time, optional jitter), HID reports are captured and decoded
into the text a host would type, and exact text is asserted.

Covers: isolated taps, all HRM ordered pairs, deep rollover triples,
pangrams at 6 speeds in both modes, alphabet, jitter runs, settled and
fast mod chords for every HRM, layer-tap digits, quick-tap repeat
(J repeats, A does not), tap-flow speed bump, double letters, the
fast-`as` regression (typed text exact, `KC_A` report time <200ms), and the
`bas`+space regressions: same-hand LIFO release and A-release queued
behind pending S must keep `A` in reports <200 ms (host repeat) while
still typing correctly, including opposite-hand linger (`can`).

The test must live inside the QMK fork's `tests/` tree to run (paths in
`test_keymap.c`/`test.mk` assume it). Copy it in, run, copy out:

```sh
cp -R tests/hrm_live ~/tools/keychron-firmware/tests/
make -C ~/tools/keychron-firmware test:hrm_live ALLOW_WARNINGS=yes \
  EXTRAFLAGS="-include $HOME/tools/keychron-firmware/tests/hrm_live/force_include.hxx -Wno-c++11-narrowing -Wno-error"
```

`ALLOW_WARNINGS`/`EXTRAFLAGS` work around host Clang 21 rejecting
pre-existing QMK test-harness code; they do not touch the code under test.
With speculative hold on Alt/Gui too, the speculative test fails; the
Ctrl+Shift set passes. With the held-tap report cap removed, the
`bas`/fast-`as` duration assertions fail.
