# Public distribution preparation

The frozen v0.7.0 development release is retained unchanged. Local release-candidate packaging may proceed. Public publication still
requires final review of the RPM, complete corresponding-source delivery
and applicable store requirements.

## Software

GPL-3.0-or-later. Preserve the existing LICENSE, upstream copyright notices,
source provenance and build instructions. Distribute the exact corresponding
source for the public executable with, or alongside, its binary RPM.
See https://www.gnu.org/licenses/gpl-3.0.html.

## Photograph collection

The 39 prepared personal photographs are licensed CC BY 4.0 by their
photographer, Matthew Luckett. The photographer approved this license on
December 24, 2026. This authorization applies to the prepared game assets,
not the photographer's unprovided full-resolution originals.

https://creativecommons.org/licenses/by/4.0/

Both existing external source pages were reviewed on December 24, 2026:

- Ivvavik National Park, Daniel Case, CC BY-SA 3.0:
  https://commons.wikimedia.org/wiki/File:Sheep_Slot_Rapids_and_mountain_landscape,_Ivvavik_National_Park,_YT.jpg
- New Forest, Jim Champion, CC BY-SA 2.0:
  https://www.geograph.org.uk/photo/408541
  https://commons.wikimedia.org/wiki/File:Path_along_the_edge_of_Lymington_River,_New_Forest_-_geograph.org.uk_-_408541.jpg

Retain the existing individual licenses, source URLs, attribution and
modification notices. Photograph licenses are distinct from the software
license. See assets/backgrounds/CREDITS.md and manifest.json.

Only the prepared JPEGs are intended for public distribution. Source release
archives should use a clean tracked snapshot, not private Git histories,
original images, personal saves, development logs or recovery checkpoints.

## Puzzle collection

The existing 290-puzzle catalog was reviewed against both pinned source
revisions. Classic has an explicit GPL-3.0-or-later notice in its source
file. Starter is identified as generated for Open Sudoku and is in the
GPL-licensed repository; its file header does not independently state a
license. Preserve the distinction and the exact source references in
assets/puzzles/CREDITS.md and docs/UPSTREAM.md.

No change has been made to puzzle values or identifiers. Keep the original
conversion tools and attribution in the corresponding source, including
instructions for retrieving the pinned upstream source if needed. Do not
publish the private recovery archive or local Git history as source delivery.
Revisit the license assessment if any conflicting rights information emerges.

## Package preparation

The proposed first public package is harbour-sudoku8020, version 0.8.0,
for aarch64 (RPM release 2). The original launcher icon is distributed under the project
GPL-3.0-or-later license. The photographs retain their separate licenses.
The desktop entry requests no optional Sailjail permissions.
The public application's default save uses Qt AppDataLocation with
organization org.sudoku8020 and application Sudoku8020. Existing private
development saves are left untouched; migration, if desired, must be
explicitly tested with a backup. --save-path remains available for isolated
development tests. This is not proof that the store has accepted the RPM.

## CallRack submission

The desktop entry includes X-CallRack-Version=0.8.0 for installed-version
detection. The proposed distribution route is a public source repository
and a release containing the ARM64 RPM and exact corresponding source.
Request inclusion using the CallRack developer instructions; listing and
publication are separate from local package acceptance.

References:
- https://github.com/72ka/CallRack#developers--add-your-app
- https://harbour.jolla.com/faq
- https://docs.sailfishos.org/Develop/Apps/Application_Permissions/
- https://github.com/sailfishos/sailjail-permissions
