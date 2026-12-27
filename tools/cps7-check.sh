#!/bin/sh
# Actual journal/board code against simulated NOR; no device access.
set -eu
cd "$(dirname "$0")/.."
bank=build/standin
flags=""
name=standin
case "${1:-}" in
  --real) bank=build/board; flags=-DCOMPAS_HANAN; name=real ;;
  "") ;;
  *) echo 'usage: sh tools/cps7-check.sh [--real]' >&2; exit 2 ;;
esac
test -f "$bank/browser-bank.c"
for suite in cps7-store take timing-playback timing-panel compound-save store-undo compound-rack live; do
test_flags=""
case "$suite" in timing-playback|compound-rack) test_flags=-DCOMPAS_TIMING_TEST ;; esac
"${CC:-cc}" -std=c11 -O1 -g -Wall -Wextra -Werror -Wno-sign-compare \
  -fsanitize=address,undefined -DCOMPAS_BOARD -DCOMPAS_CPS7 \
  -DCOMPAS_EMU_STORE -DCOMPAS_UNIT_STORE $flags $test_flags \
  -Iboard -Isrc -I"$bank" -Ibuild -Ibuild/board \
  "tests/board-$suite.c" src/engine.c board/board.c board/panel.c \
  board/piano.c board/store.c "$bank/browser-bank.c" -o "build/test-$suite-$name"
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 "build/test-$suite-$name"
done
