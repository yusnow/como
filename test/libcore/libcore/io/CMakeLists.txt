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

project(NioBufferIteratorTest CXX)

set(LIBCORE_LIBCORE_IO_SRC_DIR ${LIBCORE_LIBCORE_SRC_DIR}/io)
set(LIBCORE_LIBCORE_IO_OBJ_DIR ${LIBCORE_LIBCORE_OBJ_DIR}/io)
set(LIBCORE_DIR ${PROJECT_DIR}/libcore)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_DIR}/inc
    ${LIBCORE_LIBCORE_IO_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_LIBCORE_IO_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testNioBufferIterator
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testNioBufferIterator comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testNioBufferIterator libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_LIBCORE_IO_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testNioBufferIterator ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testNioBufferIterator ${BIN_DIR})

install(FILES
    ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testNioBufferIterator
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

add_executable(testIoBridge
    IoBridgeTest.cpp
    ${GENERATED_SOURCES})
target_link_libraries(testIoBridge comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testIoBridge libtest)

COPY(testIoBridge ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testIoBridge ${BIN_DIR})

install(FILES
    ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testIoBridge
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

add_executable(testLinux
    LinuxTest.cpp
    ${GENERATED_SOURCES})
target_link_libraries(testLinux comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testLinux libtest)

COPY(testLinux ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testLinux ${BIN_DIR})

install(FILES
    ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testLinux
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

add_executable(testStreams
    StreamsTest.cpp
    ${GENERATED_SOURCES})
target_link_libraries(testStreams comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testStreams libtest)

COPY(testStreams ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testStreams ${BIN_DIR})

install(FILES
    ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testStreams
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

add_executable(testIoUtils
    IoUtilsTest.cpp
    ${GENERATED_SOURCES})
target_link_libraries(testIoUtils comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testIoUtils libtest)

COPY(testIoUtils ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testIoUtils ${BIN_DIR})

install(FILES
    ${LIBCORE_LIBCORE_IO_OBJ_DIR}/testIoUtils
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
