#!/bin/sh
# Builds and runs every offline test. Usage: sh Tests/run_all.sh   (from the project folder)
set -e
cd "$(dirname "$0")"
INC="-I../Source -I../Source/DSP"
CXX="${CXX:-g++} -std=c++17 -O2 -Wall $INC"
for t in filter_test dist_test fx_test stress_test performer_test midi_test arp_test pattern_tools_test mod_test lowcut_test performer_fuzz_test v4_test; do
  echo "=== $t"; $CXX $t.cpp -o /tmp/$t.bin && (cd /tmp && ./$t.bin | tail -4)
done
echo "=== presets (audit of all 120 factory sounds)"; $CXX preset_calibrate.cpp ../Source/Presets.cpp -o /tmp/pc.bin && /tmp/pc.bin > /dev/null
echo "=== randomizer"; $CXX random_test.cpp -o /tmp/rt.bin && /tmp/rt.bin
echo "ALL TESTS PASSED"
