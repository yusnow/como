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

project(SecurityCcaTest CXX)

set(LIBCORE_COMO_SECURITY_CCA_SRC_DIR ${LIBCORE_COMO_SECURITY_SRC_DIR}/cca)
set(LIBCORE_COMO_SECURITY_CCA_OBJ_DIR ${LIBCORE_COMO_SECURITY_OBJ_DIR}/cca)

# The last two: the classes under test are the library's own (InstanceFactory,
# Providers, ProviderList, Instance), which live in libcore/inc and are not part
# of what a client is handed; and the faces they work through - IProvider,
# IProviderService, ISecureRandomSpi - are not served by any coclass, so the
# client-side generation below does not emit them, while the component-side one
# in the build tree does.
include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_COMO_SECURITY_CCA_OBJ_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${CMAKE_BINARY_DIR}/libcore/src)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_SECURITY_CCA_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testSecurityCca
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testSecurityCca comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testSecurityCca libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_SECURITY_CCA_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testSecurityCca ${LIBCORE_COMO_SECURITY_CCA_OBJ_DIR}/testSecurityCca ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_SECURITY_CCA_OBJ_DIR}/testSecurityCca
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
