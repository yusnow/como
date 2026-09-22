#!/bin/bash
#=========================================================================
# Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#=========================================================================

# Start a COMO soak test.
#
# The soak test is not one of the functional tests. It is not built with them -
# it takes COMO_WITH_STRESS_TEST=enable - and nothing in runAllTests.sh starts
# it, because it is meant to run for hours and the regression run is not. This
# script is what builds it, brings up the service manager and the RPC service
# it calls into, runs it for as long as it is told to, and stops all of it
# afterwards.
#
#   ./runStressTest.sh --duration 600          # ten minutes
#   ./runStressTest.sh --duration 3600         # an hour, the default peers
#   ./runStressTest.sh --duration 28800 -j 8   # eight hours
#   ./runStressTest.sh --duration 60 --threads 8
#   ./runStressTest.sh --duration 3600 --local-only
#
# Everything it writes - the build log, the logs of the two peers, the fault
# log and the counters - is left under the results directory it prints.

set -u

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
COMO_ROOT=$(cd "${SCRIPT_DIR}/.." && pwd)

DURATION=600
THREADS=4
ITERATIONS=0
REPORT_INTERVAL=10
WARMUP=5
DO_LOCAL=1
DO_RPC=1
DO_BUILD=1
DO_VERBOSE=0
EXTRA=""
RESULTS_DIR=""
JOBS=$(nproc 2>/dev/null || echo 4)

# The service manager logs a line for every message it dispatches, which is
# megabytes a minute for as long as the run lasts, and there is no switch to
# turn it down from the outside. Its log is cut back to size while the run is
# going, and the newest part of it is what is kept afterwards: it is what a run
# that went wrong is looked for in.
SM_LOG_MAX_MB=64
SM_LOG_KEPT_MB=16

# The peers are given their own ports, so that a soak test left running for a
# day neither fights with nor rides on the peers of a functional run.
# The peers take their addresses in two shapes: the service manager wants the
# whole url, and the service adds the scheme itself, so what it is given is
# host and port only.
SM_HOSTPORT="127.0.0.1:9088"
SM_LOCALHOST_HOSTPORT="127.0.0.1:9081"
SERVICE_LOCALHOST_HOSTPORT="127.0.0.1:9083"
SERVICE_PEER_HOSTPORT="127.0.0.1:9082"

SM_ADDR="tcp://${SM_HOSTPORT}"
SM_LOCALHOST="tcp://${SM_LOCALHOST_HOSTPORT}"
SERVICE_PEER="tcp://${SERVICE_PEER_HOSTPORT}"
CLIENT_LOCALHOST="tcp://127.0.0.1:9085"
SERVICE_NAME="rpcserviceZMQ"

SM_WAIT=20
SERVICE_WAIT=30

usage() {
    cat <<EOF
COMO Soak Test Tool

Usage: $0 [options]
  --duration SECONDS        how long to run, in seconds (default ${DURATION})
  --iterations N            stop after N iterations instead (default 0: the
                            clock decides)
  --warmup SECONDS          run this long before the baseline is taken
                            (default ${WARMUP})
  --report-interval SEC     how often the counters are printed (default ${REPORT_INTERVAL})
  --threads N               worker threads (default ${THREADS})
  --results-dir DIR         where the logs go
                            (default \${OUT_PATH}/stress-<timestamp>)
  --extra "ARGS"            handed to stressTest as it is, for the knobs this
                            script does not name itself (--no-reflection,
                            --no-corelib, --iterations, and so on)
  --verbose                 keep the debug logs of the runtime and the peers
  --local-only              leave out the RPC scenarios
  --rpc-only                leave out the local component scenarios
  -j <jobs>                 parallel build jobs (default number of CPUs)
  -s                        do not build, run what is already built
  -h                        show this help

Exit code: 0 the run held up, 1 it did not, 2 it could not be run
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --duration)         DURATION="$2"; shift 2 ;;
        --iterations)       ITERATIONS="$2"; shift 2 ;;
        --warmup)           WARMUP="$2"; shift 2 ;;
        --report-interval)  REPORT_INTERVAL="$2"; shift 2 ;;
        --threads)          THREADS="$2"; shift 2 ;;
        --results-dir)      RESULTS_DIR="$2"; shift 2 ;;
        --extra)            EXTRA="$2"; shift 2 ;;
        --verbose)          DO_VERBOSE=1; shift ;;
        --local-only)       DO_RPC=0; shift ;;
        --rpc-only)         DO_LOCAL=0; shift ;;
        -j)                 JOBS="$2"; shift 2 ;;
        -s)                 DO_BUILD=0; shift ;;
        -h|--help)          usage; exit 0 ;;
        *)
            echo "$0: unknown option: $1" >&2
            usage
            exit 2
            ;;
    esac
done

cd "${COMO_ROOT}" || exit 2

# shellcheck disable=SC1091
source build/envsetup.sh >/dev/null 2>&1
como_linux_x64 >/dev/null 2>&1

export COMO_WITH_STRESS_TEST=enable

if [ -z "${RESULTS_DIR}" ]; then
    RESULTS_DIR="${OUT_PATH}/stress-$(date +%Y%m%d-%H%M%S)"
fi
mkdir -p "${RESULTS_DIR}" || exit 2

SM_PID=""
SRV_PID=""

stop_bg() {
    if [ -n "$1" ] && kill -0 "$1" 2>/dev/null; then
        kill -TERM "$1" 2>/dev/null
        sleep 1
        kill -KILL "$1" 2>/dev/null
    fi
}
trap 'stop_bg "${SRV_PID}"; stop_bg "${SM_PID}"' EXIT INT TERM

port_open() {
    (exec 3<>"/dev/tcp/127.0.0.1/$1") 2>/dev/null
}

echo "COMO soak test"
echo "  duration        ${DURATION} s"
echo "  threads         ${THREADS}"
echo "  results         ${RESULTS_DIR}"

# The stress target is only in the build when COMO_WITH_STRESS_TEST is set
# while cmake configures, and the cache does not remember what the environment
# was, so a build configured before it was set has to be configured again.
#
# Configuring again reads the environment again, which means the switches this
# build was configured with have to be in it: a soak test that quietly dropped
# the RPC support out of the build would be worse than one that refuses to
# start. Whatever was switched on before is switched on again.
if [ "${DO_BUILD}" -eq 1 ]; then
    if ! make help 2>/dev/null | grep -qw stressTest; then
        if [ -z "${RPC_OVER_ZeroMQ_SUPPORT_Enable:-}" ] &&
           make help 2>/dev/null | grep -qw testRPCZmqSrvSpeed; then
            export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
        fi
        if [ -z "${RedundantComputing_SUPPORT_Enable:-}" ] &&
           make help 2>/dev/null | grep -qw testRedundantComputing; then
            export RedundantComputing_SUPPORT_Enable=enable
        fi

        echo "  configuring with COMO_WITH_STRESS_TEST=enable ..."
        cmake -DCMAKE_TOOLCHAIN_FILE="${COMO_ROOT}/build/como_linux.cmake" \
              -DCMAKE_BUILD_TYPE=Release "${COMO_ROOT}" \
              > "${RESULTS_DIR}/cmake.log" 2>&1
        if [ $? -ne 0 ]; then
            echo "  [ERROR] cmake failed, see ${RESULTS_DIR}/cmake.log" >&2
            exit 2
        fi
    fi

    echo "  building stressTest ..."
    make -j"${JOBS}" stressTest > "${RESULTS_DIR}/build.log" 2>&1
    if [ ! -x "${BIN_PATH}/stressTest" ]; then
        echo "  [ERROR] stressTest was not built, see ${RESULTS_DIR}/build.log" >&2
        exit 2
    fi

    if [ "${DO_RPC}" -eq 1 ]; then
        make -j"${JOBS}" testRPCZmqSrvSpeed servicemanager \
             > "${RESULTS_DIR}/build-peers.log" 2>&1
    fi
fi

if [ ! -x "${BIN_PATH}/stressTest" ]; then
    echo "  [ERROR] ${BIN_PATH}/stressTest is not there" >&2
    exit 2
fi

SM_BIN="${OUT_PATH}/servicemanager/exe/linux/servicemanager"
SRV_BIN="${BIN_PATH}/testRPCZmqSrvSpeed"

STRESS_ARGS="--duration ${DURATION}"
STRESS_ARGS="${STRESS_ARGS} --warmup ${WARMUP}"
STRESS_ARGS="${STRESS_ARGS} --threads ${THREADS}"
STRESS_ARGS="${STRESS_ARGS} --report-interval ${REPORT_INTERVAL}"
STRESS_ARGS="${STRESS_ARGS} --connect-timeout 30"
STRESS_ARGS="${STRESS_ARGS} --call-timeout 60"
STRESS_ARGS="${STRESS_ARGS} --log ${RESULTS_DIR}/faults.log"
STRESS_ARGS="${STRESS_ARGS} --localhost ${CLIENT_LOCALHOST}"
STRESS_ARGS="${STRESS_ARGS} --service ${SERVICE_PEER}"
STRESS_ARGS="${STRESS_ARGS} --servicemanager ${SM_ADDR}"
STRESS_ARGS="${STRESS_ARGS} --service-name ${SERVICE_NAME}"
if [ -n "${EXTRA}" ]; then
    STRESS_ARGS="${STRESS_ARGS} ${EXTRA}"
fi
if [ "${ITERATIONS}" -gt 0 ]; then
    STRESS_ARGS="${STRESS_ARGS} --iterations ${ITERATIONS}"
fi
if [ "${DO_LOCAL}" -eq 0 ]; then
    STRESS_ARGS="${STRESS_ARGS} --no-local"
fi
if [ "${DO_VERBOSE}" -eq 1 ]; then
    STRESS_ARGS="${STRESS_ARGS} --verbose"
fi
if [ "${DO_RPC}" -eq 0 ]; then
    STRESS_ARGS="${STRESS_ARGS} --no-rpc"
fi

if [ "${DO_RPC}" -eq 1 ]; then
    if [ ! -x "${SM_BIN}" ] || [ ! -x "${SRV_BIN}" ]; then
        echo "  [ERROR] the rpc peers are not built (${SM_BIN} / ${SRV_BIN})" >&2
        exit 2
    fi

    echo "  starting servicemanager on ${SM_ADDR} ..."
    cd "${OUT_PATH}" || exit 2
    "${SM_BIN}" -localhost "${SM_LOCALHOST}" -ServiceManager "${SM_ADDR}" \
        > "${RESULTS_DIR}/servicemanager.log" 2>&1 &
    SM_PID=$!

    SM_PORT=$(echo "${SM_ADDR}" | sed 's/.*://')
    deadline=$((SECONDS + SM_WAIT))
    while [ ${SECONDS} -lt ${deadline} ]; do
        if ! kill -0 "${SM_PID}" 2>/dev/null; then
            echo "  [ERROR] servicemanager exited, see ${RESULTS_DIR}/servicemanager.log" >&2
            exit 2
        fi
        if port_open "${SM_PORT}"; then
            break
        fi
        sleep 1
    done
    if ! port_open "${SM_PORT}"; then
        echo "  [ERROR] servicemanager is not answering on ${SM_ADDR}" >&2
        exit 2
    fi
    echo "  servicemanager is up (pid ${SM_PID})"

    # Cutting the file back while it is being written leaves a hole where the
    # old part was, which is what keeps the disk out of it; only the newest
    # part is worth keeping anyway.
    if [ "${DO_VERBOSE}" -eq 0 ]; then
        ( while kill -0 "${SM_PID}" 2>/dev/null; do
              sleep 30
              if [ -f "${RESULTS_DIR}/servicemanager.log" ] &&
                 [ "$(stat -c %s "${RESULTS_DIR}/servicemanager.log" 2>/dev/null || echo 0)" \
                   -gt $((SM_LOG_MAX_MB * 1024 * 1024)) ]; then
                  : > "${RESULTS_DIR}/servicemanager.log"
              fi
          done ) >/dev/null 2>&1 &
    fi

    echo "  starting the rpc service ..."
    cd "${OUT_PATH}" || exit 2
    # --quiet: the service logs a line per call, and a soak run makes hundreds
    # of thousands of calls a second.
    if [ "${DO_VERBOSE}" -eq 0 ]; then
        "${SRV_BIN}" "${SERVICE_LOCALHOST_HOSTPORT}" "${SERVICE_PEER_HOSTPORT}" \
            "${SM_HOSTPORT}" --quiet > "${RESULTS_DIR}/service.log" 2>&1 &
    else
        "${SRV_BIN}" "${SERVICE_LOCALHOST_HOSTPORT}" "${SERVICE_PEER_HOSTPORT}" \
            "${SM_HOSTPORT}" > "${RESULTS_DIR}/service.log" 2>&1 &
    fi
    SRV_PID=$!

    deadline=$((SECONDS + SERVICE_WAIT))
    while [ ${SECONDS} -lt ${deadline} ]; do
        if ! kill -0 "${SRV_PID}" 2>/dev/null; then
            echo "  [ERROR] the rpc service exited, see ${RESULTS_DIR}/service.log" >&2
            exit 2
        fi
        # A service says it is waiting for calls once it has registered.
        if grep -qi "wait.*calling" "${RESULTS_DIR}/service.log" 2>/dev/null; then
            break
        fi
        sleep 1
    done
    if ! grep -qi "wait.*calling" "${RESULTS_DIR}/service.log" 2>/dev/null; then
        echo "  [ERROR] the rpc service did not come up, see ${RESULTS_DIR}/service.log" >&2
        exit 2
    fi
    echo "  rpc service is up (pid ${SRV_PID})"

    STRESS_ARGS="${STRESS_ARGS} --server-pid ${SRV_PID}"
fi

# A crash is worth keeping: whatever the core pattern is where this runs, it is
# the closest thing to the state the process was in when it went.
ulimit -c unlimited 2>/dev/null
CORE_PATTERN=$(cat /proc/sys/kernel/core_pattern 2>/dev/null)

echo "  running stressTest ..."
echo ""
cd "${OUT_PATH}" || exit 2
# The clock in the program stops the run; this is the backstop for a run that
# hangs instead, which is one of the things being looked for.
timeout -s TERM $((DURATION + WARMUP + 600)) "${BIN_PATH}/stressTest" ${STRESS_ARGS} \
    2>&1 | tee "${RESULTS_DIR}/stress.log"
STATUS=${PIPESTATUS[0]}

echo ""
if [ "${STATUS}" -gt 128 ]; then
    SIGNAL=$((STATUS - 128))
    echo "  [CRASH] stressTest died on signal ${SIGNAL}"
    echo "  core pattern: ${CORE_PATTERN}"
fi

if [ "${DO_RPC}" -eq 1 ] && [ -n "${SRV_PID}" ]; then
    if kill -0 "${SRV_PID}" 2>/dev/null; then
        echo "  the rpc service is still running, stopping it"
    else
        echo "  [CRASH] the rpc service died during the run"
    fi
fi

stop_bg "${SRV_PID}"
stop_bg "${SM_PID}"

# The part of the service manager log that survived the trimming is the newest
# part, and the hole left behind by it is nothing but zero bytes.
if [ "${DO_VERBOSE}" -eq 0 ] && [ -f "${RESULTS_DIR}/servicemanager.log" ]; then
    tail -c $((SM_LOG_KEPT_MB * 1024 * 1024)) "${RESULTS_DIR}/servicemanager.log" \
        | tr '\000' '\n' > "${RESULTS_DIR}/servicemanager.log.trimmed" 2>/dev/null
    if [ -s "${RESULTS_DIR}/servicemanager.log.trimmed" ]; then
        mv "${RESULTS_DIR}/servicemanager.log.trimmed" "${RESULTS_DIR}/servicemanager.log"
    else
        rm -f "${RESULTS_DIR}/servicemanager.log.trimmed"
    fi
fi

echo "  results         ${RESULTS_DIR}"
echo "  results size    $(du -sh "${RESULTS_DIR}" 2>/dev/null | cut -f1)"
case "${STATUS}" in
    0) echo "  result          PASS"; exit 0 ;;
    1) echo "  result          FAIL"; exit 1 ;;
    *) echo "  result          could not be run (status ${STATUS})"; exit 2 ;;
esac
