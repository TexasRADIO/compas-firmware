# Compás 1.4 persistent development

Goal: deliver a concrete offline review package with useful expressive
performance features, a playable real-bank emulator, source/build pins, test
evidence and a handover. No publication or physical installation in this goal.

Workspace: `.compas-expressive-20261202` under the Studio checkout.
Branch: `loudoun-hq/compas-expressive-20261202`.
Base: public main `71a671a`, following 1.3 release `c89ab66a`.
Initial foundation: `bc00801`. Consult git log for subsequent checkpoint pins.

## Completed, 2 December 2026

- Pure integer tightening/offset and flam-gap utility with sanitizer tests.
- Official Emscripten SDK installed at
  `/Volumes/Orange Base/Codex Storage/toolchains/emsdk`; use
  `COMPAS_WASM_LD=/Volumes/Orange Base/Codex Storage/toolchains/emsdk/upstream/bin/wasm-ld`.
- Deterministic ternary rhythm codec; exact size independent of density.
- CPS7 extension supports 128 edited hits across a show and sixteen Tighten
  values. Full insertion refusal is atomic; editing/removing existing entries
  works at capacity.
- Real store/board migration behind `COMPAS_CPS7`; existing default builds
  continue on CPS4/CPS6 until full feature integration.
- Byte-cut NOR tests: all 15,846 interrupted writes pass with stand-in bank
  (CPS4 migration) and real 727/Hanan bank (CPS6 migration). Includes old-sector
  preservation, timing recall, Kumbia recall and malformed-record fallback.
- `make test` passes after storage changes (log `build/expressive-tests.log`);
  ordinary audio and screens are unchanged because the flag remains opt-in.
- Real-bank standalone browser rebuilt using `tools/board-browser.py`; this is
  still the 1.3 behavior, not the promised 1.4 performance package.

## Current design

See `docs/CPS7-FORMAT.md`. Payload 3,815/3,840 bytes, 25 spare. Base3 packing
reclaims 384 bytes from sixteen C7R1 rhythm grids without restricting density.
Do not substitute sparse storage without a worst-case bound. The performance
pool is 128 entries per **show**, not per song. Existing 727 rack supports
16/32 steps; the arrangement supports 24/48 compound grids separately.

## Next work, in order

1. Connect active-take timing to recorded/manual step edits and saved-slot
   ownership. Keep current-slot working edits distinct from saved snapshots.
   Handle copy/move/delete/overwrite and capacity refusal before mutation.
2. Schedule offsets and flams from audio time. Negative offsets need look-ahead
   and explicit first-bar behavior; main flam stroke stays on its intended
   grid/take time. Neutral settings must remain bit-identical.
3. Add explicit panel/browser controls without hiding an existing control.
   Add portable timing format and refuse any export that would lose a take.
4. Expand Editor semantic state (meter, pulse, lane, queued part) with versioned
   fields and exact adapter tests; preserve Editor 13 compatibility.
5. Build real-bank EN/ES review emulator; target build and deadline/RAM/stack
   measurements. External-clock follower stays a separate experiment until its
   transport policy is concretely tested; do not delay the useful review package
   for every proposal item.
6. Package source, pins, review controls, limitations, logs and handover. Mark
   persistent goal complete only when the package exists and has been verified.

## Reproduction

`make build/test-show-codec && build/test-show-codec`

`sh tools/cps7-check.sh` after stand-in generation; `sh tools/cps7-check.sh --real`
after `COMP_STUDIO=$PWD/release-inputs/studio COMP_HANAN=$PWD/release-inputs/hanan
python3 tools/board-browser.py` with the linker variable above.

No PNPM project exists in this isolated firmware repository; its actual gates
are Make, C sanitizer tests, Python and Node tests. The parent Studio checkout
contains unrelated work and must remain untouched.
