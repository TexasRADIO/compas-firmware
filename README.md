# Compás 1.5 RC1 · En Vivo

A bilingual Latin rhythm section for the M-VAVE FM-1 with 38 groove studies, bass, hand percussion, 727 recordings, nine synthesized percussion voices and Hanan Kumbia.

[Download 1.5 RC1](https://github.com/TexasRADIO/compas-firmware/releases/tag/compas-v1.5-rc1) · [English / Español](docs/RELEASE-NOTES-1.5-rc1.md) · [Play the CDMX rehearsal](docs/EN-VIVO-15.md) · [Stable 1.4](https://github.com/TexasRADIO/compas-firmware/releases/tag/compas-v1.4)

### Try it now

Unzip the player download and open **Compas-1.5-Live.html** in desktop Chrome. It includes the instrument and a separate 16-bar CDMX rehearsal file. The standalone player adds rehearsal, Stage arrangements, Saludo, one-pass recording and pedal control.

### On the FM-1

Call a section, then change Energy. Both cues survive. From Band press REC, tap a conga and press OCT+ to open Sound. OCT− changes that family between 727 recordings and synthesis. The four knobs shape tuning, body, attack and damping. The recorded kit is the default at startup.

The step editor now covers 6/8 and 12/8. This candidate includes save recall for compound-meter shows and undo of the last SAVE. Review the [update warning](docs/RELEASE-NOTES-1.5-rc1.md) before installing. This repository also retains the 1.4 playing guides for the underlying controls.

Choose the English-default or Spanish-default package. The firmware identity
is `FM-1_92210005`. Change the screen language at any time: open GLO and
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
