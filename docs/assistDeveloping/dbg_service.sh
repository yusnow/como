#!/bin/bash
# Bring the rpc service up under gdb and run the soak test against it, to get
# the backtrace of whatever takes the service down.
set -u

cd /home/xilong/como/como || exit 2
# shellcheck disable=SC1091
source build/envsetup.sh >/dev/null 2>&1
como_linux_x64 >/dev/null 2>&1

R=/tmp/dbg_service
rm -rf "$R"
mkdir -p "$R" || exit 2

cd "$OUT_PATH" || exit 2

"${OUT_PATH}/servicemanager/exe/linux/servicemanager" \
    -localhost "tcp://127.0.0.1:9081" -ServiceManager "tcp://127.0.0.1:9088" \
    > "$R/sm.log" 2>&1 &
SM_PID=$!
sleep 6

gdb -q -batch \
    -ex "run 127.0.0.1:9083 127.0.0.1:9082 127.0.0.1:9088 --quiet" \
    -ex "bt 20" -ex "thread apply all bt 12" \
    --args "${BIN_PATH}/testRPCZmqSrvSpeed" > "$R/gdb.log" 2>&1 &
sleep 12

"${BIN_PATH}/stressTest" --duration 25 --warmup 3 --threads 4 \
    --report-interval 10 --log "$R/faults.log" \
    --localhost tcp://127.0.0.1:9085 --service tcp://127.0.0.1:9082 \
    --servicemanager tcp://127.0.0.1:9088 --service-name rpcserviceZMQ \
    --connect-timeout 30 --call-timeout 60 --server-pid 0 \
    > "$R/stress.log" 2>&1

sleep 3
kill -TERM "$SM_PID" 2>/dev/null
pkill -TERM -f testRPCZmqSrvSpeed 2>/dev/null
sleep 1

echo "===== gdb (service) ====="
grep -vE "DEBUG|\[New Thread|Thread debugging|host libthread_db" "$R/gdb.log" | tail -60
echo "===== faults ====="
tail -20 "$R/faults.log" 2>/dev/null
