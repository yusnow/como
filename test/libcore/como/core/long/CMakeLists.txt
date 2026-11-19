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

project(LongTest CXX)

set(LIBCORE_COMO_CORE_LONG_SRC_DIR ${LIBCORE_COMO_CORE_SRC_DIR}/long)
set(LIBCORE_COMO_CORE_LONG_OBJ_DIR ${LIBCORE_COMO_CORE_OBJ_DIR}/long)

# Besides the coclass, this test asks about the system properties through
# como::core::System, which is a plain C++ class rather than a coclass, so
# libcore's own headers are needed as well (as the print stream test does).
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/libcore/src
    ${LIBCORE_COMO_CORE_LONG_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_CORE_LONG_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testLong
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testLong comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testLong libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_CORE_LONG_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testLong ${LIBCORE_COMO_CORE_LONG_OBJ_DIR}/testLong ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_CORE_LONG_OBJ_DIR}/testLong
    DESTINATION ${BIN_DIR}
    PERMISSIONS
        OWNER_READ
        OWNER_WRITE
        OWNER_EXECUTE
        GROUP_READ
        GROUP_EXECUTE
        WORLD_READ
        WORLD_EXECUTE)
