#!/bin/bash
#
# Runs the stress test out of the debug build under gdb, so that a crash in it
# comes with a backtrace: the release binaries are stripped.
#
# Usage: tools/runStressTestDbg.sh [arguments of stressTest]

set -u

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DBG_BIN="${REPO_DIR}/bin/target/como.linux.x64.dbg"
DBG_OUT="${REPO_DIR}/out/target/como.linux.x64.dbg"

SM_BIN="${DBG_OUT}/servicemanager/exe/linux/servicemanager"
SRV_BIN="${DBG_BIN}/testRPCZmqSrvSpeed"
CLIENT_BIN="${DBG_BIN}/stressTest"

if [ "$#" -eq 0 ]; then
    ARGS="--duration 20 --warmup 2 --threads 4 --report-interval 5"
else
    ARGS="$*"
fi

export LIB_PATH="${DBG_BIN}"

LOG_DIR="/tmp/stress-dbg-$$"
mkdir -p "${LOG_DIR}"

cleanup() {
    [ -n "${SRV_PID:-}" ] && kill "${SRV_PID}" 2>/dev/null
    [ -n "${SM_PID:-}" ] && kill "${SM_PID}" 2>/dev/null
    wait 2>/dev/null
}
trap cleanup EXIT INT TERM

echo "starting servicemanager ..."
"${SM_BIN}" -localhost tcp://127.0.0.1:9081 -ServiceManager tcp://127.0.0.1:9088 \
        > "${LOG_DIR}/servicemanager.log" 2>&1 &
SM_PID=$!
sleep 2

echo "starting the rpc service ..."
"${SRV_BIN}" 127.0.0.1:9083 127.0.0.1:9082 127.0.0.1:9088 \
        > "${LOG_DIR}/service.log" 2>&1 &
SRV_PID=$!
sleep 3
echo "rpc service is up (pid ${SRV_PID})"

echo "running ${CLIENT_BIN} under gdb ..."
gdb -q -batch \
        -ex "set pagination off" \
        -ex "run" \
        -ex "info threads" \
        -ex "thread apply all bt 30" \
        --args "${CLIENT_BIN}" ${ARGS} \
            --connect-timeout 30 --call-timeout 60 \
            --log "${LOG_DIR}/faults.log" \
            --localhost tcp://127.0.0.1:9085 \
            --service tcp://127.0.0.1:9082 \
            --servicemanager tcp://127.0.0.1:9088 \
            --service-name rpcserviceZMQ 2>&1 | tail -120

echo "logs: ${LOG_DIR}"
