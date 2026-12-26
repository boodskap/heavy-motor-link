#!/bin/sh
# Checks that need no hardware. Needs g++.
# The example program for the PLC has its own test: tests/plant/run.sh
# The radio messages and orders are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
src=firmware/heavy_motor_link
g++ -std=c++17 -Wall -Wextra -I$src tests/test_motor_logic.cpp -o "$out/logic"
"$out/logic"
# The sketch itself, with a pretend plant and stand-ins for the board and the radio code
cp $src/heavy_motor_link.ino $src/motor_logic.h $src/panel.h $src/config.h $src/sensor_link.h $src/order_link.h \
  tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++17 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
