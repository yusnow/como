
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

project(BugHuntReflect CXX)

set(BUGHUNT_REFLECT_OBJ_DIR ${BUGHUNT_OBJ_DIR}/reflect)

include_directories(
    ./
    ${INC_DIR}
    ${BUGHUNT_REFLECT_OBJ_DIR}
    ${PROJECT_DIR}/como/runtime)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${BUGHUNT_REFLECT_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntReflect
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntReflect comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntReflect libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${BUGHUNT_REFLECT_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testBugHuntReflect ${BUGHUNT_REFLECT_OBJ_DIR}/testBugHuntReflect ${BIN_DIR})

install(FILES
    ${BUGHUNT_REFLECT_OBJ_DIR}/testBugHuntReflect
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
