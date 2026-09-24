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

project(ArraysTest CXX)

set(LIBCORE_COMO_UTIL_ARRAYS_SRC_DIR ${LIBCORE_COMO_UTIL_SRC_DIR}/arrays)
set(LIBCORE_COMO_UTIL_ARRAYS_OBJ_DIR ${LIBCORE_COMO_UTIL_OBJ_DIR}/arrays)

# como::util::Arrays is a plain C++ class of static members rather than a
# coclass, so this one needs libcore's own headers and the interfaces generated
# into the libcore object directory. No cdlc client stub is generated, because
# no coclass of its own is involved.
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/libcore/src)

set(SOURCES
    main.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testArrays
    ${SOURCES})
target_link_libraries(testArrays comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testArrays libtest)

COPY(testArrays ${LIBCORE_COMO_UTIL_ARRAYS_OBJ_DIR}/testArrays ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_UTIL_ARRAYS_OBJ_DIR}/testArrays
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
