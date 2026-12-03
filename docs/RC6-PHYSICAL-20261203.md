# Compás 1.4 RC6 — physical USB result, release held

3 December 2026. The exact English and Spanish RC6 packages were installed in
turn on the same FM-1 at USB `0x01100000`. Both booted as normal
`FM-1_92210004`. English RC6 was reinstalled at the end; a separate identity,
language and stopped-state readback passed. All test handles were closed and
the shared device lease was released. This records USB and transport behavior,
not visual LED quality or analogue output level.

| Case | English RC6 | Spanish RC6 |
| --- | ---: | ---: |
| Package SHA-256 | `5ca015bd68a27df3de38e98b81e80b470c7efbfecc460a5a99226705d2770dad` | `0a4002bab0dcededd1515ce755ee5276e1dd8909f59060beaeb38aeac0240003` |
| Package-check reads before full write | 18 | 18 |
| Groove Start/Stop journeys | 38 passed | 38 passed |
| Straight/compound MIDI clock cases | 7 passed | 7 passed |
| Effects-on soak | 20.67 s | 10.56 s |
| Continue, Stop and language telemetry | passed, language 0 | passed, language 1 |

The preflight identified one `Compas@01100000` USB device and one
`Big Beat FM1 MIDI` pair. It retained the same-unit documented independent
m-bootloader 2.3 / REC-OCT recovery route and the verified public Compás 1.3
English return package, SHA-256
`c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5`.
Each RC6 flash image ends at `0x93000`; its boot head and updater loader match
the pinned Compás reference, and its show journal is raw erased NOR at
`0x91000–0x93000`. The independent recovery gesture was not exercised in this
session, and no bootloader or protected region was written.

The Harrison Flex 10 appeared to CoreAudio outside the process sandbox.
A two-second stopped control capture on its selected 48 kHz stereo input
measured channel peaks of −82.42 and −81.75 dBFS. Physical FM-1 VOLUME was
last left at zero. These are neither a VOLUME-100 result nor calibrated
analogue volts or dBu.

The private candidate handover retains full installer logs, native USB wire
captures, result JSON and the Harrison control capture. Evidence SHA-256:

- English native result: `548cb9ad32a9d64826c421267326c087b4fd11240f93ed589500d6d95bb3dcf0`.
- Spanish native result: `e69ef36ccd40e12651377f0f1746d36dc86c8a084c3588f7001319a82dc3ffbf`.
- Final English identity/state: `b9182edc45abf80d81fee42408fd07597ec6c259152912ad93530032d30480ae`.
- Harrison stopped capture: `4fef29c89ed8b68b1a8bfd074e2f4a942fccf825686a347c7df78c6f5425cc74`.

Before promotion, a person at the unit must judge selected/queued keys and
upper-button legends while playing, capture and listen to a busy groove at
physical VOLUME 100 on the same Harrison LINE inputs, and prove that OFFSET
+12, TIGHT 37 and SEL FLAM ON recall after SAVE and physical power cycle.
`SAVED FOR SESSION` does not pass that persistence check. Firmware installation
clears CPS7; the existing USB Editor cannot back up native expressive takes.
No release tag, website deployment or directory propagation occurred.
