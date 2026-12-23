INTROSPECTION_KEYMAP_C = test_keymap.c

COMBO_ENABLE = yes
REPEAT_KEY_ENABLE = yes
SPACE_CADET_ENABLE = no
MAGIC_ENABLE = no
# KEY_OVERRIDE_ENABLE omitted: host clang rejects its warning-as-error; overrides do not affect tap-hold typing

SRC += modules_glue.c
SRC += ../qmk-keymap/modules/getreuer/speculative_hold/speculative_hold.c
SRC += ../qmk-keymap/modules/getreuer/tap_flow/tap_flow.c
