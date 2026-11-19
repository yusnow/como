
#=========================================================================
# Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

project(BugHuntRPC CXX)

set(BUGHUNT_RPC_OBJ_DIR ${BUGHUNT_OBJ_DIR}/rpc)

include_directories(
    ./
    ${INC_DIR}
    ${BUGHUNT_RPC_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_RPC_OBJ_DIR}/RPCTestUnit.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libservicemanager.so)
IMPORT_GTEST()

add_executable(testBugHuntRPC
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntRPC comort.so libservicemanager.so ${GTEST_LIBS})
add_dependencies(testBugHuntRPC RPCTestUnit libservicemanager gtest gtest_main)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -d ${BUGHUNT_RPC_OBJ_DIR}
        -metadata-so "${BIN_DIR}/RPCTestUnit.so"
    DEPENDS
        "${BIN_DIR}/RPCTestUnit.so"
        "$ENV{CDLC}")

COPY(testBugHuntRPC ${BUGHUNT_RPC_OBJ_DIR}/testBugHuntRPC ${BIN_DIR})

install(FILES
    ${BUGHUNT_RPC_OBJ_DIR}/testBugHuntRPC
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
