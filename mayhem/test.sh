#!/usr/bin/env bash
#
# mayhem/test.sh — RUN Play!'s functional checks (built by mayhem/build.sh with normal flags):
#   1. the test suites upstream CI runs with `ctest -C Release` (CMakeLists.txt BUILD_TESTS), each
#      a binary whose failed TEST_VERIFY/CHECK crashes, aborts or throws:
#        GsAreaTest     (GS cached-area / sprite-region / transfer invalidation),
#        McServTest     (memory-card server directory listings, tools/McServTest/tests/*.xml),
#        SpuTest        (SPU key on/off, sweep, repeat, IRQ),
#        VuTest         (VU assembler + interpreter/JIT results and flags),
#        FrameworkTests (Framework's bit/BMP/signal/string/XML utilities).
#      AutoTest is not run: upstream registers no ctest for it, and it needs a directory of compiled
#      PS2 test ELFs (its argv) that the repo does not ship.
#   2. known-answer extraction with upstream's NamcoSys147NANDTools CLI over a committed NAND image
#      (mayhem/tests/fixtures/sys147.nand): its log lines and the extracted files' bytes must match
#      mayhem/tests/fixtures/expected/ exactly.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

BUILD="$SRC/mayhem/build/tests"
GSAREA="$BUILD/GsAreaTest/GsAreaTest"
MCSERV="$BUILD/McServTest/McServTest"
SPU="$BUILD/SpuTest/SpuTest"
VU="$BUILD/VuTest/VuTest"
FWTESTS="$BUILD/FrameworkTests/FrameworkTests"
NANDTOOL="$BUILD/NamcoSys147NANDTools/NamcoSys147NANDTools"
FIX="$SRC/mayhem/tests/fixtures"
for b in "$GSAREA" "$MCSERV" "$SPU" "$VU" "$FWTESTS" "$NANDTOOL"; do
  [ -x "$b" ] || { echo "missing test binary $b (run mayhem/build.sh)" >&2; emit_ctrf "play-functional" 0 1 0; exit 1; }
done

passed=0; failed=0
check() { if "$@"; then passed=$((passed+1)); echo "PASS: $DESC"; else failed=$((failed+1)); echo "FAIL: $DESC"; fi; }

work="$(mktemp -d "${TMPDIR:-/tmp}/play-test.XXXXXX")"
trap 'rm -rf "$work"' EXIT

DESC="GsAreaTest suite"; check "$GSAREA"
DESC="SpuTest suite"; check "$SPU"
DESC="VuTest suite"; check "$VU"
DESC="FrameworkTests suite"; check "$FWTESTS"
# McServTest reads ./tests/*.xml and recreates ./memorycard in its cwd (ctest runs it in
# tools/McServTest); run it in a scratch copy so the source tree stays untouched.
mkdir -p "$work/mcserv" && cp -r "$SRC/tools/McServTest/tests" "$work/mcserv/tests"
DESC="McServTest suite"; check bash -c 'cd "$1" && exec "$2"' _ "$work/mcserv" "$MCSERV"
"$NANDTOOL" "$FIX/sys147.nand" 0 "$work/out" > "$work/log" 2>&1
printf 'Extracting HELLO.TXT.\nExtracting BOOT.BIN.\n' > "$work/expected.log"
DESC="NAND tool log lists the two entries"; check diff -u "$work/expected.log" "$work/log"
for f in HELLO.TXT BOOT.BIN; do
  DESC="NAND tool extracts $f byte-exact"; check cmp "$FIX/expected/$f" "$work/out/$f"
done
DESC="NAND tool extracts nothing else"; check test "$(ls "$work/out" 2>/dev/null | wc -l)" -eq 2

emit_ctrf "play-functional" "$passed" "$failed" 0
