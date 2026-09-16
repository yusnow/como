#!/bin/bash
#
# COMO Regression Test Tool
#
# Build and run all gtest binaries under the out directory, keep a log for
# each test and print a summary report at the end.
#
# Usage:
#   ./runAllTests.sh [-t target] [-j jobs] [-f filter] [-o logdir] [-T timeout] [-s] [-q] [-h]
#
# Examples:
#   ./runAllTests.sh                          # full regression (default como_linux_x64)
#   ./runAllTests.sh -t como_linux_aarch64    # build for the given target
#   ./runAllTests.sh -f TreeMap               # only run tests matching the pattern
#   ./runAllTests.sh -s -f util               # skip build, run util tests only
#   ./runAllTests.sh -x rpc                   # run everything except the rpc tests
#

set -u

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
COMO_ROOT=$(cd "${SCRIPT_DIR}/.." && pwd)

TARGET="como_linux_x64"
JOBS=$(nproc 2>/dev/null || echo 4)
FILTER=""
EXCLUDE=""
LOG_ROOT=""
TIMEOUT=900
# How long a daemon under a "service" directory is kept alive before it is
# asked to stop, so that a regression run does not wait on it forever.
DAEMON_RUN_FOR=5
DO_BUILD=1
QUIET=0

usage() {
    cat <<EOF
COMO Regression Test Tool

Usage: $0 [options]
  -t <target>   Build target, default: ${TARGET}
                (como_linux_x64 / como_linux_aarch64 / como_linux_riscv64 /
                 como_linux_x32 / como_linux_aarch32 / como_linux_riscv32 /
                 como_android_aarch64 / como_openEuler_aarch64 / como_openEuler_riscv)
  -j <jobs>     Parallel build jobs, default: number of CPUs
  -f <filter>   Only run tests whose name/path matches this regex
  -x <regex>    Skip tests whose name/path matches this regex (e.g. rpc)
  -o <logdir>   Log directory, default: \${OUT_PATH}/test-log/<timestamp>
  -T <seconds>  Timeout per test binary, default: ${TIMEOUT}
  -s            Skip build, run existing test binaries only
  -q            Quiet mode, print the summary only
  -h            Show this help

Exit code: 0 all tests passed; 1 some tests failed; 2 environment/build error
EOF
}

while getopts ":t:j:f:x:o:T:sqh" opt; do
    case "$opt" in
        t) TARGET="$OPTARG" ;;
        j) JOBS="$OPTARG" ;;
        f) FILTER="$OPTARG" ;;
        x) EXCLUDE="$OPTARG" ;;
        o) LOG_ROOT="$OPTARG" ;;
        T) TIMEOUT="$OPTARG" ;;
        s) DO_BUILD=0 ;;
        q) QUIET=1 ;;
        h) usage; exit 0 ;;
        :) echo "[ERROR] Option -$OPTARG requires an argument"; usage; exit 2 ;;
        ?) echo "[ERROR] Unknown option -$OPTARG"; usage; exit 2 ;;
    esac
done

# ------------------------------------------------------------- prepare environment
if [ ! -f "${COMO_ROOT}/build/envsetup.sh" ]; then
    echo "[ERROR] File not found: ${COMO_ROOT}/build/envsetup.sh"
    exit 2
fi

cd "${COMO_ROOT}" || exit 2
# shellcheck disable=SC1091
source build/envsetup.sh >/dev/null 2>&1

if ! declare -F "${TARGET}" >/dev/null 2>&1; then
    echo "[ERROR] Unknown build target: ${TARGET} (see build/envsetup.sh help)"
    exit 2
fi

${TARGET} >/dev/null 2>&1

if [ -z "${OUT_PATH:-}" ] || [ ! -d "${OUT_PATH}" ]; then
    echo "[ERROR] OUT_PATH is not set or does not exist"
    exit 2
fi

TEST_DIR="${OUT_PATH}/test"
if [ ! -d "${TEST_DIR}" ]; then
    echo "[ERROR] Test output directory does not exist: ${TEST_DIR}"
    exit 2
fi

if [ -z "${LOG_ROOT}" ]; then
    LOG_ROOT="${OUT_PATH}/test-log/$(date +%Y%m%d_%H%M%S)"
fi
mkdir -p "${LOG_ROOT}" || exit 2

SUMMARY="${LOG_ROOT}/summary.txt"
: > "${SUMMARY}"

log() {
    [ "${QUIET}" -eq 1 ] && return 0
    echo "$@"
}
logr() {  # always write to summary, print unless quiet
    echo "$@" >> "${SUMMARY}"
    log "$@"
}

logr "=============================================================="
logr " COMO Regression Test"
logr " Target      : ${TARGET}"
logr " Build dir   : ${OUT_PATH}"
logr " Log dir     : ${LOG_ROOT}"
logr " Start time  : $(date '+%F %T')"
logr "=============================================================="

# --------------------------------------------------------------------- build tests
BUILD_RC=0
if [ "${DO_BUILD}" -eq 1 ]; then
    log ""
    log ">>> Collecting test targets ..."
    TARGETS=$(cd "${OUT_PATH}" && make help 2>/dev/null \
              | sed -n 's/^\.\.\. //p' | awk '{print $1}' | grep '^test' | sort -u)

    # The filter may match a target name, a binary name or a path below the
    # test directory; only narrow the build down when it names targets.
    if [ -n "${FILTER}" ]; then
        MATCHED=$(echo "${TARGETS}" | grep -E "${FILTER}" || true)
        if [ -n "${MATCHED}" ]; then
            TARGETS="${MATCHED}"
        fi
    fi

    if [ -n "${EXCLUDE}" ]; then
        TARGETS=$(echo "${TARGETS}" | grep -Ev "${EXCLUDE}" || true)
    fi

    TARGET_NUM=$(echo "${TARGETS}" | grep -c . || true)
    if [ "${TARGET_NUM}" -eq 0 ]; then
        echo "[ERROR] No test target matched"
        exit 2
    fi

    log ">>> Building ${TARGET_NUM} test targets (-j${JOBS}) ..."
    ( cd "${OUT_PATH}" && make -j"${JOBS}" -k ${TARGETS} ) \
        > "${LOG_ROOT}/build.log" 2>&1
    BUILD_RC=$?
    if [ ${BUILD_RC} -ne 0 ]; then
        echo "[WARN] Some test targets failed to build, see ${LOG_ROOT}/build.log"
        grep -E "Error [0-9]+" "${LOG_ROOT}/build.log" | head -20
    else
        log ">>> Build finished"
    fi
else
    log ""
    log ">>> Skipping build (-s)"
fi

# ---------------------------------------------------------------------- run tests
log ""
log ">>> Running tests ..."

RUN=0; PASSED=0; FAILED=0; SKIPPED=0
FAILED_LIST=""

CASES_TOTAL=0
CASES_FAILED=0

while IFS= read -r REL; do
    [ -z "${REL}" ] && continue
    BIN="${TEST_DIR}/${REL}"
    NAME=$(basename "${BIN}")

    if [ -n "${FILTER}" ]; then
        echo "${REL}" | grep -qE "${FILTER}" || continue
    fi

    if [ -n "${EXCLUDE}" ]; then
        echo "${REL}" | grep -qE "${EXCLUDE}" && continue
    fi

    RUN=$((RUN + 1))
    LOG_FILE="${LOG_ROOT}/${NAME}.log"

    # A daemon under a "service" directory (testRPCSrv and friends) waits for
    # a client to call it, so it would run forever and eat the whole timeout.
    # Such a binary takes "--run-for=<seconds>" and stops on its own then.
    DAEMON_ARGS=""
    case "${REL}" in
        */service/*) DAEMON_ARGS="--run-for=${DAEMON_RUN_FOR}" ;;
    esac

    START=$(date +%s)
    # shellcheck disable=SC2086  # DAEMON_ARGS is meant to expand to nothing
    timeout "${TIMEOUT}" "${BIN}" ${DAEMON_ARGS} > "${LOG_FILE}" 2>&1
    RC=$?
    END=$(date +%s)
    COST=$((END - START))

    # count gtest cases
    N_OK=$(grep -oE '\[  PASSED  \] [0-9]+ test' "${LOG_FILE}" | grep -oE '[0-9]+' | head -1)
    N_BAD=$(grep -cE '^\[  FAILED  \] [A-Za-z]' "${LOG_FILE}" || true)
    [ -z "${N_OK}" ] && N_OK=0
    CASES_TOTAL=$((CASES_TOTAL + N_OK))
    CASES_FAILED=$((CASES_FAILED + N_BAD))

    if [ ${RC} -eq 124 ]; then
        FAILED=$((FAILED + 1))
        FAILED_LIST="${FAILED_LIST}\n  [TIMEOUT] ${REL}"
        log "  [TIMEOUT] ${REL} (exceeded ${TIMEOUT}s)"
    elif grep -qE '\[  FAILED  \]' "${LOG_FILE}" || [ ${RC} -ne 0 ]; then
        FAILED=$((FAILED + 1))
        FAILED_LIST="${FAILED_LIST}\n  [FAILED ] ${REL}  (${N_OK} passed / ${N_BAD} failed)"
        log "  [FAILED ] ${REL}  (${N_OK} passed / ${N_BAD} failed) ${COST}s"
    elif ! grep -qE '\[  PASSED  \]|\[==========\]' "${LOG_FILE}"; then
        SKIPPED=$((SKIPPED + 1))
        log "  [SKIPPED] ${REL}  (no gtest output) ${COST}s"
    else
        PASSED=$((PASSED + 1))
        log "  [PASSED ] ${REL}  (${N_OK} cases) ${COST}s"
    fi
done < <(cd "${TEST_DIR}" && find . -type f -perm -u+x -name 'test*' \
         ! -name '*.so' ! -name '*.so.*' ! -path '*/CMakeFiles/*' \
         | sed 's#^\./##' | sort)

if [ ${RUN} -eq 0 ]; then
    echo "[ERROR] No test binary matched (TEST_DIR=${TEST_DIR})"
    exit 2
fi

# ------------------------------------------------------------------------ summary
logr ""
logr "=========================== Summary ==========================="
logr " Test binaries : ${RUN}"
logr "   Passed      : ${PASSED}"
logr "   Failed      : ${FAILED}"
logr "   Skipped     : ${SKIPPED}"
logr " Total cases   : ${CASES_TOTAL} (failed ${CASES_FAILED})"
logr " End time      : $(date '+%F %T')"
logr " Log dir       : ${LOG_ROOT}"
if [ -n "${FAILED_LIST}" ]; then
    logr ""
    logr " Failed tests:"
    echo -e "${FAILED_LIST}" >> "${SUMMARY}"
    echo -e "${FAILED_LIST}"
fi
logr "==============================================================="

echo ""
echo "[INFO] Full report: ${SUMMARY}"

if [ ${FAILED} -ne 0 ] || [ ${BUILD_RC} -ne 0 ]; then
    exit 1
fi
exit 0
