#!/usr/bin/env bash
# Synthetic logic tests; does not compile against the real Windows/VISE SDK.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
# test.cpp: the mod itself. trunk_duffel.cpp: the empty duffel in the trunk.
for name in test trunk_duffel; do
    mkdir "$tmp/$name"
    "${CXX:-g++}" -std=c++20 -Wall -Wextra -Wpedantic -Werror \
        -I "$root/tests/mock" -I "$root/src" \
        "$root/tests/mock/$name.cpp" -o "$tmp/$name/run"
    (cd "$tmp/$name" && ./run)
done
