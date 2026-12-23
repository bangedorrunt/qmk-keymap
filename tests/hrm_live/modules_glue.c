// Test-only glue: replicate the generated community_modules.c dispatch
// (speculative_hold before tap_flow, as in keymap.json module order).
#include "quantum.h"

extern bool pre_process_record_speculative_hold(uint16_t keycode, keyrecord_t *record);
extern bool process_record_speculative_hold(uint16_t keycode, keyrecord_t *record);
extern void housekeeping_task_speculative_hold(void);
extern bool pre_process_record_tap_flow(uint16_t keycode, keyrecord_t *record);
extern bool process_record_tap_flow(uint16_t keycode, keyrecord_t *record);
extern void housekeeping_task_tap_flow(void);

bool pre_process_record_modules(uint16_t keycode, keyrecord_t *record) {
    return pre_process_record_speculative_hold(keycode, record) && pre_process_record_tap_flow(keycode, record);
}

bool process_record_modules(uint16_t keycode, keyrecord_t *record) {
    return process_record_speculative_hold(keycode, record) && process_record_tap_flow(keycode, record);
}

void housekeeping_task_modules(void) {
    housekeeping_task_speculative_hold();
    housekeeping_task_tap_flow();
}
