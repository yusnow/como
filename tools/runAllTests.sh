#!/bin/bash
#
# COMO Regression Test Tool
#
# Build and run all gtest binaries under the out directory, keep a log for
# each test and print a summary report at the end.
#
# The rpc tests are run as well. They take more than one process: the service
# manager has to be up before a service can register itself with it, and the
# service has to be up before a client can call it, so they are started here,
# in that order, and stopped again when the client is done.
#
# Usage:
#   ./runAllTests.sh [-t target] [-j jobs] [-f filter] [-o logdir] [-T timeout] [-s] [-R] [-q] [-h]
#
# Examples:
#   ./runAllTests.sh                          # full regression (default como_linux_x64)
#   ./runAllTests.sh -t como_linux_aarch64    # build for the given target
#   ./runAllTests.sh -f TreeMap               # only run tests matching the pattern
#   ./runAllTests.sh -s -f util               # skip build, run util tests only
#   ./runAllTests.sh -x rpc                   # run everything except the rpc tests
#   ./runAllTests.sh -R                       # leave the rpc tests out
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
# The rpc tests bring up the service manager, then a service, then a client.
# Each waits for the one before it to be up, for no longer than these many
# seconds: a client that starts too early finds no service and reports a
# failure that has nothing to do with what is being tested.
SM_WAIT=15
SERVICE_WAIT=30
DO_BUILD=1
DO_RPC=1
QUIET=0

# The rpc tests, as "service : client" pairs, one pair per line. A service is
# listed once for every client that calls it. Both halves are left out of the
# loop that runs one binary at a time, and are run by the rpc stage instead.
RPC_PAIRS="
runtime/rpc/service/testRPCSrv:runtime/rpc/client/testRPCCli
runtime/rpc_extra/service/testRPCSrv2:runtime/rpc_extra/client/testRPCCli2
runtime/rpc/serviceZMQ/testRPCZmqSrv:runtime/rpc/clientZMQ/testRPCZmqCli
runtime/rpc/serviceZMQ/testRPCZmqSrv:runtime/rpc/clientZMQConcurrent/testRPCZmqCliConcurrent
runtime/rpc/serviceZMQ/testRPCZmqSrv:runtime/rpc/clientMonitor/testMonitorZmqCli
runtime/rpc/serviceZMQ/testRPCZmqSrv:runtime/rpc/clientZMQObjectLeak/testRPCZmqCliObjectLeak
runtime/rpc/serviceZMQ/testRPCZmqSrv:runtime/rpc/RedundantComputing/testRedundantComputing
runtime/rpc/serviceZMQ_remote_speed/testRPCZmqSrvSpeed:runtime/rpc/clientZMQ_remote_speed/testRPCZmqCliSpeed
runtime/rpc/serviceMonitorZMQ/testMonitorZMQSrv:runtime/rpc/clientMonitorZMQ/testMonitorZMQCli
"
RPC_PATHS=$(echo ${RPC_PAIRS} | tr ':' ' ')

usage() {
    cat <<EOF
COMO Regression Test Tool

Usage: $0 [options]
  -t <target>   Build target, default: ${TARGET}
                (como_linux_x64 / como_linux_aarch64 / como_linux_riscv64 /
                 como_linux_x32 / como_linux_aarch32 / como_linux_riscv32 /
                 como_android_aarch64 / como_openEuler_aarch64 / como_openEuler_riscv)
                (como_linux_x64_asan / como_linux_x64_tsan build the same
                 thing with a sanitizer compiled into it)
  -j <jobs>     Parallel build jobs, default: number of CPUs
  -f <filter>   Only run tests whose name/path matches this regex
  -x <regex>    Skip tests whose name/path matches this regex (e.g. rpc)
  -o <logdir>   Log directory, default: \${OUT_PATH}/test-log/<timestamp>
  -T <seconds>  Timeout per test binary, default: ${TIMEOUT}
  -s            Skip build, run existing test binaries only
  -R            Skip the rpc tests: no service manager, service or client is run
  -q            Quiet mode, print the summary only
  -h            Show this help

Exit code: 0 all tests passed; 1 some tests failed; 2 environment/build error
EOF
}

while getopts ":t:j:f:x:o:T:sRqh" opt; do
    case "$opt" in
        t) TARGET="$OPTARG" ;;
        j) JOBS="$OPTARG" ;;
        f) FILTER="$OPTARG" ;;
        x) EXCLUDE="$OPTARG" ;;
        o) LOG_ROOT="$OPTARG" ;;
        T) TIMEOUT="$OPTARG" ;;
        s) DO_BUILD=0 ;;
        R) DO_RPC=0 ;;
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

# Under a sanitizer, a leak is not the same finding as an overwrite, and a
# process that leaks a hundred blocks would hide the one write past the end
# that matters. Leaks get their own report; here they are counted out.
if [ -n "${COMO_SANITIZE:-}" ]; then
    # ODR violations are counted out on purpose: cdlc generates the same
    # globals, soMetadataHandle among them, into every component it builds,
    # and every one of them is exported so that it can be dlsym'ed. Under
    # one process there are several, and the sanitizer's answer to that is
    # to stop the process at once. That is the shape of the generated code,
    # not a finding: see it in a build without a sanitizer instead.
    export ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0:abort_on_error=0:log_path=/tmp/como_asan
    # ThreadSanitizer gets as far as the start of a process and no further:
    # the stack protection in libcore moves the stack pointer by hand and
    # maps pages of its own, and TSan answers that with "unexpected memory
    # mapping" and takes the process down. A run under it covers the
    # processes that get past that, which is how the race on the thread
    # pool's task list was found, and it is no measure of the whole set.
    export TSAN_OPTIONS=halt_on_error=0:log_path=/tmp/como_tsan
    export UBSAN_OPTIONS=print_stacktrace=1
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

# Says whether something is listening on the given port of localhost.
port_open() {
    (exec 3<>"/dev/tcp/127.0.0.1/$1") 2>/dev/null
}

# The service manager takes this name on the session bus, and both the services
# that register themselves and the clients that look them up reach it there.
# Asking the bus is the surest way of telling that it is up and answering.
servicemanager_on_dbus() {
    command -v dbus-send >/dev/null 2>&1 || return 1
    dbus-send --session --dest=org.freedesktop.DBus --type=method_call \
              --print-reply=literal /org/freedesktop/DBus \
              org.freedesktop.DBus.ListNames 2>/dev/null \
        | grep -q "jing.servicemanager"
}

# Stop a process started by this script, and wait for it to be gone: a service
# that is still holding its endpoint would get in the way of the next one.
stop_bg() {
    local pid="$1"
    [ -z "${pid}" ] && return 0
    kill -TERM "${pid}" 2>/dev/null
    local i
    for i in 1 2 3 4 5; do
        kill -0 "${pid}" 2>/dev/null || return 0
        sleep 1
    done
    kill -KILL "${pid}" 2>/dev/null
    wait "${pid}" 2>/dev/null
    return 0
}

# Count one test binary: judge_result <name> <logfile> <exit code> <seconds>
judge_result() {
    local rel="$1" log_file="$2" rc="$3" cost="$4"
    local n_ok n_bad

    RUN=$((RUN + 1))

    # count gtest cases
    n_ok=$(grep -oE '\[  PASSED  \] [0-9]+ test' "${log_file}" | grep -oE '[0-9]+' | head -1)
    n_bad=$(grep -cE '^\[  FAILED  \] [A-Za-z]' "${log_file}" || true)
    [ -z "${n_ok}" ] && n_ok=0
    CASES_TOTAL=$((CASES_TOTAL + n_ok))
    CASES_FAILED=$((CASES_FAILED + n_bad))

    if [ ${rc} -eq 124 ]; then
        FAILED=$((FAILED + 1))
        FAILED_LIST="${FAILED_LIST}\n  [TIMEOUT] ${rel}"
        log "  [TIMEOUT] ${rel} (exceeded ${TIMEOUT}s)"
    elif grep -qE '\[  FAILED  \]' "${log_file}" || [ ${rc} -ne 0 ]; then
        FAILED=$((FAILED + 1))
        FAILED_LIST="${FAILED_LIST}\n  [FAILED ] ${rel}  (${n_ok} passed / ${n_bad} failed)"
        log "  [FAILED ] ${rel}  (${n_ok} passed / ${n_bad} failed) ${cost}s"
    elif ! grep -qE '\[  PASSED  \]|\[==========\]' "${log_file}"; then
        SKIPPED=$((SKIPPED + 1))
        log "  [SKIPPED] ${rel}  (no gtest output) ${cost}s"
    else
        PASSED=$((PASSED + 1))
        log "  [PASSED ] ${rel}  (${n_ok} cases) ${cost}s"
    fi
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

    # The rpc tests need the service manager, which is not one of the test
    # targets collected above.
    if [ "${DO_RPC}" -eq 1 ] &&
       (cd "${OUT_PATH}" && make help 2>/dev/null \
            | sed -n 's/^\.\.\. //p' | awk '{print $1}' | grep -qx servicemanager); then
        log ">>> Building servicemanager ..."
        if ! ( cd "${OUT_PATH}" && make -j"${JOBS}" servicemanager ) \
                >> "${LOG_ROOT}/build.log" 2>&1; then
            echo "[WARN] servicemanager failed to build, see ${LOG_ROOT}/build.log"
            BUILD_RC=1
        fi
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

    # A daemon under a "service" directory (testRPCSrv and friends) waits for
    # a client to call it, so on its own it would run until the timeout. Such a
    # binary is not run here, and neither is a client of the rpc stage: both
    # are run there, the service first and then the client that calls it.
    case "${REL}" in
        # What lives under a service* directory and is a server: the rpc
        # section starts those itself. The name is checked as well, since a
        # test whose directory merely begins with "service" (serviceloader)
        # is an ordinary test and runs here (2026-11-01).
        */service*/test*Srv*) continue ;;
    esac
    case " ${RPC_PATHS} " in
        *" ${REL} "*) continue ;;
    esac

    LOG_FILE="${LOG_ROOT}/${NAME}.log"

    START=$(date +%s)
    timeout "${TIMEOUT}" "${BIN}" > "${LOG_FILE}" 2>&1
    RC=$?
    END=$(date +%s)
    judge_result "${REL}" "${LOG_FILE}" "${RC}" "$((END - START))"
done < <(cd "${TEST_DIR}" && find . -type f -perm -u+x -name 'test*' \
         ! -name '*.so' ! -name '*.so.*' ! -path '*/CMakeFiles/*' \
         | sed 's#^\./##' | sort)

# --------------------------------------------------------------------- rpc tests
# An rpc test is more than one process, and the order matters: the service
# manager first, then the service that registers itself with it, then the
# client that looks the service up and calls it. Only the client is judged,
# which is the one that says whether the round trip works.
if [ "${DO_RPC}" -eq 1 ]; then
    log ""
    log ">>> Running rpc tests ..."

    SM_BIN="${OUT_PATH}/servicemanager/exe/linux/servicemanager"
    SM_LOG="${LOG_ROOT}/servicemanager.log"
    SM_PID=""
    SRV_PID=""
    trap 'stop_bg "${SRV_PID}"; stop_bg "${SM_PID}"' EXIT INT TERM

    # Bring the service manager up and wait until it answers: on the
    # ServiceManager endpoint when RPC over ZeroMQ is built in, and under its
    # dbus name, which is how the dbus based services and clients reach it. One
    # that is already running is used as it is, and is left running afterwards:
    # it is not this script's to stop.
    start_servicemanager() {
        if port_open 8088 || servicemanager_on_dbus; then
            log "  servicemanager is already running, using it"
            return 0
        fi

        if [ ! -x "${SM_BIN}" ]; then
            SKIPPED=$((SKIPPED + 1))
            log "  [SKIPPED] rpc tests (servicemanager is not built)"
            return 1
        fi

        "${SM_BIN}" > "${SM_LOG}" 2>&1 &
        SM_PID=$!

        local deadline=$((SECONDS + SM_WAIT))
        while [ ${SECONDS} -lt ${deadline} ]; do
            if ! kill -0 "${SM_PID}" 2>/dev/null; then
                FAILED=$((FAILED + 1))
                FAILED_LIST="${FAILED_LIST}\n  [FAILED ] servicemanager (exited, see servicemanager.log)"
                log "  [FAILED ] servicemanager (exited, see servicemanager.log)"
                SM_PID=""
                return 1
            fi
            if port_open 8088 || servicemanager_on_dbus; then
                log "  servicemanager is up (pid ${SM_PID})"
                return 0
            fi
            sleep 1
        done

        FAILED=$((FAILED + 1))
        FAILED_LIST="${FAILED_LIST}\n  [FAILED ] servicemanager (not answering after ${SM_WAIT}s)"
        log "  [FAILED ] servicemanager (not answering after ${SM_WAIT}s, see servicemanager.log)"
        return 1
    }

    # A service says it is waiting for calls once it is registered: "==== rpc
    # service wait for calling ====" for the dbus ones, "RPC serviceZMQ waiting
    # for calling endpoint" for the ZeroMQ one.
    wait_for_service() {
        local log_file="$1" pid="$2" deadline=$((SECONDS + SERVICE_WAIT))
        while [ ${SECONDS} -lt ${deadline} ]; do
            if ! kill -0 "${pid}" 2>/dev/null; then
                return 1
            fi
            grep -qi "wait.*calling" "${log_file}" 2>/dev/null && return 0
            sleep 1
        done
        return 1
    }

    if start_servicemanager; then
        for pair in ${RPC_PAIRS}; do
            srv_rel="${pair%%:*}"
            cli_rel="${pair##*:}"

            if [ -n "${FILTER}" ]; then
                echo "${cli_rel}" | grep -qE "${FILTER}" || continue
            fi
            if [ -n "${EXCLUDE}" ]; then
                echo "${cli_rel}" | grep -qE "${EXCLUDE}" && continue
            fi

            SRV_BIN="${TEST_DIR}/${srv_rel}"
            CLI_BIN="${TEST_DIR}/${cli_rel}"
            if [ ! -x "${SRV_BIN}" ] || [ ! -x "${CLI_BIN}" ]; then
                # A service and its client are only built when the transport
                # they need is enabled, the ZeroMQ ones for instance.
                SKIPPED=$((SKIPPED + 1))
                log "  [SKIPPED] ${cli_rel} (not built)"
                continue
            fi

            SRV_NAME=$(basename "${SRV_BIN}")
            SRV_LOG="${LOG_ROOT}/${SRV_NAME}.log"
            CLI_LOG="${LOG_ROOT}/$(basename "${CLI_BIN}").log"

            "${SRV_BIN}" > "${SRV_LOG}" 2>&1 &
            SRV_PID=$!

            if ! wait_for_service "${SRV_LOG}" "${SRV_PID}"; then
                RUN=$((RUN + 1))
                FAILED=$((FAILED + 1))
                FAILED_LIST="${FAILED_LIST}\n  [FAILED ] ${cli_rel}  (${SRV_NAME} did not come up)"
                log "  [FAILED ] ${cli_rel}  (${SRV_NAME} did not come up, see ${SRV_NAME}.log)"
                stop_bg "${SRV_PID}"
                SRV_PID=""
                continue
            fi

            START=$(date +%s)
            timeout "${TIMEOUT}" "${CLI_BIN}" > "${CLI_LOG}" 2>&1
            RC=$?
            END=$(date +%s)
            judge_result "${cli_rel}" "${CLI_LOG}" "${RC}" "$((END - START))"

            stop_bg "${SRV_PID}"
            SRV_PID=""
        done
    fi

    stop_bg "${SRV_PID}"
    stop_bg "${SM_PID}"
    SM_PID=""
    trap - EXIT INT TERM
fi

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
