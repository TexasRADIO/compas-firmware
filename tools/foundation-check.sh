#!/bin/sh
# Run after the real-bank generators; never opens a device.
set -eu
cd "$(dirname "$0")/.."
cc="${CC:-cc}"
flags="-std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined"
python3 -B tests/test_foundation_lcd.py
"$cc" $flags -Iboard tests/board-usb-realtime.c -o build/test-usb-realtime
"$cc" $flags -DCOMPAS_HANAN -Iboard -Isrc -Ibuild/board tests/board-hanan-bounds.c -o build/test-hanan-bounds
"$cc" $flags -Iboard tests/board-sideman.c -o build/test-sideman
for name in usb-realtime hanan-bounds sideman; do
    UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 "build/test-$name"
done
make build/test-board-editor build/test-board-editor-expressive
for name in board-editor board-editor-expressive; do
    UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 "build/test-$name"
done
sh tools/cps7-check.sh --real
echo 'Foundation host gates passed'
