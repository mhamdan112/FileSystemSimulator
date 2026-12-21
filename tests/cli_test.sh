#!/bin/bash
# Runs the text menu with a fixed input and compares with the expected output.
cd "$(dirname "$0")/.."

./fs_sim < tests/cli_input.txt > /tmp/cli_actual.txt

if diff -q tests/cli_expected.txt /tmp/cli_actual.txt > /dev/null; then
    echo "CLI test passed."
else
    echo "CLI test FAILED. Differences:"
    diff tests/cli_expected.txt /tmp/cli_actual.txt
    exit 1
fi
