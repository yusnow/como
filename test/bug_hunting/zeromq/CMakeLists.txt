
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

project(BugHuntZeroMQ CXX)

set(BUGHUNT_ZEROMQ_OBJ_DIR ${BUGHUNT_OBJ_DIR}/zeromq)

# The object this process puts up is a coclass, so its constructor comes out of
# cdlc, into this directory.
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/libcore/src
    ${EXTERNAL_DIR}/libzmq/include
    ${BUGHUNT_ZEROMQ_OBJ_DIR}
    # The list of workers is asked about by name here, and its header is not one
    # the runtime hands out to everybody - only CZMQUtils.h is.
    ${PROJECT_DIR}/como/runtime/rpc/ZeroMQ
    ${PROJECT_DIR}/como/runtime/rpc
    ${PROJECT_DIR}/como/runtime)

if("$ENV{RPC_OVER_ZeroMQ_SUPPORT_Enable}" STREQUAL "enable")
    add_definitions(-DRPC_OVER_ZeroMQ_SUPPORT)
endif()

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_ZEROMQ_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntZeroMQ
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntZeroMQ comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntZeroMQ libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BUGHUNT_ZEROMQ_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntZeroMQ ${BUGHUNT_ZEROMQ_OBJ_DIR}/testBugHuntZeroMQ ${BIN_DIR})

install(FILES
    ${BUGHUNT_ZEROMQ_OBJ_DIR}/testBugHuntZeroMQ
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
