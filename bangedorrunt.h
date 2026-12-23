#pragma once

// 0: core waits TAP_CODE_DELAY on every tap-hold tap release, stalling the
// matrix scan; back-to-back reports are fine on macos. the username macro
// keeps its own explicit 5ms delay in bangedorrunt.c.
#define TAP_CODE_DELAY 0
// release defer window for asym_eager_defer_pk (presses report instantly).
#define DEBOUNCE 5

// tap-hold configuration for home row mods.
#define TAPPING_TERM 240
#define TAPPING_TERM_PER_KEY
#define FLOW_TAP_TERM 100
#define TAP_FLOW_TERM 100
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
#define QUICK_TAP_TERM_PER_KEY

// when idle, turn off layer lock after 60 seconds.
#define LAYER_LOCK_IDLE_TIMEOUT 60000
