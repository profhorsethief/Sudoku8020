# Sudoku8020 0.8.0 installation and build

Release package candidate: harbour-sudoku8020-0.8.0-2, ARM64 (aarch64).
Built against SailfishOS-5.1.0.11-aarch64 for the Callback 8020.
Install the tested RPM using the device's supported local-package
installation facility. Development testing uses `devel-su rpm -ivh FILE.rpm`;
this checks dependencies and must never use --nodeps or --force.

The launcher requests no optional Sailjail permissions. User data resides
in the application-specific storage directory selected by Qt,
normally ~/.local/share/org.sudoku8020/Sudoku8020/.
Do not delete that directory to upgrade the RPM. A private development
save at ~/.local/share/sudoku8020/session-v1.json is not automatically
moved or overwritten. The first public package is a separate installation.

Build the ARM64 application inside the Sailfish Platform SDK:

    ./tools/build-arm64.sh
    bash tools/package-rpm.sh

The latter stages an allowlisted RPM payload, packages the actual
ARM64 executable without a second build, discovers QML and Wayland
runtime dependencies in the SDK target, and independently extracts and
checks the RPM. The resulting file is in build-host/rpm-release-final/.
The software source is GPL-3.0-or-later. Photographs retain their
individual licenses. See LICENSE, docs/DISTRIBUTION.md, docs/UPSTREAM.md
and the asset credit files.

Publication must make the exact corresponding source and build scripts
available alongside the binary, with clear retrieval instructions.
The launcher includes X-CallRack-Version=0.8.0 for CallRack update detection.
For an existing installation, use the supported update facility or
`devel-su rpm -Uvh FILE.rpm` after closing the application.
CallRack developer instructions: https://github.com/72ka/CallRack#developers--add-your-app
This document does not claim acceptance by CallRack.
