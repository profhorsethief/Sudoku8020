# SPDX-License-Identifier: GPL-3.0-or-later
# Package the independently built and verified ARM64 executable without stripping.
%global debug_package %{nil}
%global _build_id_links none
%global __os_install_post %{nil}
%global _binary_payload w9.gzdio

Name: harbour-sudoku8020
Version: 0.8.0
Release: 2
Summary: Keypad Sudoku with photographic backgrounds
License: GPL-3.0-or-later AND CC-BY-4.0 AND CC-BY-SA-2.0 AND CC-BY-SA-3.0
Group: Amusements/Games
Source0: payload.tar.gz
ExclusiveArch: aarch64
Requires: %{qtquick_runtime}
Requires: %{wayland_runtime}

%description
Offline Sudoku for the Callback 8020. Includes 290 puzzles at four
difficulty levels, pencil marks, hints, undo and redo, automatic saving,
completion records and 41 selectable photographic backgrounds.
Software is GPL-3.0-or-later; photographs retain their documented licenses.

%prep
:

%build
:

%install
mkdir -p "%{buildroot}"
tar -xzf "%{SOURCE0}" -C "%{buildroot}"

%files
%defattr(-,root,root,-)
/usr/bin/harbour-sudoku8020
/usr/share/applications/harbour-sudoku8020.desktop
/usr/share/icons/hicolor/86x86/apps/harbour-sudoku8020.png
/usr/share/icons/hicolor/108x108/apps/harbour-sudoku8020.png
/usr/share/icons/hicolor/128x128/apps/harbour-sudoku8020.png
/usr/share/icons/hicolor/172x172/apps/harbour-sudoku8020.png
/usr/share/harbour-sudoku8020
