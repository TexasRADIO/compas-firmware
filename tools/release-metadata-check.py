#!/usr/bin/env python3
"""Refuse stale Compás release metadata for a built bilingual candidate.

Usage: python3 tools/release-metadata-check.py [CANDIDATE_DIR]
This checks local package bytes and packager manifests; it does not publish.
"""
import hashlib
import json
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
if len(sys.argv) > 2:
    raise SystemExit(__doc__)
release = json.loads((root / 'RELEASE.json').read_text())
candidate = Path(sys.argv[1]) if len(sys.argv) == 2 else root / release['candidateFolder']
if not candidate.is_dir():
    raise SystemExit('candidate directory missing: ' + str(candidate))
version = release['version']
build = release['candidateBuild'].lower()
def require(ok, detail):
    if not ok:
        raise SystemExit('release metadata mismatch: ' + detail)

public_rc = release.get('releaseStatus') == 'public-candidate'
for language in ('en', 'es'):
    name = f'compas-{version}-{build}-{language}'
    package = candidate / f'{name}.fwsc'
    manifest_path = candidate / f'{name}.json'
    require(package.is_file() and manifest_path.is_file(), language + ' candidate files in ' + str(candidate))
    manifest = json.loads(manifest_path.read_text())
    raw = package.read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    item = release['packages'][language]
    app = release['application']['byLanguage'][language]
    if public_rc:
        require(item['file'] == manifest['file'] == package.name, language + ' candidate filename')
    else:
        require(item['file'] == f'compas-{version}-{language}.fwsc', language + ' public filename')
    require(item['bytes'] == manifest['bytes'] == len(raw), language + ' package size')
    require(item['sha256'] == manifest['sha256'] == digest, language + ' package SHA-256')
    require(item['applicationSHA256'] == app['sha256'] == manifest['app']['sha256'], language + ' app SHA-256')
    require(app['bytes'] == manifest['app']['bytes'], language + ' app size')
    require(app['slot'] == manifest['app']['slot'] == release['application']['journalSafeLimitBytes'], language + ' app slot')
    require(app['free'] == manifest['app']['free'] == app['slot'] - app['bytes'], language + ' free space')
    require(manifest['product'] == release['firmwareIdentity'], language + ' identity')
    require(manifest['language'] == item['defaultLanguage'] == language, language + ' language')
    require(manifest['loader']['sha256'] == release['updateLoader']['sha256'], language + ' loader')
    require(manifest['savedShowSurvivesFirmwareUpdate'] is False, language + ' update preservation')
    print(f'{language}: {len(raw)} bytes, SHA-256 {digest}, app free {app["free"]}')

english = release['application']['byLanguage']['en']
require(release['application']['bytes'] == english['bytes'], 'canonical app size')
require(release['application']['freeBytes'] == english['free'], 'canonical free space')
if release.get('releaseStatus') == 'stable':
    require(release['promotedCandidate'] == release['candidateBuild'], 'promoted candidate')
    require(release.get('prerelease') is False, 'stable release flag')
    require(release.get('releaseTag') == f'compas-v{version}', 'stable tag')
    print('Stable metadata matches both exact promoted packages')
else:
    if public_rc:
        require(release['prerelease'] is True, 'prerelease flag')
        require(release['releaseTag'] == f'compas-v{version}-{build}', 'RC tag')
    require(release['promotedCandidate'] is None, 'candidate promotion state')
    print('RC metadata matches both exact packages; candidate remains unpromoted')
