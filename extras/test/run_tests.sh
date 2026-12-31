#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/../.."
g++ -Wall -Wextra -Wpedantic -std=gnu++11 -I src extras/test/test_cyclecounter.cpp -o /tmp/cc_test && /tmp/cc_test
