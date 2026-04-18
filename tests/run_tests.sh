#!/bin/bash

# run_tests.sh - Lumen Integration Test Runner

# Ensure the lumen binary exists
LUMEN_BIN="./build/lumen"
if [ ! -f "$LUMEN_BIN" ]; then
    echo "Error: lumen binary not found at $LUMEN_BIN. Building..."
    mkdir -p build && cd build && cmake .. && make -j$(nproc) && cd ..
fi

TEST_DIR="tests/engine"
PASSED=0
FAILED=0

echo "Running Lumen Integration Tests..."
echo "---------------------------------"

for test_file in "$TEST_DIR"/*.lm; do
    echo -n "Running $(basename "$test_file")... "
    
    # Run the test and capture output
    output=$("$LUMEN_BIN" run "$test_file" 2>&1)
    exit_code=$?
    
    if [ $exit_code -eq 0 ]; then
        echo "PASSED"
        PASSED=$((PASSED + 1))
    else
        echo "FAILED"
        echo "Output:"
        echo "$output"
        FAILED=$((FAILED + 1))
    fi
done

echo "---------------------------------"
echo "Test Summary:"
echo "  Passed: $PASSED"
echo "  Failed: $FAILED"

if [ $FAILED -eq 0 ]; then
    echo "ALL TESTS PASSED!"
    exit 0
else
    echo "SOME TESTS FAILED."
    exit 1
fi
