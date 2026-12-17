#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

echo "Building and flashing Keychron K3 Pro (ANSI RGB, getreuer keymap)."
echo "When QMK waits for the bootloader:"
echo "- With this keymap installed, press Fn + Esc."
echo "- With stock firmware, hold Esc while you move the mode switch from Off to Cable."

mise install
mise exec -- qmk flash -kb keychron/k3_pro/ansi/rgb -km getreuer
