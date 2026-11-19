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

project(BugHuntConcurrency CXX)

set(BUGHUNT_CONCURRENCY_OBJ_DIR ${BUGHUNT_OBJ_DIR}/concurrency)

include_directories(
    ./
    ${INC_DIR}
    ${BUGHUNT_CONCURRENCY_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_CONCURRENCY_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntConcurrency
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntConcurrency comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntConcurrency libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BUGHUNT_CONCURRENCY_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntConcurrency ${BUGHUNT_CONCURRENCY_OBJ_DIR}/testBugHuntConcurrency ${BIN_DIR})

install(FILES
    ${BUGHUNT_CONCURRENCY_OBJ_DIR}/testBugHuntConcurrency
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
