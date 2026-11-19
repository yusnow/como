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

project(PermissionTest CXX)

set(LIBCORE_COMO_SECURITY_PERMISSION_SRC_DIR ${LIBCORE_COMO_SECURITY_SRC_DIR}/permission)
set(LIBCORE_COMO_SECURITY_PERMISSION_OBJ_DIR ${LIBCORE_COMO_SECURITY_OBJ_DIR}/permission)

# The coclasses under test are the library's own (CPropertyPermission,
# CRuntimePermission, CPermissions), and what a client is handed for them is
# generated from the built metadata below - the same arrangement the cca,
# securerandom and permissions tests are built with.
include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_COMO_SECURITY_PERMISSION_OBJ_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${CMAKE_BINARY_DIR}/libcore/src)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_SECURITY_PERMISSION_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testPermission
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testPermission comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testPermission libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_SECURITY_PERMISSION_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testPermission ${LIBCORE_COMO_SECURITY_PERMISSION_OBJ_DIR}/testPermission ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_SECURITY_PERMISSION_OBJ_DIR}/testPermission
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
