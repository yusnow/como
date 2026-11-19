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

project(ThreadLocalRandomTest CXX)

set(LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_SRC_DIR ${LIBCORE_COMO_UTIL_CONCURRENT_SRC_DIR}/random)
set(LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_OBJ_DIR ${LIBCORE_COMO_UTIL_CONCURRENT_OBJ_DIR}/random)

include_directories(
    ./
    # The class itself, which is not reached through metadata: the way in is
    # ThreadLocalRandom::GetCurrent(), and that is a C++ entry point.
    ../../../../../../libcore/inc
    ${INC_DIR}
    ${LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_LIBRARY(libentry.a)
IMPORT_LIBRARY(libtest.a)
IMPORT_GTEST()

add_executable(testThreadLocalRandom
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testThreadLocalRandom libentry.a libtest.a comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testThreadLocalRandom libentry libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testThreadLocalRandom ${LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_OBJ_DIR}/testThreadLocalRandom ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_UTIL_CONCURRENT_RANDOM_OBJ_DIR}/testThreadLocalRandom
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
