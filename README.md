# Sudoku8020

**Made for the 8020 community . . . because brains need exercise, too!**

Sudoku8020 is an offline, physical-keypad Sudoku game for the Callback 8020
running Sailfish OS. It is a native C++ and Qt Quick adaptation with the
Open Sudoku project acknowledged in the upstream and puzzle credits.

## Features

- 290 puzzles: 80 easy, 80 medium, 80 hard and 50 expert.
- Pencil marks, hints, validation, undo/redo, and automatic session saving.
- Persistent completion records, including hint-free personal bests.
- 41 offline photographic backgrounds, a thumbnail gallery, random or
  fixed selection, and adjustable board opacity.
- Physical directional and numeric keys, with no touchscreen required.

## Installation

The tested aarch64 release is `harbour-sudoku8020-0.8.0-2.aarch64.rpm`.
Use the device's supported local RPM installation or update facility.
See [installation and build instructions](docs/INSTALLATION.md).
Back up game data before updating and close the application.

The package was tested on Callback 8020, Sailfish OS 5.3.0.22, using the
Sailfish Platform SDK 5.1.0.11 aarch64 target. It is unsigned. Do not disable
dependency checking or bypass device security.

## Building

The full native source, Qt resources, prepared assets, test sources and
packaging scripts are included. Use the Sailfish Platform SDK with the
`SailfishOS-5.1.0.11-aarch64` target installed. From the source directory:

    ./tools/build-arm64.sh
    bash tools/package-rpm.sh

Host engine tests can be compiled using CMake and a C++17 compiler:

    cmake -S . -B build-host
    cmake --build build-host
    ctest --test-dir build-host --output-on-failure

The two library-wide regression tests additionally require the generated
`solver-regression.tsv` fixture in the build directory before configuring
CMake. The fixture preparation and audit tools are supplied in `tools/`.
See [upstream provenance](docs/UPSTREAM.md) for exact original puzzle-source
revisions. The included puzzle catalog is already prepared for the game; no
downloads are needed to build the application.

## License and acknowledgments

Software: GPL-3.0-or-later. See [LICENSE](LICENSE) and
[upstream provenance](docs/UPSTREAM.md). The existing puzzle collection is
documented in [puzzle credits](assets/puzzles/CREDITS.md); the Starter data
is in the GPL-licensed upstream repository but lacks its own separate
license notice.

The 39 personal prepared photographs are by Matthew Luckett, CC BY 4.0.
The two other photographs are by Daniel Case and Jim Champion, under their
respective CC BY-SA licenses. See the [photograph credits](assets/backgrounds/CREDITS.md)
and [manifest](assets/backgrounds/manifest.json) for exact terms and changes.
The original full-resolution personal photographs are not included.

See [release notes](docs/RELEASE-v0.8.0.md) and
[distribution notes](docs/DISTRIBUTION.md) for further details.

CallRack inclusion is a separate community review process.
