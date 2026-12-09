#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HOST="$ROOT/host_tests"
BUILD="$HOST/build"

CC="${CC:-gcc}"
PYTHON="${PYTHON:-python}"

mkdir -p "$BUILD"

CFLAGS=(-std=c11 -Wall -Wextra -Werror -pedantic)

echo "========================================"
echo " STM32 RTOS MONITORING - HOST TESTS"
echo "========================================"

echo
echo "[1/4] Extracting production functions"

"$PYTHON" "$HOST/scripts/extract_production.py"

echo
echo "[2/4] Running core unit tests"

for TEST in \
    test_core_logic \
    test_recovery_policy \
    test_sample_freshness \
    test_uart_format
do
    echo
    echo "Running $TEST"

    "$CC" "${CFLAGS[@]}" \
        -I"$ROOT/Core/Inc" \
        "$ROOT/tests/$TEST.c" \
        "$ROOT/Core/Src/monitor_logic.c" \
        -o "$BUILD/$TEST.exe"

    "$BUILD/$TEST.exe"
done

echo
echo "[3/4] Running recovery integration tests"

"$CC" "${CFLAGS[@]}" \
    -I"$HOST/mocks" \
    -I"$BUILD" \
    "$HOST/tests/test_recovery_integration.c" \
    "$HOST/mocks/mock_hal.c" \
    "$HOST/mocks/mock_rtos.c" \
    -o "$BUILD/test_recovery_integration.exe"

"$BUILD/test_recovery_integration.exe"

echo
echo "[4/4] Running fault injection tests"

"$CC" "${CFLAGS[@]}" \
    -I"$HOST/mocks" \
    -I"$BUILD" \
    "$HOST/tests/test_fault_injection.c" \
    "$HOST/mocks/mock_hal.c" \
    "$HOST/mocks/mock_rtos.c" \
    -o "$BUILD/test_fault_injection.exe"

"$BUILD/test_fault_injection.exe"

echo
echo "========================================"
echo " ALL HOST TEST SUITES PASSED"
echo "========================================"