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

# What a caller can hand to every public method of libcore, taken from the
# metadata and nothing else, whether or not the code behind it looks at what
# it was given. Each call is made in a child process of its own, so that a
# method that answers with the death of its caller does not stop the walk
# over the rest of them, and so that one that never answers at all is told
# apart from one that answers badly.

set(BUGHUNT_LIBCOREARGS_OBJ_DIR ${BUGHUNT_OBJ_DIR}/libcoreargs)
set(LIBCORE_META_DIR ${BUGHUNT_LIBCOREARGS_OBJ_DIR}/libcore)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_META_DIR}
    ${PROJECT_DIR}/como/runtime)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_META_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntLibcoreArgs
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntLibcoreArgs comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntLibcoreArgs libtest)

add_custom_command(
    OUTPUT
        ${LIBCORE_META_DIR}/libcore.cpp
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_META_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntLibcoreArgs ${BUGHUNT_LIBCOREARGS_OBJ_DIR}/testBugHuntLibcoreArgs ${BIN_DIR})

install(FILES
    ${BUGHUNT_LIBCOREARGS_OBJ_DIR}/testBugHuntLibcoreArgs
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
