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
#   ./runStressTest.sh --duration 28800 --random --intensity high --threads 8
#   ./runStressTest.sh --duration 600 --random --seed 183729182   # ask a failure for again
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
DO_RANDOM=0
SEED=0
INTENSITY="medium"
# How much of the run happens from several threads at once. One is what a run
# has always been; four is a run whose threads are falling over each other.
CONCURRENCY="1"
THREADS_SET=0
MAX_OBJECTS=24
EXTRA=""
TARGET=""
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
# How many peers to bring up. One is what a run has always had, and it keeps its
# own name; more than one are named apart from each other, because the service
# manager keeps one entry per name and two peers under one name is a single
# registration whichever of them happens to have answered last.
SERVICES=1
# What each peer apart from the first is given its ports ten higher, so that a
# run left going does not ride on the ports of another one.
SERVICES_MAX=8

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
  --target NAME             which build to soak: rls (the default), aubsan,
                            asan-only, tsan, cov - same names as the target
                            functions in build/envsetup.sh
  --verbose                 keep the debug logs of the runtime and the peers
  --local-only              leave out the RPC scenarios
  --rpc-only                leave out the local component scenarios

  --random                  drive the run at random instead of walking the
                            rounds of scenarios: what is called, in which
                            order, over which channel and with what is drawn
                            from a seed rather than written down
  --seed N                  draw everything from this seed (default: one is
                            drawn and printed). A failure comes with the seed
                            that produced it; giving it back here asks for the
                            same sequence again
  --intensity LEVEL         low, medium or high (default ${INTENSITY})
  --concurrency LEVEL       how much of the run is asked to happen from several
                           threads at once: 0 none of it, 1 what a run has
                           always had (the default), 2 to 4 twice to eight
                           times as much of it. Above 1 the workers are raised
                           to 8 unless --threads says otherwise, because a burst
                           of threads in a run of one worker contends with itself
                           and not with the run
  --max-objects N           objects one worker may hold at once (default ${MAX_OBJECTS})
  --services N              how many peers are brought up, each its own process,
                            its own ports and a name of its own (default
                            ${SERVICES}). Above one, every call is aimed at one
                            of them rather than at always the same one, which
                            asks the service manager to keep several
                            registrations apart and each peer to answer to its
                            own name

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
        --threads)          THREADS="$2"; THREADS_SET=1; shift 2 ;;
        --results-dir)      RESULTS_DIR="$2"; shift 2 ;;
        --extra)            EXTRA="$2"; shift 2 ;;
        --target)           TARGET="$2"; shift 2 ;;
        --verbose)          DO_VERBOSE=1; shift ;;
        --local-only)       DO_RPC=0; shift ;;
        --rpc-only)         DO_LOCAL=0; shift ;;
        --random)           DO_RANDOM=1; shift ;;
        --seed)             SEED="$2"; DO_RANDOM=1; shift 2 ;;
        --intensity)        INTENSITY="$2"; DO_RANDOM=1; shift 2 ;;
        --max-objects)      MAX_OBJECTS="$2"; DO_RANDOM=1; shift 2 ;;
        --concurrency)      CONCURRENCY="$2"; shift 2 ;;
        --services)         SERVICES="$2"; shift 2 ;;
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

# A burst of threads is only contention if there is more than one worker to
# contend with: with one worker the threads of a burst have the runtime to
# themselves and the run says nothing about what several threads do to it at
# once. So asking for more concurrency raises the workers too, unless --threads
# was given, in which case that is what was asked for.
if [ "${CONCURRENCY}" -gt 1 ] && [ "${THREADS_SET}" = "0" ] && [ "${THREADS}" -lt 8 ]; then
    THREADS=8
fi

# How many peers were asked for has to be a number this side can give ports to,
# and it is said here rather than discovered when half of them are already up.
case "${SERVICES}" in
    ''|*[!0-9]*)
        echo "$0: --services wants a number, read \"${SERVICES}\"" >&2
        exit 2
        ;;
esac
if [ "${SERVICES}" -lt 1 ] || [ "${SERVICES}" -gt "${SERVICES_MAX}" ]; then
    echo "$0: --services wants between 1 and ${SERVICES_MAX}, asked for" \
         "${SERVICES}" >&2
    exit 2
fi

cd "${COMO_ROOT}" || exit 2

# shellcheck disable=SC1091
source build/envsetup.sh >/dev/null 2>&1
# Which build to soak. The release one by default, because that is what ships,
# and the sanitizer ones by name, because a leak this sees is worth having the
# allocation stack of: `--target aubsan` runs the same scenarios under
# AddressSanitizer and LeakSanitizer and reports where what leaked was made.
case "${TARGET}" in
    rls|release|"")            como_linux_x64 >/dev/null 2>&1 ;;
    aubsan|asan)               como_linux_x64_aubsan >/dev/null 2>&1 ;;
    asan-only)                 como_linux_x64_asan >/dev/null 2>&1 ;;
    tsan)                      como_linux_x64_tsan >/dev/null 2>&1 ;;
    cov)                       como_linux_x64_cov >/dev/null 2>&1 ;;
    *)
        echo "$0: no such target: ${TARGET}" >&2
        exit 2
        ;;
esac

if [ -z "${OUT_PATH}" ]; then
    echo "$0: ${TARGET} did not set the build directory" >&2
    exit 2
fi

export COMO_WITH_STRESS_TEST=enable

if [ -z "${RESULTS_DIR}" ]; then
    RESULTS_DIR="${OUT_PATH}/stress-$(date +%Y%m%d-%H%M%S)"
fi
mkdir -p "${RESULTS_DIR}" || exit 2

# A sanitizer build stops a process dead over a global it meets twice, and cdlc
# writes the same globals into every component it generates, soMetadataHandle
# among them, so the answer here is the one tools/runAllTests.sh already gives:
# the check is off, because it is the shape of the generated code and not a
# finding. Leaks are wanted here and not there - they are what all these
# minutes are spent looking for - so the leak check stays on, and what the
# sanitizer says about them goes into the run's own directory.
case "${TARGET}" in
    ""|rls|release|cov) ;;
    *)
        # Whatever you set before running this is kept: a quarantine of your own
        # choosing, say, is how you tell memory the sanitizer is still holding
        # apart from memory the process has lost.
        export ASAN_OPTIONS="${ASAN_OPTIONS:+$ASAN_OPTIONS:}detect_leaks=1:detect_odr_violation=0:abort_on_error=0:halt_on_error=0:log_path=${RESULTS_DIR}/asan"
        export TSAN_OPTIONS="${TSAN_OPTIONS:+$TSAN_OPTIONS:}halt_on_error=0:log_path=${RESULTS_DIR}/tsan"
        echo "  sanitizer       leaks reported by ASan into ${RESULTS_DIR}/asan*"
        ;;
esac

SM_PID=""
SRV_PID=""
SRV_PIDS=()
COMONITOR_PID=""

stop_bg() {
    if [ -n "$1" ] && kill -0 "$1" 2>/dev/null; then
        kill -TERM "$1" 2>/dev/null
        sleep 1
        kill -KILL "$1" 2>/dev/null
    fi
}
# Every peer is stopped here and not the first of them alone: a run that leaves
# takes this trap, and a peer left behind holds its ports, so the next run finds
# them taken by a process nobody is looking at.
trap 'for pid in "${SRV_PIDS[@]}"; do stop_bg "${pid}"; done; stop_bg "${SM_PID}"; stop_bg "${COMONITOR_PID}"' EXIT INT TERM

port_open() {
    (exec 3<>"/dev/tcp/127.0.0.1/$1") 2>/dev/null
}

echo "COMO soak test"
echo "  target          ${TARGET:-rls}"
echo "  duration        ${DURATION} s"
echo "  threads         ${THREADS}"
echo "  results         ${RESULTS_DIR}"

# The ZeroMQ transport is not built by cmake: external/libzmq is built on its
# own and comort links the static library it leaves behind. A checkout that has
# never built it therefore has no RPC-over-ZeroMQ targets at all, and the two
# peers this script needs are among them - which reads, from here, only as "the
# rpc peers are not built". Said before anything is configured, with the
# command that fixes it, because nothing further down can guess it.
LIBZMQ_A="${COMO_ROOT}/external/libzmq/build/lib/libzmq.a"
if [ "${DO_RPC}" -eq 1 ] && [ ! -f "${LIBZMQ_A}" ]; then
    echo "  [ERROR] the ZeroMQ transport has not been built:" >&2
    echo "          ${LIBZMQ_A} is not there" >&2
    echo "          the rpc scenarios need it, and so do both peers." >&2
    echo "          build it once, then run this again:" >&2
    echo "            ( cd ${COMO_ROOT}/external/libzmq && mkdir -p build && cd build" >&2
    echo "              && cmake .. && make -j\$(nproc) )" >&2
    echo "          or run with --local-only to soak without the rpc scenarios." >&2
    exit 2
fi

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
        # Whether the build that is being configured again had the ZeroMQ
        # sources in it is read out of the trace the last configure left in
        # comort's build.make - "make help" does not list the subdirectory
        # targets this used to look for, so the question was never answered
        # and a configure without the switch silently took the ZeroMQ sources
        # out of comort, which is what left a servicemanager that could not
        # answer (2026-11-09).
        if [ -z "${RPC_OVER_ZeroMQ_SUPPORT_Enable:-}" ] &&
           grep -q "ZeroMQ" "${OUT_PATH}/como/runtime/CMakeFiles/comort.dir/build.make" 2>/dev/null; then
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

# Why the peers are not there, said in the words of the build rather than left
# to be worked out from a path that does not exist. The two reasons met so far
# read very differently in the log, and neither is visible from here.
if [ "${DO_RPC}" -eq 1 ] && { [ ! -x "${SM_BIN}" ] || [ ! -x "${SRV_BIN}" ]; }; then
    echo "  [ERROR] the rpc peers are not built (${SM_BIN} / ${SRV_BIN})" >&2
    if [ -f "${RESULTS_DIR}/build-peers.log" ]; then
        echo "          what the build said:" >&2
        grep -E "error:|Error [0-9]|No rule to make target" \
             "${RESULTS_DIR}/build-peers.log" 2>/dev/null \
            | head -5 | sed 's/^/            /' >&2
        echo "          the whole of it: ${RESULTS_DIR}/build-peers.log" >&2
        if grep -q "No rule to make target 'testRPCZmqSrvSpeed'" \
                "${RESULTS_DIR}/build-peers.log" 2>/dev/null; then
            echo "          there is no such target in the build, which means the" >&2
            echo "          build was configured without the ZeroMQ transport." >&2
            echo "          configure it with RPC_OVER_ZeroMQ_SUPPORT_Enable=enable" >&2
            echo "          exported (and build external/libzmq first), or run with" >&2
            echo "          --local-only." >&2
        fi
    fi
    exit 2
fi

STRESS_ARGS="--duration ${DURATION}"
STRESS_ARGS="${STRESS_ARGS} --warmup ${WARMUP}"
STRESS_ARGS="${STRESS_ARGS} --threads ${THREADS}"
STRESS_ARGS="${STRESS_ARGS} --concurrency ${CONCURRENCY}"
STRESS_ARGS="${STRESS_ARGS} --report-interval ${REPORT_INTERVAL}"
STRESS_ARGS="${STRESS_ARGS} --connect-timeout 30"
STRESS_ARGS="${STRESS_ARGS} --call-timeout 60"
STRESS_ARGS="${STRESS_ARGS} --log ${RESULTS_DIR}/faults.log"
STRESS_ARGS="${STRESS_ARGS} --localhost ${CLIENT_LOCALHOST}"
STRESS_ARGS="${STRESS_ARGS} --service ${SERVICE_PEER}"
STRESS_ARGS="${STRESS_ARGS} --servicemanager ${SM_ADDR}"
STRESS_ARGS="${STRESS_ARGS} --service-name ${SERVICE_NAME}"
if [ "${DO_RANDOM}" = "1" ]; then
    STRESS_ARGS="${STRESS_ARGS} --random --intensity ${INTENSITY} --max-objects ${MAX_OBJECTS}"
    # Zero means "draw one and say which it was": --seed 0 is therefore how a
    # run asks to be shaped by the clock rather than left note-less.
    [ "${SEED}" != "0" ] && STRESS_ARGS="${STRESS_ARGS} --seed ${SEED}"
fi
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
    #
    # What it used to keep was nothing: emptying the file throws away the last
    # thing the peer said, and that is the part wanted when the peer went away
    # in the middle of a run - which is exactly when it has nobody left to say
    # it again. So the part being given up is copied aside first, and the file
    # itself is what keeps being written into. One copy is kept, so the disk is
    # still out of it; it is copied rather than renamed because the peer holds
    # the file it was started with, and what it writes after the rename would
    # go on growing somewhere nobody is looking.
    if [ "${DO_VERBOSE}" -eq 0 ]; then
        ( while kill -0 "${SM_PID}" 2>/dev/null; do
              sleep 30
              if [ -f "${RESULTS_DIR}/servicemanager.log" ] &&
                 [ "$(stat -c %s "${RESULTS_DIR}/servicemanager.log" 2>/dev/null || echo 0)" \
                   -gt $((SM_LOG_MAX_MB * 1024 * 1024)) ]; then
                  cp "${RESULTS_DIR}/servicemanager.log" \
                     "${RESULTS_DIR}/servicemanager.log.kept" 2>/dev/null &&
                  : > "${RESULTS_DIR}/servicemanager.log"
              fi
          done ) >/dev/null 2>&1 &
    fi

    echo "  starting ${SERVICES} rpc service(s) ..."
    cd "${OUT_PATH}" || exit 2
    # --quiet: the service logs a line per call, and a soak run makes hundreds
    # of thousands of calls a second.
    quiet=""
    if [ "${DO_VERBOSE}" -eq 0 ]; then
        quiet="--quiet"
    fi

    SRV_PIDS=()
    SERVICE_NAMES=""

    # Every peer after the first takes its ports ten higher, and a name with its
    # number in it: the service manager keeps one entry per name, so two peers
    # registering the same one are a single registration that whichever got
    # there last answers, which is not two peers at all.
    srv_localhost_host="${SERVICE_LOCALHOST_HOSTPORT%:*}"
    srv_localhost_port="${SERVICE_LOCALHOST_HOSTPORT##*:}"
    srv_peer_host="${SERVICE_PEER_HOSTPORT%:*}"
    srv_peer_port="${SERVICE_PEER_HOSTPORT##*:}"

    i=1
    while [ "${i}" -le "${SERVICES}" ]; do
        step=$(( (i - 1) * 10 ))
        if [ "${SERVICES}" -eq 1 ]; then
            this_name="${SERVICE_NAME}"
            this_log="${RESULTS_DIR}/service.log"
        else
            this_name="${SERVICE_NAME}${i}"
            this_log="${RESULTS_DIR}/service${i}.log"
        fi

        "${SRV_BIN}" "${srv_localhost_host}:$((srv_localhost_port + step))" \
                    "${srv_peer_host}:$((srv_peer_port + step))" \
                    "${SM_HOSTPORT}" ${quiet} --name "${this_name}" \
                    > "${this_log}" 2>&1 &
        SRV_PIDS+=($!)

        if [ -z "${SERVICE_NAMES}" ]; then
            SERVICE_NAMES="${this_name}"
        else
            SERVICE_NAMES="${SERVICE_NAMES},${this_name}"
        fi
        i=$((i + 1))
    done
    SRV_PID="${SRV_PIDS[0]}"

    # Each peer says it is waiting for calls once it has registered, and each is
    # waited for on its own rather than all of them together: one that came up
    # and then went wants saying now, and the rest are not up behind it yet.
    n=0
    deadline=$((SECONDS + SERVICE_WAIT))
    for pid in "${SRV_PIDS[@]}"; do
        n=$((n + 1))
        if [ "${SERVICES}" -eq 1 ]; then
            this_log="${RESULTS_DIR}/service.log"
        else
            this_log="${RESULTS_DIR}/service${n}.log"
        fi
        while [ ${SECONDS} -lt ${deadline} ]; do
            if ! kill -0 "${pid}" 2>/dev/null; then
                echo "  [ERROR] rpc service ${n} exited, see ${this_log}" >&2
                exit 2
            fi
            if grep -qi "wait.*calling" "${this_log}" 2>/dev/null; then
                break
            fi
            sleep 1
        done
        if ! grep -qi "wait.*calling" "${this_log}" 2>/dev/null; then
            echo "  [ERROR] rpc service ${n} did not come up, see ${this_log}" >&2
            exit 2
        fi
    done
    echo "  ${SERVICES} rpc service(s) up (${SERVICE_NAMES})"

    # The first one is the peer the client samples, because that is the one a run
    # of one already meant; with several of them it is one of several and not
    # the one every call goes to.
    STRESS_ARGS="${STRESS_ARGS} --server-pid ${SRV_PID}"
    if [ "${SERVICES}" -gt 1 ]; then
        STRESS_ARGS="${STRESS_ARGS} --service-names ${SERVICE_NAMES}"
    else
        STRESS_ARGS="${STRESS_ARGS} --service-name ${SERVICE_NAME}"
    fi
fi

# What the two peers are holding, watched from outside the client.
#
# The client samples the service itself, but it is the client that is being
# asked about here, and a record of the peers that does not depend on it staying
# healthy is worth keeping - it is what says whether the service grew while the
# client says it did not. The service manager is sampled for the same reason and
# then some: nothing else in the run looks at it at all, and it is up for the
# whole run holding the registrations of everybody else.
PEER_WATCH_LOG="${RESULTS_DIR}/peer_watch.log"
PEER_WATCH_INTERVAL=30
PEER_WATCH_PID=""
# Which peers have already been said to have gone, so that each is said once.
PEER_GONE_REPORTED=""

watch_one_peer() {
    local name pid elapsed
    name=$1
    pid=$2
    elapsed=$3
    [ -z "${pid}" ] && return 0

    if kill -0 "${pid}" 2>/dev/null; then
        local rss threads descriptors
        rss=$(grep VmRSS "/proc/${pid}/status" 2>/dev/null | tr -dc '0-9')
        threads=$(grep Threads "/proc/${pid}/status" 2>/dev/null | tr -dc '0-9')
        descriptors=$(ls "/proc/${pid}/fd" 2>/dev/null | wc -l)
        printf '%-9s %-16s %-8s %-10s %-8s %s\n' \
               "${elapsed}s" "${name}" "${pid}" "${rss:-0}" "${threads:-0}" \
               "${descriptors:-0}" >> "${PEER_WATCH_LOG}"
        return 0
    fi

    # Said once per peer, whatever its name: a line every thirty seconds for the
    # rest of the run would bury everything else in it, and one is enough to
    # know that it went. With several peers the one that went is named apart
    # from the ones still there, so a run of eight does not look like a run of
    # seven that says nothing.
    case " ${PEER_GONE_REPORTED} " in
        *" ${name} "*)  return 0 ;;
    esac
    PEER_GONE_REPORTED="${PEER_GONE_REPORTED} ${name}"
    echo "  [CRASH] ${name} (pid ${pid}) went away while the run was going"
    case "${name}" in
        servicemanager) SM_PID=""  ;;
    esac
    return 0
}

start_peer_watch() {
    printf '%-9s %-16s %-8s %-10s %-8s %s\n' \
           elapsed process pid rssKB threads descriptors > "${PEER_WATCH_LOG}"

    local start elapsed n
    start=${SECONDS}
    while : ; do
        elapsed=$((SECONDS - start))
        if [ "${#SRV_PIDS[@]}" -gt 1 ]; then
            n=0
            for pid in "${SRV_PIDS[@]}"; do
                n=$((n + 1))
                watch_one_peer "service${n}" "${pid}" "${elapsed}"
            done
        else
            watch_one_peer service "${SRV_PID}" "${elapsed}"
        fi
        watch_one_peer servicemanager "${SM_PID}" "${elapsed}"
        sleep ${PEER_WATCH_INTERVAL}
    done
}

# What is printed afterwards is the whole file squeezed into one line per peer:
# thirty samples an hour is enough to see a trend and too many to read one by
# one.
summarise_peer_watch() {
    [ -f "${PEER_WATCH_LOG}" ] || return 0

    echo ""
    echo "Peers, watched from outside the client (${PEER_WATCH_LOG}):"
    awk '
        $2 ~ /^service/ || $2 == "servicemanager" {
            n = $2
            if (count[n] == 0) { firstRss[n] = $4; firstThr[n] = $5; firstFd[n] = $6 }
            lastRss[n] = $4; lastThr[n] = $5; lastFd[n] = $6
            if ($4 + 0 > peakRss[n]) { peakRss[n] = $4 + 0 }
            if ($5 + 0 > peakThr[n]) { peakThr[n] = $5 + 0 }
            if ($6 + 0 > peakFd[n])  { peakFd[n]  = $6 + 0 }
            count[n]++
        }
        END {
            for (n in count) {
                printf "  %-16s rss %s -> %s KB (peak %s)  threads %s -> %s (peak %s)  fds %s -> %s (peak %s)  %d samples\n", \
                    n, firstRss[n], lastRss[n], peakRss[n], \
                    firstThr[n], lastThr[n], peakThr[n], \
                    firstFd[n], lastFd[n], peakFd[n], count[n]
            }
        }
    ' "${PEER_WATCH_LOG}"
}

# A crash is worth keeping: whatever the core pattern is where this runs, it is
# the closest thing to the state the process was in when it went.
ulimit -c unlimited 2>/dev/null
CORE_PATTERN=$(cat /proc/sys/kernel/core_pattern 2>/dev/null)

start_peer_watch >/dev/null 2>&1 &
PEER_WATCH_PID=$!

# The runtime's own monitor, read for the whole of the run. It is a second
# reader that does not depend on the client staying healthy: what it says comes
# from the runtime's side of the queue, so a run that reports its own numbers as
# sound can still be contradicted here. It is asked the least a monitor can be
# asked - what this process has taken of the cpu and the machine - because a
# heavier command every five seconds would itself be part of what is measured.
#
# Nothing is claimed of it when nothing answers: comonitor says which of the
# three silences it met (no answer at all, an empty queue, or no record yet),
# and which one it was is in the log.
COMONITOR_LOG="${RESULTS_DIR}/comonitor.log"
if [ -x "${BIN_PATH}/comonitor" ]; then
    # Point-to-point over ZeroMQ, not over the bus. The bus is a broadcast and
    # nothing in the runtime listens for it on its own: ListenForMsg() is called
    # by this tool's own --serve half and by a test, and by nobody else, so
    # asking over the bus is met by "nothing answered" for the whole of a run.
    # The ZeroMQ side is answered by ThreadPoolZmqActor, which is what these
    # peers are actually running on. The endpoints are theirs, and the default
    # ones this tool names are not.
    "${BIN_PATH}/comonitor" -t zmq -s "${SERVICE_NAME}" \
        -e ServiceManager="${SM_ADDR}" \
        -c cpu -i 5000 -f text > "${COMONITOR_LOG}" 2>&1 &
    COMONITOR_PID=$!
    echo "  comonitor is reading the monitor of ${SERVICE_NAME} (pid ${COMONITOR_PID})"
else
    echo "  [NOTE] comonitor is not built, so the monitor is not being read"
fi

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

if [ -n "${PEER_WATCH_PID}" ]; then
    stop_bg "${PEER_WATCH_PID}"
    summarise_peer_watch
fi

if [ "${DO_RPC}" -eq 1 ] && [ -n "${SRV_PID}" ]; then
    n=0
    for pid in "${SRV_PIDS[@]}"; do
        n=$((n + 1))
        if kill -0 "${pid}" 2>/dev/null; then
            echo "  rpc service ${n} is still running, stopping it"
        else
            echo "  [CRASH] rpc service ${n} died during the run"
        fi
    done
fi

for pid in "${SRV_PIDS[@]}"; do
    stop_bg "${pid}"
done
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
