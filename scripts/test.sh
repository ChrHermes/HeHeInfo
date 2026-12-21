#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p .build
deps=firmware/.pio/libdeps/e32r40t-demo
c++ -std=c++14 -Wall -Wextra -Ifirmware/test/host -Ifirmware/include \
  -I"$deps/ArduinoJson/src" -I"$deps/TFT_eSPI" firmware/test/test.cpp firmware/src/ui.cpp -o .build/tests
.build/tests

python3 scripts/test_wifi_env.py
