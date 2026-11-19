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

project(ReflectDriven CXX)

set(BUGHUNT_REFLECTDRIVEN_OBJ_DIR ${BUGHUNT_OBJ_DIR}/reflectdriven)
set(LIBCORE_META_DIR ${BUGHUNT_REFLECTDRIVEN_OBJ_DIR}/libcore)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_META_DIR}
    ${PROJECT_DIR}/como/runtime)

set(SOURCES
    main.cpp)

# The metadata of libcore, turned into the client stubs the cases call through:
# it is what gives the coclass ids and the interfaces without naming any of them
# by hand.
set(GENERATED_SOURCES
    ${LIBCORE_META_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testReflectDriven
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testReflectDriven comort.so libcore.so ${GTEST_LIBS})
# The metadata is read out of the library itself, so it has to be there first.
add_dependencies(testReflectDriven libcore build_libcore)

add_custom_command(
    OUTPUT
        ${LIBCORE_META_DIR}/libcore.cpp
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_META_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testReflectDriven ${BUGHUNT_REFLECTDRIVEN_OBJ_DIR}/testReflectDriven ${BIN_DIR})

install(FILES
    ${BUGHUNT_REFLECTDRIVEN_OBJ_DIR}/testReflectDriven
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
