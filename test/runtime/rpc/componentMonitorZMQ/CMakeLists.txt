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

project(RPCTestUnitMonitor CXX)

set(COMPONENT_SRC_DIR ${RPC_SRC_DIR}/componentMonitorZMQ)
set(COMPONENT_OBJ_DIR ${RPC_OBJ_DIR}/componentMonitorZMQ)

include_directories(
    ./
    ${INC_DIR}
    ${COMPONENT_OBJ_DIR}
    ${EXTERNAL_DIR}/libzmq/include
)

set(SOURCES
    CServiceMonitor.cpp
    CServiceQuiet.cpp)

set(GENERATED_SOURCES
    ${COMPONENT_OBJ_DIR}/_como_test_rpc_CServiceMonitor.cpp
    ${COMPONENT_OBJ_DIR}/_como_test_rpc_CServiceQuiet.cpp
    ${COMPONENT_OBJ_DIR}/RPCTestUnitMonitorPub.cpp
    ${COMPONENT_OBJ_DIR}/MetadataWrapper.cpp)

IMPORT_LIBRARY(comort.so)

add_library(RPCTestUnitMonitor
    SHARED
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(RPCTestUnitMonitor comort.so)
add_dependencies(RPCTestUnitMonitor comort)

# Without DEPENDS, the generated sources are only made once: a change to a
# .cdl then leaves every client and the component itself on the interface it
# described before the change - and the constant of the coclass, which is what
# this component is for, is part of what is described there.
add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-component
        -d ${COMPONENT_OBJ_DIR}
        -i ${COMPONENT_SRC_DIR}
        -c "${COMPONENT_SRC_DIR}/RPCTestUnitMonitor.cdl"
    DEPENDS
        "${COMPONENT_SRC_DIR}/RPCTestUnitMonitor.cdl"
        "${COMPONENT_SRC_DIR}/ServiceMonitor.cdl"
        "$ENV{CDLC}")

COPY(RPCTestUnitMonitor ${COMPONENT_OBJ_DIR}/RPCTestUnitMonitor.so ${BIN_DIR})

install(FILES
    ${COMPONENT_OBJ_DIR}/RPCTestUnitMonitor.so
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
