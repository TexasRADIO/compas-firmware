# Compás 1.4 release candidate

Compás turns the M-VAVE FM-1 into a bilingual Latin rhythm section: drums,
bass, hand percussion, a TR-727-inspired percussion instrument and the Hanan
Kumbia kit. Call an intro, verse, chorus, bridge, break or ending from the
keyboard and the band changes on the musical boundary.

1.4 RC6 adds reversible timing, Tighten and deliberate flam strokes to the 727,
a CPS7 journal and versioned `.cpshow` v3 files. SEQ cycles pads, steps and
timing. The output stage adds up to 12 dB of make-up gain with peak control,
and the panel gains a dedicated key-light scanner and illuminated button labels.

This is a **release candidate**. Download the English-default or Spanish-default
package below; both contain the same bilingual instrument.

The existing bank contains 38 source-labelled groove studies, with 6/8
and 12/8 timing. Kumbia has its own LEVEL / NIVEL control. The instrument retains the corrected
final digital output conversion. It retains Compás 1.2's ROOM,
tempo-synced ECHO, GLUE, MIDI clock, Sideman and two-way Big Beat Editor.
Both packages contain the same instrument and languages; they differ only in
the language shown at first boot.

- [Release candidate downloads](https://github.com/TexasRADIO/compas-firmware/releases/tag/compas-v1.4-rc6)
- [English guide](docs/GUIDE-1.4-EN.md)
- [Guía en español](docs/GUIDE-1.4-ES.md)
- [Stable 1.3 release](https://github.com/TexasRADIO/compas-firmware/releases/tag/compas-v1.3)

Choose the English-default or Spanish-default package. The firmware identity
is `FM-1_92210004`. Change the screen language at any time: open GLO and
turn Knob 3. ALGORITHM remains Energy. The physical VOLUME control is the overall MASTER. On Kumbia,
K4 is LEVEL / NIVEL; OCT− and OCT+ change the sample CLOCK / RELOJ in Hz.

The 38 entries are accompaniment studies rather than claims to reproduce a
whole regional practice. Their source notes distinguish published reductions,
authored support, proxy voices and work still awaiting local musician review.
Compound-meter BPM counts dotted-quarter pulses; MIDI clock remains 24 PPQN.

Compás keeps shows and user rhythms in its CPS7 journal across power-off.
Installing firmware rewrites that journal, so preserve your work before an
update. Browser shows export as `.cpshow` v3. The existing USB Editor 13
does not transfer the new expressive take data; do not assume its backup
preserves native timing edits. Exact package hashes are in
[RELEASE.json](RELEASE.json). See [BUILDING.md](BUILDING.md) for reproduction,
[the English guide](docs/GUIDE-1.4-EN.md),
[the Spanish guide](docs/GUIDE-1.4-ES.md) and
[LICENSING.md](LICENSING.md) for licences and credits.

Compás is GPL-3.0-only. Included third-party material keeps its stated licence.
M-VAVE and FM-1 are trademarks of their owners; Compás is independent and is
not affiliated with or endorsed by M-VAVE.
