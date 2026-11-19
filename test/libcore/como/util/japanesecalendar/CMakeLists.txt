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

project(JapaneseImperialCalendarTest CXX)

set(LIBCORE_DIR ${PROJECT_DIR}/libcore)
set(LIBCORE_COMO_UTIL_JAPANESECALENDAR_OBJ_DIR
    ${LIBCORE_COMO_UTIL_OBJ_DIR}/japanesecalendar)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_DIR}/inc
    ${LIBCORE_COMO_UTIL_JAPANESECALENDAR_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_UTIL_JAPANESECALENDAR_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testJapaneseImperialCalendar
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testJapaneseImperialCalendar comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testJapaneseImperialCalendar libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_UTIL_JAPANESECALENDAR_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testJapaneseImperialCalendar
     ${LIBCORE_COMO_UTIL_JAPANESECALENDAR_OBJ_DIR}/testJapaneseImperialCalendar ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_UTIL_JAPANESECALENDAR_OBJ_DIR}/testJapaneseImperialCalendar
    DESTINATION ${BIN_DIR}
    PERMISSIONS
        OWNER_READ
        OWNER_WRITE
        OWNER_EXECUTE
        GROUP_READ
        GROUP_WRITE
        GROUP_EXECUTE
        WORLD_READ
        WORLD_EXECUTE
        WORLD_EXECUTE)
