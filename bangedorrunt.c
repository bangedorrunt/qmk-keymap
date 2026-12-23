
enum layers {
  MAC_BASE,
  MAC_FN,
  WIN_BASE,
  WIN_FN,
  SYM,
  NUM,
};

enum custom_keycodes { USRNAME = NEW_SAFE_RANGE };
// short aliases for home row mods and other tap-hold keys.
#define HYPR_ESC MT(MOD_HYPR, KC_ESC)

#define NAV_W MT(MOD_MEH, KC_W)

#define HRM_A LALT_T(KC_A)
#define HRM_S LSFT_T(KC_S)
#define HRM_D LCMD_T(KC_D)
#define HRM_F LCTL_T(KC_F)
#define HRM_J RCTL_T(KC_J)
#define HRM_K RCMD_T(KC_K)
#define HRM_L RSFT_T(KC_L)
#define HRM_SCLN RALT_T(KC_SCLN)

#define NUM_V LT(NUM, KC_V)

///////////////////////////////////////////////////////////////////////////////
// tap-hold configuration (https://docs.qmk.fm/tap_hold)
///////////////////////////////////////////////////////////////////////////////
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t* record) {
  // if you quickly hold a tap-hold key after tapping it, the tap action is
  // repeated. key repeating is useful e.g. for vim navigation keys, but can
  // lead to missed triggers in fast typing. here, returning 0 means we
  // instead want to "force hold" and disable key repeating.
  switch (keycode) {
    // repeating is useful for vim navigation keys.
    case HRM_J:
    case HRM_K:
    case KC_H:
    case HRM_L:
      return QUICK_TAP_TERM;  // enable key repeating.
    default:
      return 0;  // otherwise, force hold and disable key repeating.
  }
}

#if defined(FLOW_TAP_TERM) || defined(COMMUNITY_MODULE_TAP_FLOW_ENABLE)
static bool is_flow_tap_keycode(uint16_t keycode) {
  if ((get_mods() & (MOD_MASK_CG | MOD_BIT_LALT)) != 0) {
    return false;  // disable flow tap on hotkeys.
  }
  // extract the tap keycode from tap-hold keys
  uint16_t tap_keycode = keycode;
  if (IS_QK_MOD_TAP(keycode)) {
    tap_keycode = QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
  } else if (IS_QK_LAYER_TAP(keycode)) {
    tap_keycode = QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
  }

  switch (tap_keycode) {
    case KC_SPC:
    case KC_A ... KC_Z:
    case KC_DOT:
    case KC_COMM:
    case KC_SCLN:
    case KC_SLSH:
      return true;
  }
  return false;
}

static uint16_t get_flow_tap_term_for(uint16_t keycode, uint16_t prev_keycode,
                                      uint16_t term) {
  // only apply flow tap when following a letter key, and not hotkeys.
  if (is_flow_tap_keycode(keycode) && is_flow_tap_keycode(prev_keycode)) {
    switch (keycode) {
      case HRM_F:
      case HRM_J:
      case HRM_S:
      case HRM_L:
      case NAV_W:
      case NUM_V:
        return term - 35;  // shorter timeout otherwise
      case HRM_A:
      case HRM_D:
      case HRM_K:
      case HRM_SCLN:
        return term;  // longer timeout otherwise.
    }
  }

  return 0;  // disable flow tap otherwise.
}
#endif

#ifdef FLOW_TAP_TERM
bool is_flow_tap_key(uint16_t keycode) {
  return is_flow_tap_keycode(keycode);
}

uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t* record,
                           uint16_t prev_keycode) {
  return get_flow_tap_term_for(keycode, prev_keycode, FLOW_TAP_TERM);
}
#endif  // FLOW_TAP_TERM

#ifdef COMMUNITY_MODULE_TAP_FLOW_ENABLE
bool is_tap_flow_key(uint16_t keycode) {
  return is_flow_tap_keycode(keycode);
}

uint16_t get_tap_flow_term(uint16_t keycode, keyrecord_t* record,
                           uint16_t prev_keycode) {
  return get_flow_tap_term_for(keycode, prev_keycode, TAP_FLOW_TERM);
}

uint16_t get_tap_flow(uint16_t keycode, keyrecord_t* record,
                      uint16_t prev_keycode) {
  return get_flow_tap_term_for(keycode, prev_keycode, TAP_FLOW_TERM);
}
#endif

bool get_speculative_hold(uint16_t keycode, keyrecord_t* record) {
  // ctrl+shift only: instant mods for chords/clicks; alt/gui flashes type
  // dead keys or open menus. held-tap cap below bounds shift leaks to taps.
  switch (keycode) {
    case HRM_F:
    case HRM_J:
    case HRM_S:
    case HRM_L:
      return true;
  }
  return false;  // disable otherwise.
}

#ifdef COMBO_ENABLE
const uint16_t combo_dummy[] PROGMEM = {COMBO_END};
combo_t key_combos[] = {
    // map dummy combo to KC_NO so it does nothing
    COMBO(combo_dummy, KC_NO),
};
#endif

///////////////////////////////////////////////////////////////////////////////
// user macro callbacks (https://docs.qmk.fm/feature_macros)
///////////////////////////////////////////////////////////////////////////////
void keyboard_post_init_user(void) {}

// a tap settled while its key is still held (tap-flow conversion or chordal
// settle) sits in reports until physical release; past the host repeat
// delay that types repeats. unregister it 100ms after emission instead.
#define HELD_TAP_RELEASE_MS 100
typedef struct {
  keypos_t pos;
  uint8_t  code;
  uint32_t deadline;
  bool     active;
} held_tap_t;
static held_tap_t held_taps[8] = {};

static void held_tap_track(keypos_t pos, uint8_t code) {
  for (uint8_t i = 0; i < 8; i++) {
    if (!held_taps[i].active || KEYEQ(held_taps[i].pos, pos)) {
      held_taps[i] = (held_tap_t){.pos = pos, .code = code, .deadline = timer_read32() + HELD_TAP_RELEASE_MS, .active = true};
      return;
    }
  }
}

static void held_tap_forget(keypos_t pos) {
  for (uint8_t i = 0; i < 8; i++) {
    if (held_taps[i].active && KEYEQ(held_taps[i].pos, pos)) {
      held_taps[i].active = false;
    }
  }
}

void housekeeping_task_user(void) {
  const uint32_t now = timer_read32();
  for (uint8_t i = 0; i < 8; i++) {
    if (held_taps[i].active && (int32_t)(now - held_taps[i].deadline) >= 0) {
      unregister_code(held_taps[i].code);
      held_taps[i].active = false;
    }
  }
}

bool process_record_user(uint16_t keycode, keyrecord_t* record) {
#ifdef KEYCHRON_COMMON_HANDLER
  if (!process_record_keychron_common(keycode, record)) {
    return false;
  }
#endif
  if (!record->event.pressed) {
    held_tap_forget(record->event.key);
  } else if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
    // core-settled tap: track unless this key repeats on quick tap (j/k/l)
    if (record->tap.count > 0 && get_quick_tap_term(keycode, record) == 0) {
      const uint8_t code = IS_QK_MOD_TAP(keycode) ? QK_MOD_TAP_GET_TAP_KEYCODE(keycode) : QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
      if ((KC_A <= code && code <= KC_Z) || code == KC_SCLN) {
        held_tap_track(record->event.key, code);
      }
    }
  } else if ((KC_A <= keycode && keycode <= KC_Z) || keycode == KC_SCLN) {
    // tap-flow converted tap (plain letter at a tap-hold position)
    if (keycode != KC_J && keycode != KC_K && keycode != KC_L) {
      const action_t act = layer_switch_get_action(record->event.key);
      if (act.kind.id == ACT_LMODS_TAP || act.kind.id == ACT_RMODS_TAP) {
        if (act.key.code == keycode) held_tap_track(record->event.key, (uint8_t)keycode);
      } else if ((act.kind.id == ACT_LAYER_TAP || act.kind.id == ACT_LAYER_TAP_EXT) && act.layer_tap.code == keycode) {
        held_tap_track(record->event.key, (uint8_t)keycode);
      }
    }
  }

  if (record->event.pressed) {
    switch (keycode) {
      case USRNAME:
        SEND_STRING_DELAY("bangedorrunt", 5);
        return false;
    }
  }

  return true;
}
#ifdef KEY_OVERRIDE_ENABLE
// hyper + j/k/l/h -> down/up/right/left
const key_override_t hypr_j_override =
    ko_make_basic(MOD_MASK_CSAG, HRM_J, KC_DOWN);
const key_override_t hypr_k_override =
    ko_make_basic(MOD_MASK_CSAG, HRM_K, KC_UP);
const key_override_t hypr_l_override =
    ko_make_basic(MOD_MASK_CSAG, HRM_L, KC_RIGHT);
const key_override_t hypr_h_override =
    ko_make_basic(MOD_MASK_CSAG, KC_H, KC_LEFT);

const key_override_t* key_overrides[] = {&hypr_j_override, &hypr_k_override,
                                         &hypr_l_override, &hypr_h_override};
#endif

