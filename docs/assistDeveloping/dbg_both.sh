#!/bin/bash
# Both peers under gdb: the service in the background, the client in the
# foreground. Whichever of them goes is the one whose backtrace comes out.
set -u

cd /home/xilong/como/como || exit 2
# shellcheck disable=SC1091
source build/envsetup.sh >/dev/null 2>&1
como_linux_x64 >/dev/null 2>&1

R=/tmp/dbg_both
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
    -ex "bt 20" \
    --args "${BIN_PATH}/testRPCZmqSrvSpeed" > "$R/service.gdb" 2>&1 &
sleep 12

gdb -q -batch \
    -ex "run" -ex "bt 20" \
    --args "${BIN_PATH}/stressTest" --duration 40 --warmup 3 --threads 4 \
        --report-interval 10 --log "$R/faults.log" \
        --localhost tcp://127.0.0.1:9085 --service tcp://127.0.0.1:9082 \
        --servicemanager tcp://127.0.0.1:9088 --service-name rpcserviceZMQ \
        --connect-timeout 30 --call-timeout 60 > "$R/client.gdb" 2>&1
echo "client gdb exit: $?"

sleep 3
kill -TERM "$SM_PID" 2>/dev/null
pkill -TERM -f testRPCZmqSrvSpeed 2>/dev/null
sleep 2

echo "===== service: signal lines ====="
grep -E "received signal|Program terminated|SIGSEGV|SIGABRT" "$R/service.gdb" | head -10
echo "===== service: backtrace ====="
grep -vE "DEBUG|\[New Thread|Thread debugging|host libthread" "$R/service.gdb" | tail -30
echo "===== client: signal lines ====="
grep -E "received signal|Program terminated|SIGSEGV|SIGABRT" "$R/client.gdb" | head -10
echo "===== client: tail ====="
grep -vE "DEBUG|\[New Thread|Thread debugging|host libthread" "$R/client.gdb" | tail -40
echo "===== faults ====="
tail -20 "$R/faults.log" 2>/dev/null
