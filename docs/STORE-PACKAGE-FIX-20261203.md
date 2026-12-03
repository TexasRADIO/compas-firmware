# Compás 1.4 package journal correction — 3 December 2026

Release remains held. Joe's physical panel SAVE reported **SAVED FOR SESSION**
on the English candidate beginning `baf9a9ec`. Power-cycle was not requested.

## Cause and missed coverage

The retained package encoder pads and encrypts the application slot through
flash 0x920DC. SDK configuration follows through 0x9252A. This overlaps the
claimed CPS7 journal at 0x91000–0x92FFF. The raw headers in the shipped candidate
are encrypted padding, not erased FF. CPS7 correctly protects unknown records
and refuses to erase them. The prior store tests seeded erased virtual NOR;
the packaged boot tests did not press SAVE. Neither covered this combination.

The new exact-package regression reproduces SAVED FOR SESSION on both virtual
flash chips with the old English package. It does not bypass the protection.

## Correction

Keep the pinned encoder and loader. Reserve space for **all** app-area SDK
metadata before 0x91000, then let the encoder produce the directory and its
CRCs with the smaller app slot. Both journal sectors remain raw FF. SDK bytes,
boot head, updater, application and sample bytes remain unchanged. No runtime
erase of unrecognised records is added. Future-format protection stays intact.

The actual application capacity is now 576128 bytes: English has 3520 bytes
free and Spanish 3524. The earlier 4640/4644 figures did not reserve SDK metadata.
Firmware installation still clears user shows, as documented.

## Verification and outstanding work

- Encoder regression tests reproduce the overlap, validate directory CRCs and
  SDK/app round trips, preserve the boot head and reject oversized applications.
- The package guard now requires raw erased journal sectors for persistent builds.
- Exact-package SAVE, repeated SAVE and reboot recall pass on both flash chips
  for English and Spanish. Bytes outside the journal remain unchanged.
- Exact corrected packages pass boot, identity and PLAY/STOP on both virtual chips.
- Application code/data hashes are unchanged; earlier code timing receipts are
  retained with that scope. These package hashes are new candidates.
- Corrected English package installed through the normal updater; fresh identity
  confirmed FM-1_92210004. Joe confirmed SET SAVED, switched power off/on, and
  confirmed tempo 101 was recalled. This is a physical tempo-persistence pass,
  not yet an expressive offset/flam/Tighten recall pass.
- Expressive physical recall, corrected Spanish installation checks and
  publication are still pending. Do not propagate the previous pins.

`tools/board-packaged-store.py` uses the package's actual raw flash as its seed,
including its encrypted padding and SDK configuration. It must not be replaced
with an all-FF seed. `--expect-blocked` reproduces the old candidate failure.
