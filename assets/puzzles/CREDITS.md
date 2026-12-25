# Sudoku8020 puzzle collection

Development catalog version 1.

## Upstream project

Open Sudoku
https://gitlab.com/opensudoku/opensudoku

## Classic collection

90 puzzles from Open Sudoku 3.9.2.

Revision:
86b980b0c253042924a64db8af9e264fcf5b9d4f

Source:
app/src/main/java/org/moire/opensudoku/db/DatabaseHelper.java

The source file carries a copyright notice for
Roman Masek (2009) and GPL-3.0-or-later terms.

## Starter collection

200 puzzles from Open Sudoku 5.1.1.

Revision:
ae045dc3b1fbee67ecee065d369151949656b7ab

Source:
app/src/main/assets/starter.txt

The source header states that these puzzles were
generated for Open Sudoku and rated with its own engine.

The asset relocation is documented in commit:
537b27b93b2374331ab3cee73985e79d0ee1bfa7

Commit author: Oscar Garcia Amor.

## Sudoku8020 modifications

- Convert source records into a versioned JSON catalog.
- Preserve permanent puzzle identifiers and provenance.
- Normalize source difficulty classifications.
- Omit solved boards from the playable catalog.
- Preserve original puzzle clues without modification.

Difficulty mapping:

Classic easy / Starter basic: Easy
Classic medium / Starter intermediate: Medium
Classic hard / Starter advanced: Hard
Starter master: Expert

These are inherited difficulty classifications,
not independently established Sudoku8020 ratings.

## Distribution status

Release candidate provenance review (December 24, 2026).

The exact Classic source file has an explicit GPL-3.0-or-later notice.
The Starter source file identifies the puzzles as generated for Open Sudoku;
the repository at the pinned revision includes GPL version 3. The Starter
file does not contain a separate per-file license statement. The project GPL
license is the basis for treating the existing catalog as a release candidate,
subject to any contrary rights information and final release review.

Preserve the upstream license, attribution, exact source references and
corresponding-source delivery. No puzzle clues, IDs, difficulties, ratings
or catalog bytes have been changed. The development-review field in the
version-1 catalog remains as recorded when that catalog was created.
