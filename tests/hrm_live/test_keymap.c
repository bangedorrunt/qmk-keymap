#include "quantum.h"

// left half cols 0-4, right half cols 5-9; space is neutral (row3 col4 '*')
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = {
    {'L', 'L', 'L', 'L', 'L', 'R', 'R', 'R', 'R', 'R'},
    {'L', 'L', 'L', 'L', 'L', 'R', 'R', 'R', 'R', 'R'},
    {'L', 'L', 'L', 'L', 'L', 'R', 'R', 'R', 'R', 'R'},
    {'L', 'L', 'L', 'L', '*', 'R', 'R', 'R', 'R', 'R'},
};

// the real keymap code under test: HRM macros + all tap-hold callbacks
#include "../../../qmk-keymap/bangedorrunt.c"
