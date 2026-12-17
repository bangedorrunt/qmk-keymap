#pragma once

// unfortunately, some applications drop or misorder fast key events. this is a
// partial fix to slow down the rate at which macros are sent.
#define TAP_CODE_DELAY 5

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
