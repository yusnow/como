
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

project(BugHuntZmqWorkerList CXX)

set(BUGHUNT_ZMQWORKERLIST_OBJ_DIR ${BUGHUNT_OBJ_DIR}/zmqworkerlist)

# The object this process hands out is a coclass, so its constructor comes out
# of cdlc, into this directory.
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/libcore/src
    ${EXTERNAL_DIR}/libzmq/include
    ${BUGHUNT_ZMQWORKERLIST_OBJ_DIR})

if("$ENV{RPC_OVER_ZeroMQ_SUPPORT_Enable}" STREQUAL "enable")
    add_definitions(-DRPC_OVER_ZeroMQ_SUPPORT)
endif()

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_ZMQWORKERLIST_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntZmqWorkerList
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntZmqWorkerList comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntZmqWorkerList libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BUGHUNT_ZMQWORKERLIST_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntZmqWorkerList ${BUGHUNT_ZMQWORKERLIST_OBJ_DIR}/testBugHuntZmqWorkerList ${BIN_DIR})

install(FILES
    ${BUGHUNT_ZMQWORKERLIST_OBJ_DIR}/testBugHuntZmqWorkerList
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
