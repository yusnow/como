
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

project(BugHuntMonitor CXX)

set(BUGHUNT_MONITOR_OBJ_DIR ${BUGHUNT_OBJ_DIR}/monitor)

include_directories(
    ./
    ${INC_DIR}
    ${BUGHUNT_MONITOR_OBJ_DIR}
    ${EXTERNAL_DIR}/libzmq/include
    ${EXTERNAL_DIR}/circularbuffer
    ${EXTERNAL_DIR}/inih
    ${EXTERNAL_DIR}/lwrb)

if("$ENV{RPC_OVER_ZeroMQ_SUPPORT_Enable}" STREQUAL "enable")
    add_definitions(-DRPC_OVER_ZeroMQ_SUPPORT)
endif()

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_MONITOR_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntMonitor
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntMonitor comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntMonitor libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BUGHUNT_MONITOR_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntMonitor ${BUGHUNT_MONITOR_OBJ_DIR}/testBugHuntMonitor ${BIN_DIR})

install(FILES
    ${BUGHUNT_MONITOR_OBJ_DIR}/testBugHuntMonitor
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
