#=========================================================================
# Copyright (C) 2022 The C++ Component Model(COMO) Open Source Project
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

project(ClientDBusMonitorTest CXX)

set(CLIENT_SRC_DIR ${RPC_SRC_DIR}/clientMonitorDBus)
set(CLIENT_OBJ_DIR ${RPC_OBJ_DIR}/clientMonitorDBus)

include_directories(
    ./
    ${INC_DIR}
    ${CLIENT_OBJ_DIR}
    ${EXTERNAL_DIR}/circularbuffer
    ${EXTERNAL_DIR}/lwrb
    # What is asked over is the session bus, and both halves of it (asking and
    # answering) are written here, so the headers of it are asked for here too.
    /usr/include/dbus-1.0
    /usr/lib/x86_64-linux-gnu/dbus-1.0/include)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${CLIENT_OBJ_DIR}/RPCTestUnitMonitor.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_GTEST()

add_executable(testMonitorDBusCli
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testMonitorDBusCli comort.so dbus-1 ${GTEST_LIBS})
add_dependencies(testMonitorDBusCli RPCTestUnitMonitor gtest gtest_main)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -d ${CLIENT_OBJ_DIR}
        -metadata-so "${BIN_DIR}/RPCTestUnitMonitor.so"
    DEPENDS
        "${BIN_DIR}/RPCTestUnitMonitor.so"
        "$ENV{CDLC}")

COPY(testMonitorDBusCli ${CLIENT_OBJ_DIR}/testMonitorDBusCli ${BIN_DIR})

install(FILES
    ${CLIENT_OBJ_DIR}/testMonitorDBusCli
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
