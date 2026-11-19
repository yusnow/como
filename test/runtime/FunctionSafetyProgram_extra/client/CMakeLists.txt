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

project(FunctionSafetyProgram2-client CXX)

set(CLIENT_SRC_DIR ${FunctionSafetyProgram_EX_SRC_DIR}/client)
set(CLIENT_OBJ_DIR ${FunctionSafetyProgram_EX_OBJ_DIR}/client)

IMPORT_GTEST()

include_directories(
    ./
    ${INC_DIR}
    ${CLIENT_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${CLIENT_OBJ_DIR}/ExpiresTestUnit.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libservicemanager.so)

add_executable(testFSP2Cli
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testFSP2Cli comort.so libservicemanager.so ${GTEST_LIBS})
add_dependencies(testFSP2Cli ExpiresTestUnit libservicemanager gtest gtest_main)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${CLIENT_OBJ_DIR}
        -metadata-so "${BIN_DIR}/ExpiresTestUnit.so"
    DEPENDS
        "${BIN_DIR}/ExpiresTestUnit.so"
        "$ENV{CDLC}")

COPY(testFSP2Cli ${CLIENT_OBJ_DIR}/testFSP2Cli ${BIN_DIR})

install(FILES
    ${CLIENT_OBJ_DIR}/testFSP2Cli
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
