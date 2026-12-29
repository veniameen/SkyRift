#!/bin/bash
# C++20 standalone combat and effect checks. No editor or GPU required.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 -B Tools/evidence.py
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
xcrun clang++ -std=c++20 -Wall -Wshadow -Werror -O2 -I Source/SkyRift/Private -I Tools Tools/ue/jobs/vfx/review/stage_test.cpp -o "$out/stage_test"
"$out/stage_test"
