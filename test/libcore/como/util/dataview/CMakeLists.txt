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

project(DataViewTest CXX)

set(LIBCORE_COMO_UTIL_DATAVIEW_SRC_DIR ${LIBCORE_COMO_UTIL_SRC_DIR}/dataview)
set(LIBCORE_COMO_UTIL_DATAVIEW_OBJ_DIR ${LIBCORE_COMO_UTIL_OBJ_DIR}/dataview)

include_directories(
    ./
    ${INC_DIR}
    # The C++ side of libcore: the ABI of a view, the unsigned readings of a
    # pattern, and the sixteen bits of a binary16 are of that side, and a
    # caller that shares memory with C++ uses them as C++ does.
    ${PROJECT_DIR}/libcore/inc
    ${LIBCORE_COMO_UTIL_DATAVIEW_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_UTIL_DATAVIEW_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testDataView
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testDataView comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testDataView libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_UTIL_DATAVIEW_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testDataView ${LIBCORE_COMO_UTIL_DATAVIEW_OBJ_DIR}/testDataView ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_UTIL_DATAVIEW_OBJ_DIR}/testDataView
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
