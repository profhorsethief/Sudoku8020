#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Run in the Sailfish Platform SDK, after tools/build-arm64.sh.
# Package the actual independently built executable, not a second build.
set -euo pipefail
umask 022

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
. /etc/os-release
test "$ID" = sailfishos
TARGET=SailfishOS-5.1.0.11-aarch64
PKG=harbour-sudoku8020
VERSION="$(cat VERSION)"
test "$VERSION" = 0.8.0
GUI="$ROOT/build-host/arm64-gui/sudoku8020"
file "$GUI" | grep -qi 'ARM aarch64'
OUT="$ROOT/build-host/rpm-release-final"
RPM="$PKG-$VERSION-2.aarch64.rpm"
mkdir -p "$OUT"
test ! -e "$OUT/$RPM"
test ! -e "$OUT/$RPM.sha256"
WORK="$(mktemp -d "$ROOT/build-host/phase8-rpmbuild.XXXXXXXX")"
echo "RPM build and verification workspace: $WORK"

TOP="$WORK/rpmbuild"
ROOTFS="$WORK/rootfs"
CHECK="$WORK/extracted"
mkdir -p "$TOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS} "$ROOTFS" "$CHECK"
install -Dm755 "$GUI" "$ROOTFS/usr/bin/$PKG"
install -Dm644 "$ROOT/rpm/$PKG.desktop" "$ROOTFS/usr/share/applications/$PKG.desktop"
for SIZE in 86x86 108x108 128x128 172x172; do
    install -Dm644 "$ROOT/assets/icons/$SIZE/$PKG.png" \
        "$ROOTFS/usr/share/icons/hicolor/$SIZE/apps/$PKG.png"
done
DOC="$ROOTFS/usr/share/$PKG"
mkdir -p "$DOC"
for F in LICENSE VERSION; do
    install -m644 "$ROOT/$F" "$DOC/$F"
done
install -m644 "$ROOT/assets/backgrounds/CREDITS.md" "$DOC/PHOTOGRAPH-CREDITS.md"
install -m644 "$ROOT/assets/backgrounds/manifest.json" "$DOC/photograph-manifest.json"
install -m644 "$ROOT/assets/puzzles/CREDITS.md" "$DOC/PUZZLE-CREDITS.md"
install -m644 "$ROOT/assets/icons/CREDITS.md" "$DOC/ICON-CREDITS.md"
install -m644 "$ROOT/docs/UPSTREAM.md" "$DOC/UPSTREAM.md"
install -m644 "$ROOT/docs/DISTRIBUTION.md" "$DOC/DISTRIBUTION.md"
install -m644 "$ROOT/docs/INSTALLATION.md" "$DOC/INSTALLATION.md"

# A build may contain private history and logs; the RPM is allowlisted.
cmp "$GUI" "$ROOTFS/usr/bin/$PKG"
(cd "$ROOTFS"; find . -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) > "$WORK/PAYLOAD.SHA256"
tar -czf "$TOP/SOURCES/payload.tar.gz" -C "$ROOTFS" .
cp "$ROOT/rpm/$PKG.spec" "$TOP/SPECS/$PKG.spec"

cd "$WORK"
mb2 -t "$TARGET" build-init
echo "=== DISCOVER TARGET RUNTIME DEPENDENCIES AND BUILD RPM ==="
mb2 -t "$TARGET" build-shell sh -eu -c '
    TOP="$1"
    PKG="$2"
    QMAKE=""
    for C in qmake qmake-qt5; do
        if command -v "$C" >/dev/null 2>&1; then QMAKE="$C"; break; fi
    done
    QMLDIR=""
    PLUGIN=""
    if [ -n "$QMAKE" ]; then
        QMLROOT="$("$QMAKE" -query QT_INSTALL_QML)"
        PLUGINROOT="$("$QMAKE" -query QT_INSTALL_PLUGINS)"
        if [ -f "$QMLROOT/QtQuick.2/qmldir" ]; then QMLDIR="$QMLROOT/QtQuick.2/qmldir"; fi
        for F in libqwayland-egl.so libqwayland-generic.so libqwayland.so; do
            if [ -f "$PLUGINROOT/platforms/$F" ]; then PLUGIN="$PLUGINROOT/platforms/$F"; break; fi
        done
    fi
    if [ -z "$QMLDIR" ]; then
        QMLDIR="$(find /usr/lib /usr/lib64 -path "*/QtQuick.2/qmldir" -print 2>/dev/null | head -n1)"
    fi
    if [ -z "$PLUGIN" ]; then
        PLUGIN="$(find /usr/lib /usr/lib64 -path "*/platforms/libqwayland-egl.so" -print 2>/dev/null | head -n1)"
    fi
    test -n "$QMLDIR" && test -f "$QMLDIR" || { echo "QtQuick.2 module not installed in SDK target"; exit 1; }
    QTQUICK="$(rpm -qf --qf "%{NAME}\\n" "$QMLDIR" | sort -u)"
    if [ -n "$PLUGIN" ]; then
        WAYLAND="$(rpm -qf --qf "%{NAME}\\n" "$PLUGIN" | sort -u)"
    else
        WAYLAND="$(rpm -q --qf "%{NAME}\\n" qt5-qtwayland)"
    fi
    printf "%s\\n" "$QTQUICK" "$WAYLAND" | grep -Eq "^[a-zA-Z0-9][a-zA-Z0-9.+_-]*$"
    test "$(printf "%s\\n" "$QTQUICK" "$WAYLAND" | grep -Ec "^[a-zA-Z0-9][a-zA-Z0-9.+_-]*$")" = 2
    printf "QML runtime: %s (%s)\\nWayland runtime: %s\\n" "$QTQUICK" "$QMLDIR" "$WAYLAND"
    rpmbuild --target aarch64 \
        --define "_topdir $TOP" \
        --define "qtquick_runtime $QTQUICK" \
        --define "wayland_runtime $WAYLAND" \
        -bb "$TOP/SPECS/$PKG.spec"
' sh "$TOP" "$PKG"
BUILT="$TOP/RPMS/aarch64/$RPM"
test -s "$BUILT"

echo "=== VERIFY RPM METADATA AND EXTRACTED PAYLOAD ==="
test "$(rpm -qp --qf '%{NAME} %{VERSION} %{RELEASE} %{ARCH}' "$BUILT")" = "$PKG $VERSION 2 aarch64"
rpm -qpi "$BUILT"
rpm -qpR "$BUILT"
rpm -qpl "$BUILT"
test -z "$(rpm -qp --scripts "$BUILT")"

(cd "$CHECK"; rpm2cpio "$BUILT" | cpio -idm --quiet --no-absolute-filenames)
(
    cd "$CHECK"
    sha256sum -c "$WORK/PAYLOAD.SHA256"
    find . -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > "$WORK/EXTRACTED.SHA256"
    cmp "$WORK/PAYLOAD.SHA256" "$WORK/EXTRACTED.SHA256"
    test -z "$(find . -type l -print -quit)"
    test -x "usr/bin/$PKG"
)
cmp "$GUI" "$CHECK/usr/bin/$PKG"
file "$CHECK/usr/bin/$PKG" | grep -qi 'ARM aarch64'
echo "Complete extracted RPM payload and exact accepted executable: PASS"
install -m644 "$BUILT" "$OUT/$RPM"
(cd "$OUT"; sha256sum "$RPM" > "$RPM.sha256"; sha256sum -c "$RPM.sha256")
cp "$WORK/PAYLOAD.SHA256" "$OUT/PAYLOAD.SHA256"
echo "=== LOCAL RELEASE-CANDIDATE RPM COMPLETE ==="
ls -lh "$OUT/$RPM"
echo "$OUT/$RPM"
echo "Not installed, signed, or submitted to CallRack."
