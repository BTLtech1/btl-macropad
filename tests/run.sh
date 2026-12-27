#!/usr/bin/env bash
# Builds and runs the PC unit tests (toy physics, settings, actions, Improv, WebSocket).
# Needs g++ and ArduinoJson v7 (pass its src folder as $1, default ~/Arduino/libraries/ArduinoJson/src).
set -e
cd "$(dirname "$0")"
AJ="${1:-$HOME/Arduino/libraries/ArduinoJson/src}"
for t in test_logic test_toy test_config test_improv test_ws test_fw test_modes test_dual test_music test_starters test_selfplay; do
  g++ -std=c++17 -O1 -Wall -fsanitize=address,undefined -isystem "$AJ" -Wno-maybe-uninitialized -o "$t.out" "$t.cpp"
  ./"$t.out"
done
echo "ALL TESTS PASSED"
