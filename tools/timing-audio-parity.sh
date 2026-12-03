#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
# Compare complete DMA output with the development feature off/on and with
# a captured offset tightened to 100. Uses the actual generated 727/Hanan bank.
for mode in baseline neutral tight; do
  flags=""
  if [ "$mode" != baseline ]; then flags=-DCOMPAS_CPS7; fi
  if [ "$mode" = tight ]; then flags="$flags -DCOMPAS_NEUTRAL_TIGHTEN"; fi
  "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Wno-sign-compare \
    -DCOMPAS_BOARD -DCOMPAS_HANAN -DCOMPAS_EMU_STORE $flags \
    -Iboard -Isrc -Ibuild -Ibuild/board tests/board-neutral-audio.c \
    src/engine.c board/board.c board/panel.c board/piano.c board/store.c \
    build/board/browser-bank.c -o "build/timing-audio-$mode"
  "build/timing-audio-$mode" > "build/timing-audio-$mode.txt"
done
cmp build/timing-audio-baseline.txt build/timing-audio-neutral.txt
cmp build/timing-audio-baseline.txt build/timing-audio-tight.txt
echo '38 grooves: complete DMA audio identical with feature off, neutral take and Tighten 100.'
