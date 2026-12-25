# Sudoku8020 Architecture

Status: Phase 1 development foundation
Development version: 0.1.0
Target release: 1.0.0

## Purpose

Sudoku8020 is an offline, open-source Sudoku game
designed specifically for the Callback 8020.

The application prioritizes physical keypad input,
readability, nature photography and native operation.

## Target platform

- Callback 8020
- Sailfish OS
- AArch64
- Qt 5 / QML
- Native RPM distribution
- Intended submission to the Calldeck app store

Store submission requirements remain to be verified.

## Upstream foundations

Primary engine reference:

- Open Sudoku 3.9.2
- Commit 86b980b0c253042924a64db8af9e264fcf5b9d4f

Supplemental reference:

- Open Sudoku 5.1.1
- Commit ae045dc3b1fbee67ecee065d369151949656b7ab

Repository:

https://gitlab.com/opensudoku/opensudoku.git

## Engine

The engine shall use standard C++17 without
mandatory Qt or Android dependencies.

Responsibilities:

- Classic 9x9 Sudoku board
- Immutable original clues
- Editable player values
- Nine-bit pencil-mark representation
- Row, column and box validation
- Conflict identification
- Candidate calculation
- Exact-cover solving
- Solution counting, capped at two
- Puzzle completion detection
- Undo and redo
- Optional automatic pencil-mark removal

The solver must distinguish invalid, unsolvable,
uniquely solvable and multiply solvable boards.

Solving original clues and solving current player
values must be separate operations.

## Application controller

Responsibilities:

- Bridge the engine to Qt/QML
- Normalize physical and touch input
- Manage active cell and input mode
- Manage game lifecycle
- Track elapsed playing time
- Coordinate persistence
- Expose engine state to the interface

## Presentation

Design reference resolution: 480x640.

Actual drawable dimensions and scaling must be
verified on the physical Callback.

Requirements:

- Full-screen nature photograph
- Square Sudoku grid over photograph
- Default board backing opacity: 75 percent
- Adjustable board backing opacity
- Opaque, readable numbers and pencil marks
- Distinct selected-cell highlighting
- Distinct original clues and player entries
- Conflict highlighting
- Difficulty and elapsed-time indicators
- Visible pencil-mark mode indicator
- Keypad-first menus
- Optional touchscreen interaction

Opacity applies to the board backing, not to
numbers, grid lines or other essential indicators.

## Photography

Target: 32 nature photographs.

Categories:

- Mountains
- Forests
- Waterfalls
- Coastlines
- Deserts
- Lakes and rivers
- Meadows and wildflowers
- Night skies

Four photographs per category are preferred.

Images shall be cropped to the reference aspect
ratio without stretching and stored locally.

Prefer public-domain, CC0 and CC BY photographs.
Other compatible licenses require individual review.

Maintain an attribution manifest containing original
source, creator, license and modification details.

Background selection shall remain stable during
a puzzle and persist with saved game state.

Provide manual background selection and a
solid-color alternative.

## Puzzle collections

Starter collection candidate:

- Open Sudoku 5.1.1
- Basic: 50
- Intermediate: 50
- Advanced: 50
- Master: 50

Classic collection candidate:

- Open Sudoku 3.9.2
- Easy: 30
- Medium: 30
- Hard: 30

Independent audit:

- Total candidates: 290
- Unique solutions: 290
- Exact duplicates: 0
- Invalid puzzles: 0

Retain upstream difficulty labels.

Candidate data remains outside distributable
assets until redistribution review is complete.

## Input mapping

Provisional:

- D-pad: select cell
- 1-9: enter value or toggle pencil mark
- 0: clear selected cell
- Center: toggle pencil-mark mode
- Upper left: undo
- Upper right: game menu
- Asterisk: undo, if available
- Hash: redo, if available
- F1/F2: preserve system behavior

All mappings require physical device validation.

## Persistence

Use versioned local storage.

Preserve:

- Puzzle identity
- Original clues
- Player values
- Pencil marks
- Selected cell
- Input mode
- Elapsed playing time
- Undo and redo history
- Background identity
- Settings
- Completion statistics

Use atomic writes and recoverable save handling.

No account, network service, advertising or
analytics shall be required.

## Testing

Host-side engine tests shall run without Sailfish SDK.

The independent Python solver provides a reference
for the validated puzzle fixtures.

Test malformed puzzles, contradictory clues,
multiple solutions, completed boards, solver reuse,
fixed-clue protection and undo/redo behavior.

Device acceptance shall include keypad navigation,
readability, suspend/resume and RPM installation.

## Licensing

Proposed application license: GPL-3.0-or-later.

Preserve applicable upstream copyright notices,
license texts and modification attribution.

Review puzzle provenance and image licensing before
public distribution.

Publish corresponding source with distributed
application binaries.
