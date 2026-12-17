# QMK Userspace Codebase Guidelines

This document provides guidelines for AI coding agents working with this QMK userspace repository.

BUILD/LINT/TEST COMMANDS
- Install project tools: `mise install`
- Build specific target: `mise exec -- qmk compile -kb keychron/k3_pro/ansi/rgb -km getreuer`
- Build all userspace targets: `mise exec -- qmk userspace-compile`
- Build and flash K3 Pro: `./install-k3-pro.sh`
- Build with make: `mise exec -- make keychron/k3_pro/ansi/rgb:getreuer`
- Lint/format code: `clang-format -style=file -i file.c` or use `treefmt`
- Test format check: `clang-format -style=file -dry-run -Werror file.c`

CODE STYLE GUIDELINES
- Formatting: Based on Google style, 2-space indent, 80 char limit (see .clang-format); keymaps keep `// clang-format off`
- Includes: Use `#include QMK_KEYBOARD_H` for QMK headers, `#include "bangedorrunt.c"` for shared code, `#include "keychron_84_keymap.c"` for the shared keymap
- Naming: Use HRM_ prefix for home row mods, descriptive enum names for layers
- Types: Use QMK standard types like uint16_t, keyrecord_t, keycode strings
- Callbacks: Implement per-key tap-hold callbacks and guard optional code with `#ifdef`
- Structure: Include root `rules.mk` in keymap `rules.mk`, match configuration hierarchy
- Directories: Use root-level shared files instead of `users/` directory

REPOSITORY STRUCTURE
├── keyboards/               # Keyboard-specific keymaps
│   └── keychron/
│       ├── k3_pro/ansi/rgb/keymaps/getreuer/
│       ├── k2_pro/ansi/rgb/keymaps/getreuer/
│       ├── k2_version_3/ansi/rgb/keymaps/getreuer/
│       └── k2_max/ansi/rgb/keymaps/getreuer/
├── layouts/                 # Layout-based keymaps (alternative structure)
├── users/                   # User-specific shared code (alternative structure)
├── features/                # Local copies of custom QMK features
├── modules/getreuer/        # Git submodule with tap_flow and speculative_hold
├── bangedorrunt.c           # Shared layers, home row mods, tap-hold and macros
├── bangedorrunt.h           # Shared tap-hold and layer lock configuration
├── keychron_84_keymap.c     # Shared 6-layer 84-key keymap
├── rules.mk                 # Global build configuration
├── qmk.json                 # Build targets configuration
├── install-k3-pro.sh        # Build and flash helper for the K3 Pro
├── mise.toml                # Project-pinned QMK CLI and ARM GCC toolchain
├── Makefile                 # Build system entry point
└── README.md                # Setup and keymap documentation

BUILD SYSTEM
- Build targets are defined in `qmk.json`
- Current targets:
  - `keychron/k3_pro/ansi/rgb` with `getreuer`
  - `keychron/k2_pro/ansi/rgb` with `getreuer`
  - `keychron/k2_version_3/ansi/rgb` with `getreuer`
  - `keychron/k2_max/ansi/rgb` with `getreuer`
- Add targets: `qmk userspace-add -kb <keyboard> -km <keymap>`
- List targets: `qmk userspace-list`
- `mise.toml` pins `pipx:qmk` 1.2.0 and `gcc-arm-none-eabi` 13.3.1 at project level; run `mise install` in the repository root
- Root `rules.mk` sets global defaults with `?=` for overridable settings, `=` for enforced features
- Root `rules.mk` enables `KEY_OVERRIDE_ENABLE`, `COMBO_ENABLE`, `REPEAT_KEY_ENABLE`, `CAPS_WORD_ENABLE`, `NKRO_ENABLE`, `LAYER_LOCK_ENABLE`, and `EXTRAKEY_ENABLE`
- Each keymap `keymap.json` includes the modules `getreuer/speculative_hold` and `getreuer/tap_flow`
- Keychron K2 Version 3 and K2 Max keymaps define `KEYCHRON_COMMON_HANDLER`; K2 Max defines `KEYMAP_2P4G_KEY` for `P2P4G`
- Keymaps set `DYNAMIC_KEYMAP_LAYER_COUNT` to 8 so the six shared layers fit

CODING CONVENTIONS
- Home Row Mods:
  - `HRM_A = LALT_T(KC_A)` (Option/Alt)
  - `HRM_S = LSFT_T(KC_S)` (Shift)
  - `HRM_D = LCMD_T(KC_D)` (Cmd/GUI)
  - `HRM_F = LCTL_T(KC_F)` (Ctrl)
  - `HRM_J = RCTL_T(KC_J)` (Ctrl)
  - `HRM_K = RCMD_T(KC_K)` (Cmd/GUI)
  - `HRM_L = RSFT_T(KC_L)` (Shift)
  - `HRM_SCLN = RALT_T(KC_SCLN)` (Option/Alt)
- Layer access: `NUM_V = LT(NUM, KC_V)` opens the NUM layer; `NAV_W = MT(MOD_MEH, KC_W)`
- `SYM` layer: It remains defined in `keychron_84_keymap.c`, but no key opens it now because `A` and `;` hold Option/Alt
- Custom keycodes: `USRNAME = NEW_SAFE_RANGE`; do not start user keycodes at `SAFE_RANGE` on Keychron boards because it collides with keyboard keycodes
- Layer definitions: Use descriptive enum names (`MAC_BASE`, `MAC_FN`, `WIN_BASE`, `WIN_FN`, `SYM`, `NUM`)
- Tap-hold callbacks: `get_quick_tap_term()`, `is_flow_tap_key()`/`get_flow_tap_term()`, `is_tap_flow_key()`/`get_tap_flow_term()`/`get_tap_flow()`, and `get_speculative_hold()`
- Layer Lock: NUM layer uses core `QK_LLCK`; `LAYER_LOCK_IDLE_TIMEOUT` is 60 seconds
- Bootloader: `QK_BOOT` is on the top-left key of the Fn layer; press `Fn` + `Esc`
- Key Overrides: Wrap with `#ifdef KEY_OVERRIDE_ENABLE`
- Shared code: Include directly with `#include "bangedorrunt.c"`

DEVELOPMENT WORKFLOW
1. Always read existing files to understand current patterns
2. Check root `rules.mk` to understand enabled features before using them
3. Include shared code with `#include "bangedorrunt.c"` and the shared keymap with `#include "keychron_84_keymap.c"`
4. Follow tap-hold patterns with per-key callbacks
5. Use feature guards (`#ifdef`) around optional code
6. Update `README.md` and this file when you change the keymap, targets, or setup
7. Test all targets with `mise exec -- qmk userspace-compile` before committing
8. Use git submodules with `git submodule update --init --recursive`
