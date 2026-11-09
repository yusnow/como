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

project(ScannerTest CXX)

set(LIBCORE_COMO_UTIL_SCANNER_OBJ_DIR ${LIBCORE_COMO_UTIL_OBJ_DIR}/scanner)

include_directories(
    ./
    ${INC_DIR}
    ${CMAKE_BINARY_DIR}/system/entrypoint
    ${PROJECT_DIR}/libcore/inc)

set(SOURCES
    main.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_LIBRARY(libtest.a)
IMPORT_GTEST()

add_executable(testScanner
    ${SOURCES})
target_link_libraries(testScanner comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testScanner libcore libtest)

COPY(testScanner ${LIBCORE_COMO_UTIL_SCANNER_OBJ_DIR}/testScanner ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_UTIL_SCANNER_OBJ_DIR}/testScanner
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
