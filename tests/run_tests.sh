#!/usr/bin/env bash
set -euo pipefail

mkdir -p tests/build
CFLAGS="-std=c11 -Wall -Wextra -Dmain=ecu_main"

echo "=== Running ABS Fail-Safe Tests ==="
gcc $CFLAGS -Itests/mocks tests/test_abs.c tests/mocks/mock_hal.c ABS/Core/Src/main.c -o tests/build/test_abs
./tests/build/test_abs

echo "=== Running EPS Fail-Safe Tests ==="
gcc $CFLAGS -Itests/mocks tests/test_eps.c tests/mocks/mock_hal.c EPS/Core/Src/main.c -o tests/build/test_eps
./tests/build/test_eps

echo "=== Running Airbag Fail-Safe Tests ==="
gcc $CFLAGS -Itests/mocks tests/test_airbag.c tests/mocks/mock_hal.c Airbag/Core/Src/main.c -lm -o tests/build/test_airbag
./tests/build/test_airbag
