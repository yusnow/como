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

project(Base64Test CXX)

set(LIBCORE_COMO_UTIL_BASE64_SRC_DIR ${LIBCORE_COMO_UTIL_SRC_DIR}/base64)
set(LIBCORE_COMO_UTIL_BASE64_OBJ_DIR ${LIBCORE_COMO_UTIL_OBJ_DIR}/base64)

# Unlike the other libcore tests this one drives como::util::Base64, which is a
# plain C++ class rather than a coclass, so it needs libcore's own headers
# (libcore/inc) and the interfaces generated into the libcore object directory.
# No cdlc client stub is generated, because no coclass is involved.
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

add_executable(testBase64
    ${SOURCES})
target_link_libraries(testBase64 comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBase64 libtest)

COPY(testBase64 ${LIBCORE_COMO_UTIL_BASE64_OBJ_DIR}/testBase64 ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_UTIL_BASE64_OBJ_DIR}/testBase64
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
