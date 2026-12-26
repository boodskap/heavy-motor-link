#!/bin/sh
# Runs the plant's example program (plant/heavy_motor_link.st) on a computer, joined to the unit's own
# rules in motor_logic.h. Needs g++ and iec2c of MATIEC, https://github.com/beremiz/matiec
#   MATIEC=/path/to/matiec tests/plant/run.sh
set -e
cd "$(dirname "$0")/../.."
: "${MATIEC:?set MATIEC to the folder of MATIEC, where iec2c was built}"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
cat plant/heavy_motor_link.st tests/plant/main.st > "$out/all.st"
"$MATIEC/iec2c" -I "$MATIEC/lib" -T "$out" "$out/all.st" > /dev/null
cp tests/plant/test_plant.cpp firmware/heavy_motor_link/motor_logic.h "$out"
g++ -std=gnu++17 -w -I"$out" -I"$MATIEC/lib/C" "$out/test_plant.cpp" -o "$out/test"
"$out/test"
