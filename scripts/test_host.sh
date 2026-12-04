#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
compiler=${CXX:-c++}
output=build/host
mkdir -p "$output/objects"
python3 tests/fixtures/generate_epubs.py "$output/fixtures"

set -- -std=c++17 -O1 -g -Wall -Wextra -DPUGIXML_NO_XPATH -Iinclude -Ivendor/pugixml -Ivendor/stb
if [ "${SANITIZE:-0}" = 1 ]; then
    set -- "$@" -fsanitize=address,undefined
fi

for source in source/core/filesystem/filesystem.cpp source/reader/*.cpp source/epub/*.cpp \
    source/library/*.cpp vendor/pugixml/pugixml.cpp; do
    object=$(basename "$source" .cpp).o
    "$compiler" "$@" -c "$source" -o "$output/objects/$object"
done

for test in filesystem epub reader library; do
    "$compiler" "$@" "tests/unit/${test}_test.cpp" "$output"/objects/*.o \
        -lminizip -lz -o "$output/$test-test"
    "$output/$test-test" "$output/fixtures"
done
