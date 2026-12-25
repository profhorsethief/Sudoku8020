# Sudoku8020 v0.8.0

Status: locally accepted release candidate, December 25, 2026.
Package: harbour-sudoku8020-0.8.0-2.aarch64.rpm.

## Release changes

- Public application identity and dedicated Sailjail application storage,
  with no optional permissions requested.
- Application and About version 0.8.0.
- Original launcher icon at 86, 108, 128 and 172 pixels.
- 39 prepared personal photographs licensed CC BY 4.0 by Matthew Luckett;
  original two CC BY-SA photograph attributions retained.
- Upstream puzzle provenance documented at exact pinned revisions.
- Native ARM64 RPM, with Qt Quick and Wayland dependency checks.
- X-CallRack-Version=0.8.0 in the desktop entry for update detection.
- No changes to the 290 puzzle definitions, 41 JPEG payloads, engine,
  completion records, or gallery selection behavior since v0.7.0.

## Acceptance

- Host CMake regression: 10/10.
- Native gallery and About regressions: 12/12 and 9/9.
- RPM payload verified by independent extraction; the embedded executable
  matches the accepted ARM64 executable byte-for-byte.
- First installation, application icon launch, gameplay and background
  persistence after closing and reopening: PASS.
- Upgrade from RPM revision 1 to 2 using normal dependency checks: PASS.
- Package verifier and installed executable checksum: PASS.
- CallRack desktop version marker: PASS.
- Current and previous save files verified byte-for-byte after upgrade.
- User visually confirmed previously entered numbers and the selected
  photograph survived the upgrade.
- Private development executable preserved during upgrade.
- Existing nonfatal device Mali/EGL warnings remain.

## Distribution

The package is unsigned. No CallRack listing or public-hosting approval
has yet been obtained. Publish the matching source with the RPM and
preserve each asset's individual attribution. The Starter puzzle data is
identified as generated for the GPL-licensed upstream project, but has
no separate file-specific license notice; see the provenance review.

The private development save is not automatically migrated to the public
application. The current public save directory is retained across upgrades.

## Accepted checksums

ARM64 executable SHA-256:

    ce0cd23d2d46417cb80f04232e7499afbeba98bf35a7ed8c01015f45131fd185

RPM SHA-256:

    a8b4a5a6e26ecc522586df4de544f3eb96fb2045ddcec262976b990967530175
