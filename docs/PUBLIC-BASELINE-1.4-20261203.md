# Compás public-route baseline — 3 December 2026, 19:23 UTC

Read-only HTTP and GitHub API check before the RC5 launch. This is a dated
snapshot, not proof of what will be live after a deployment.

| Route | Observed result |
| --- | --- |
| `https://thebigbeat.app/compas/install/` | HTTP 200; served HTML contains `const meta` with version `1.1`, identity `FM-1_92210003` and `files/compas-1.1-{en,es}.fwsc`. |
| `https://thebigbeat.app/compas/install/files/compas-1.1-en.fwsc` | HTTP 404, 9-byte response. |
| `https://thebigbeat.app/compas/install/files/compas-1.1-es.fwsc` | HTTP 404, 9-byte response. |
| `https://thebigbeat.app/compas/install/files/compas-1.3-en.fwsc` | HTTP 404, 9-byte response. |
| `https://thebigbeat.app/compas/play/` | HTTP 200, 885071-byte HTML response. Playback was not exercised in this HTTP check. |
| `https://thebigbeat.app/compas/guide/` | HTTP 404, 9-byte response. |
| GitHub `TexasRADIO/compas-firmware` latest release API | `compas-v1.3`, published 24 November 2026; EN/ES firmware, source tarball and release checksums are listed. |

Methods: `curl -L` of the public URLs and
`gh api repos/TexasRADIO/compas-firmware/releases/latest`. The live installer
HTML was saved temporarily at `/private/tmp/compas-live-install-20261203.html`
for inspection; its `const meta` block identifies 1.1. No website or GitHub
mutation was made by this check.

The staged website branch `loudoun-hq/compas-1.4-rc5-site` at `95185e0e` has
the exact RC5 installer metadata and files, the `/compas/play/` browser build,
and a Next `/compas/guide/` route with English and Spanish guide source. Its
43 Compás tests and ten staged asset-hash checks pass locally. A local
production-server check also found and repaired clean install/play/Sideman
route 404s; the local full route and mock MIDI verifier now passes. That branch
is not the public deployment. Release sequence must first publish the verified
tagged source and packages, then deploy the site with those exact bytes, and
read back the installer metadata, both firmware URLs, play and guide routes.
Do not describe the current 1.1 installer or guide as a working launch path.
