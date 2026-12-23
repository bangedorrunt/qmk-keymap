#pragma once

#include "test_common.h"

// mirror bangedorrunt.h
#define TAP_CODE_DELAY 0
#define DEBOUNCE 5
#define TAPPING_TERM 240
#define TAPPING_TERM_PER_KEY
#define FLOW_TAP_TERM 100
#define TAP_FLOW_TERM 100
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
#define QUICK_TAP_TERM_PER_KEY

// COMBO_ENABLE / REPEAT_KEY_ENABLE / KEY_OVERRIDE_ENABLE come from test.mk rules
#define COMMUNITY_MODULE_TAP_FLOW_ENABLE

// no generated community_modules_introspection.h in test builds
#define ASSERT_COMMUNITY_MODULES_MIN_API_VERSION(major, minor, patch)
#define NEW_SAFE_RANGE SAFE_RANGE
#define TAP_FLOW_PRINT QK_KB_0
#define TAP_FLOW_UP QK_KB_1
#define TAP_FLOW_DOWN QK_KB_2
