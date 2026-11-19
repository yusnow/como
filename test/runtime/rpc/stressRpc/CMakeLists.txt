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

# A sustained, randomized RPC stress run: many services, many callers, and a
# seed that is printed so that what was done can be done again.
#
# The binary is NOT named test* on purpose: runAllTests.sh collects binaries by
# -name 'test*', and a run that lasts twenty minutes must not be something the
# suite picks up and then reports as a timeout. Build it and drive it by hand,
# see test/runtime/rpc/stressRpc/README.md.

project(RpcStress CXX)

set(STRESS_SRC_DIR ${RPC_SRC_DIR}/stressRpc)
set(STRESS_OBJ_DIR ${RPC_OBJ_DIR}/stressRpc)

include_directories(
    ./
    ${INC_DIR}
    ${STRESS_OBJ_DIR}
    ${EXTERNAL_DIR}/libzmq/include
)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${STRESS_OBJ_DIR}/RPCTestUnit.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libservicemanager.so)

add_executable(rpcStress
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(rpcStress comort.so libservicemanager.so)
add_dependencies(rpcStress RPCTestUnit libservicemanager)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -d ${STRESS_OBJ_DIR}
        -metadata-so "${BIN_DIR}/RPCTestUnit.so"
    DEPENDS
        "${BIN_DIR}/RPCTestUnit.so"
        "$ENV{CDLC}")

COPY(rpcStress ${STRESS_OBJ_DIR}/rpcStress ${BIN_DIR})

install(FILES
    ${STRESS_OBJ_DIR}/rpcStress
    DESTINATION ${BIN_DIR}
    PERMISSIONS
        OWNER_READ
        OWNER_WRITE
        OWNER_EXECUTE
        GROUP_READ
        GROUP_WRITE
        GROUP_EXECUTE
        WORLD_READ
        WORLD_EXECUTE)
