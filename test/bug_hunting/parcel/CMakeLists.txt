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

project(BugHuntParcel CXX)

set(BUGHUNT_PARCEL_OBJ_DIR ${BUGHUNT_OBJ_DIR}/parcel)

include_directories(
    ./
    ${INC_DIR}
    ${BUGHUNT_PARCEL_OBJ_DIR})

set(SOURCES
    main.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_GTEST()

add_executable(testBugHuntParcel
    ${SOURCES})
target_link_libraries(testBugHuntParcel comort.so ${GTEST_LIBS})
add_dependencies(testBugHuntParcel libtest)

COPY(testBugHuntParcel ${BUGHUNT_PARCEL_OBJ_DIR}/testBugHuntParcel ${BIN_DIR})

install(FILES
    ${BUGHUNT_PARCEL_OBJ_DIR}/testBugHuntParcel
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
