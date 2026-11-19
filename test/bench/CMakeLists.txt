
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

# The bench of the reflection and the RPC path - see main.cpp. It is a
# program and not a test: it answers with numbers, and it answers with the
# same zero whether the numbers are what they were yesterday or not. What
# it asks of the runtime is asked of the real thing, and the remote rows
# are left out unless BENCH_RPC is set, so it is quick when nobody is
# looking at it.

project(ComoBench CXX)

set(BENCH_OBJ_DIR ${TEST_OBJ_DIR}/bench)

include_directories(
    ./
    ${INC_DIR}
    ${BENCH_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BENCH_OBJ_DIR}/libcore.cpp
    ${BENCH_OBJ_DIR}/RPCTestUnit.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_LIBRARY(libservicemanager.so)

add_executable(comoBench
    ${SOURCES}
    ${GENERATED_SOURCES})
# pthread: main.cpp starts threads of its own with std::thread (the "several
# threads at once" rows), and asking for them directly in this file means the
# linker wants libpthread named here - what the shared libs bring along is not
# answered from any more.
target_link_libraries(comoBench comort.so libcore.so libservicemanager.so ${CMAKE_DL_LIBS} pthread)
add_dependencies(comoBench RPCTestUnit libservicemanager)

add_custom_command(
    OUTPUT
        ${BENCH_OBJ_DIR}/libcore.cpp
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BENCH_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

add_custom_command(
    OUTPUT
        ${BENCH_OBJ_DIR}/RPCTestUnit.cpp
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -d ${BENCH_OBJ_DIR}
        -metadata-so "${BIN_DIR}/RPCTestUnit.so"
    DEPENDS
        "${BIN_DIR}/RPCTestUnit.so"
        "$ENV{CDLC}")

COPY(comoBench ${BENCH_OBJ_DIR}/comoBench ${BIN_DIR})
