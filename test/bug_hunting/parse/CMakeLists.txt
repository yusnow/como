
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

project(BugHuntParse CXX)

set(BUGHUNT_PARSE_OBJ_DIR ${BUGHUNT_OBJ_DIR}/parse)

# StringUtils and Base64 are plain C++ classes rather than coclasses, so this
# one needs libcore's own headers on top of the generated ones.
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/libcore/src
    ${BUGHUNT_PARSE_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_PARSE_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntParse
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntParse comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntParse libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BUGHUNT_PARSE_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntParse ${BUGHUNT_PARSE_OBJ_DIR}/testBugHuntParse ${BIN_DIR})

install(FILES
    ${BUGHUNT_PARSE_OBJ_DIR}/testBugHuntParse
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
