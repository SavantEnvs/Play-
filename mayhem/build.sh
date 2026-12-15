#!/usr/bin/env bash
#
# mayhem/build.sh — build Play!'s fuzz harnesses and the functional-test binaries.
#
# 1) mayhem/CMakeLists.txt pulls in upstream's own PlayCore static library (Source/, plus the vendored
#    Framework / CodeGen / libchdr / zlib / zstd / bzip2 it links) and builds every
#    mayhem/harnesses/fuzz_*.cpp twice: as a libFuzzer binary and as a -standalone reproducer.
#    The whole library is compiled with $SANITIZER_FLAGS + coverage instrumentation + DWARF 3.
#    Build type is CMake's `None` with an explicit -O2: upstream's Release adds -DNDEBUG (and Debug adds
#    -D_DEBUG, which turns on Play!'s logging), so neither is used and upstream's assert()s stay live in
#    every fuzzed parser (an empty build type would be forced back to Release by Header.cmake).
# 2) The test build (normal flags, no sanitizers, upstream CI's Release): the four ctest suites
#    upstream CI runs (GsAreaTest, McServTest, SpuTest, VuTest, plus Framework's FrameworkTests) and the
#    NamcoSys147NANDTools CLI that mayhem/test.sh drives.
#
# Everything is vendored in git submodules (checked out by CI), so the build needs no network.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

if [ ! -d deps/Framework/include ] || [ ! -d deps/CodeGen/include ] || [ ! -f deps/libchdr/CMakeLists.txt ] || [ ! -f deps/Dependencies/cmake-modules/Header.cmake ]; then
	echo "build.sh: git submodules are missing (check out with submodules: recursive)" >&2
	exit 1
fi

# The build tree lives under mayhem/build/ (gitignored by upstream's 'build' pattern).
OUT="$SRC/mayhem/build"
mkdir -p "$OUT"

# 1) Sanitized + coverage-instrumented fuzz build.
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
# LeakSanitizer off at build time (SPEC §6.2 item 15): linked into every fuzz and -standalone binary.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
# UBSan's `alignment` check is relaxed (the rest of UBSan and all of ASan stay on and halting): Play!'s
# parsers overlay packed on-disk structs on byte buffers at whatever offset the file says (e.g. the
# PFS directory walk), which is benign on x86-64 and would otherwise end every run at the first odd
# offset. Only when sanitizers are on at all, so an empty SANITIZER_FLAGS still builds plain.
UBSAN_RELAX=""
# libchdr only (the vendored CHD reader, deps/libchdr): UBSan's `shift-base` is relaxed too. Its
# get_bigendian_uint32_t() does `base[0] << 24` on a uint8_t promoted to int, which UBSan reports for
# every CHD header or map field whose top byte is >= 0x80; the result is the intended uint32 on every
# compiler Play! ships with, and halting there kept the chd target from ever getting past the header.
# Applied to the chdr-static target alone (mayhem/CMakeLists.txt); Play!'s own code keeps the check.
CHDR_UBSAN_RELAX=""
case "$SANITIZER_FLAGS" in *undefined*) UBSAN_RELAX="-fno-sanitize=alignment" ; CHDR_UBSAN_RELAX="-fno-sanitize=shift-base" ;; esac
FUZZ_FLAGS="-O2 $SANITIZER_FLAGS $UBSAN_RELAX -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake -S mayhem -B "$OUT/fuzz" -G Ninja \
	-DCMAKE_BUILD_TYPE=None \
	-DCMAKE_C_FLAGS="$FUZZ_FLAGS" \
	-DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
	-DCMAKE_EXE_LINKER_FLAGS="$SANITIZER_FLAGS" \
	-DFUZZ_ENGINE="$LIB_FUZZING_ENGINE" \
	-DSTANDALONE_MAIN_OBJ="$OUT/standalone_main.o" \
	-DLSAN_OFF_OBJ="$OUT/lsan_off.o" \
	-DCHDR_EXTRA_FLAGS="$CHDR_UBSAN_RELAX" \
	-DENABLE_AMAZON_S3=OFF
cmake --build "$OUT/fuzz" -j"$MAYHEM_JOBS"
for f in "$OUT"/fuzz/fuzz_*; do
	if [ -f "$f" ] && [ -x "$f" ]; then cp -f "$f" "$SRC/"; fi
done

# 2) Functional-test build with the project's normal flags.
cmake -S mayhem/tests -B "$OUT/tests" -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
	-DENABLE_AMAZON_S3=OFF
cmake --build "$OUT/tests" -j"$MAYHEM_JOBS" --target GsAreaTest McServTest SpuTest VuTest FrameworkTests NamcoSys147NANDTools
