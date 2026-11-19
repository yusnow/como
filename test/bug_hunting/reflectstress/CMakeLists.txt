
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

project(BugHuntReflectStress CXX)

set(BUGHUNT_REFLECTSTRESS_OBJ_DIR ${BUGHUNT_OBJ_DIR}/reflectstress)

# Two components are asked about: libcore, which is big enough that a walk
# over it is a walk over hundreds of coclasses, and ReflectionTestUnit, whose
# methods answer with what they were given. Each cdlc run writes its own
# _cdlc_generated_all.{h,cpp}, so the two have to go into different
# directories.
set(LIBCORE_META_DIR ${BUGHUNT_REFLECTSTRESS_OBJ_DIR}/libcore)
set(REFLUNIT_META_DIR ${BUGHUNT_REFLECTSTRESS_OBJ_DIR}/reflunit)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_META_DIR}
    ${REFLUNIT_META_DIR}
    ${PROJECT_DIR}/como/runtime)

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_META_DIR}/libcore.cpp
    ${REFLUNIT_META_DIR}/ReflectionTestUnit.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntReflectStress
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testBugHuntReflectStress comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntReflectStress libtest ReflectionTestUnit)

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

add_custom_command(
    OUTPUT
        ${REFLUNIT_META_DIR}/ReflectionTestUnit.cpp
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -d ${REFLUNIT_META_DIR}
        -metadata-so "${BIN_DIR}/ReflectionTestUnit.so"
    DEPENDS
        "${BIN_DIR}/ReflectionTestUnit.so"
        "$ENV{CDLC}")

COPY(testBugHuntReflectStress ${BUGHUNT_REFLECTSTRESS_OBJ_DIR}/testBugHuntReflectStress ${BIN_DIR})

install(FILES
    ${BUGHUNT_REFLECTSTRESS_OBJ_DIR}/testBugHuntReflectStress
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
