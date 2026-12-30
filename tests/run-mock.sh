#!/usr/bin/env bash
# Synthetic logic tests; does not compile against the real Windows/VISE SDK.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
# test.cpp: the mod itself. trunk_duffel.cpp: the empty duffel in the trunk.
# playstation_pad.cpp: DualSense and DualShock 4 reports.
# settings_menu.cpp: the CarryAll page in VISE Menu.
for name in test trunk_duffel playstation_pad settings_menu; do
    mkdir "$tmp/$name"
    "${CXX:-g++}" -std=c++20 -Wall -Wextra -Wpedantic -Werror \
        -I "$root/tests/mock" -I "$root/src" \
        "$root/tests/mock/$name.cpp" -o "$tmp/$name/run"
    (cd "$tmp/$name" && ./run)
done

# Two long guns per bag and the weapon wheel, both on by default. Built with the wheel probe.
mkdir "$tmp/two_guns"
"${CXX:-g++}" -std=c++20 -Wall -Wextra -Wpedantic -Werror \
    -I "$root/tests/mock" -I "$root/src" \
    "$root/tests/mock/two_guns.cpp" -o "$tmp/two_guns/run"
(cd "$tmp/two_guns" && ./run)
