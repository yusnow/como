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

project(BufferedWriterTest CXX)

set(LIBCORE_COMO_IO_BW_SRC_DIR ${LIBCORE_COMO_IO_SRC_DIR}/bufferedwriter)
set(LIBCORE_COMO_IO_BW_OBJ_DIR ${LIBCORE_COMO_IO_OBJ_DIR}/bufferedwriter)

# Besides CBufferedWriter, which is reached through its coclass, this test
# checks the line.separator system property through como::core::System.
# como::core::System is a plain C++ class rather than a coclass, so libcore's
# own headers (libcore/inc) and the interfaces generated into the libcore
# object directory are needed as well.
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/libcore/src
    ${LIBCORE_COMO_IO_BW_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_IO_BW_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBufferedWriter
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBufferedWriter comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBufferedWriter libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_IO_BW_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBufferedWriter ${LIBCORE_COMO_IO_BW_OBJ_DIR}/testBufferedWriter ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_IO_BW_OBJ_DIR}/testBufferedWriter
    DESTINATION ${BIN_DIR}
    PERMISSIONS
        OWNER_READ
        OWNER_WRITE
        OWNER_EXECUTE
        GROUP_READ
        GROUP_WRITE
        GROUP_EXECUTE
        WORLD_READ
        WORLD_WRITE
        WORLD_EXECUTE)
