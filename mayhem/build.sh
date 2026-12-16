#!/usr/bin/env bash
# mayhem/build.sh — builds the DigitalDoorKey fuzz harnesses (sanitized) and upstream's host test
# suite (normal flags). Dependencies come from /opt/toolchains/deps (see mayhem/Dockerfile), so this
# runs offline and is re-runnable on an already-built tree.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "$SRC"

# 1+2) Project library + harnesses, all with the sanitizers and DWARF 3. Build dirs match the
#      upstream .gitignore pattern `build-*/`, so `git clean -ffdX` removes them.
# SanCov for the library and harnesses: -fsanitize=fuzzer only instruments the TU it compiles, so
# the project sources get the no-link form (dropped when LIB_FUZZING_ENGINE is not libFuzzer).
FUZZ_NO_LINK=""
case "$LIB_FUZZING_ENGINE" in *-fsanitize=fuzzer*) FUZZ_NO_LINK="-fsanitize=fuzzer-no-link" ;; esac
cmake -S mayhem -B mayhem/build-fuzz -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDDK_FUZZ=ON \
    -DCMAKE_C_FLAGS="$SANITIZER_FLAGS $FUZZ_NO_LINK $DEBUG_FLAGS -O1" \
    -DCMAKE_CXX_FLAGS="$SANITIZER_FLAGS $FUZZ_NO_LINK $DEBUG_FLAGS -O1" \
    -DFUZZ_NO_LINK="$FUZZ_NO_LINK" \
    -DLSAN_OFF_SRC="$SRC/mayhem/lsan_off.cc" \
    -DCMAKE_C_FLAGS_DEBUG="" -DCMAKE_CXX_FLAGS_DEBUG="" \
    -DLIB_FUZZING_ENGINE="$LIB_FUZZING_ENGINE" \
    -DSTANDALONE_FUZZ_MAIN="${STANDALONE_FUZZ_MAIN:-}"
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS"
for h in fuzz_homekey_nfc fuzz_aliro_nfc fuzz_aliro_ble fuzz_hk_homekit fuzz_cose_sign1 fuzz_ndef fuzz_dns_server fuzz_pn532 fuzz_config; do
    install -m 755 "mayhem/build-fuzz/$h" "/mayhem/$h"
    [ -z "${STANDALONE_FUZZ_MAIN:-}" ] || install -m 755 "mayhem/build-fuzz/$h-standalone" "/mayhem/$h-standalone"
done

# 3) Upstream's host test suite (components/DigitalDoorKey/tests) with normal flags.
cmake -S mayhem -B mayhem/build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DDDK_TESTS=ON \
    -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="-O2" -DCMAKE_CXX_FLAGS_RELEASE="-O2"   # no -DNDEBUG: the plain tests assert()
cmake --build mayhem/build-tests -j"$MAYHEM_JOBS"
