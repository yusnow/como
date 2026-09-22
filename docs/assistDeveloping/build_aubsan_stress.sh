#!/bin/bash
cd /home/xilong/como/como || exit 1
source build/envsetup.sh >/dev/null 2>&1
como_linux_x64_aubsan >/dev/null 2>&1
export COMO_WITH_STRESS_TEST=enable
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd "$OUT_PATH" || exit 1
cmake -DCMAKE_TOOLCHAIN_FILE="/home/xilong/como/como/build/como_linux.cmake" -DCMAKE_BUILD_TYPE=Debug /home/xilong/como/como > /tmp/aubsan_cmake.log 2>&1
make -j12 -k stressTest testRPCZmqSrvSpeed servicemanager > /tmp/aubsan_stress_build.log 2>&1
echo "BUILD_DONE=$?" >> /tmp/aubsan_stress_build.log
