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

project(BugHuntMemory CXX)

set(BUGHUNT_MEMORY_OBJ_DIR ${BUGHUNT_OBJ_DIR}/memory)

# Memory is a plain C++ class of libcore, not a component: nothing of it is
# exported by libcore.so, so the source is put together with the test (the same
# way testMempool is built).
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/libcore/inc
    ${OBJ_DIR}/system/entrypoint
    ${BUGHUNT_MEMORY_OBJ_DIR})

set(SOURCES
    main.cpp
    ${PROJECT_DIR}/libcore/src/libcore/io/Memory.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntMemory
    ${SOURCES})
target_link_libraries(testBugHuntMemory comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntMemory libtest)

COPY(testBugHuntMemory ${BUGHUNT_MEMORY_OBJ_DIR}/testBugHuntMemory ${BIN_DIR})

install(FILES
    ${BUGHUNT_MEMORY_OBJ_DIR}/testBugHuntMemory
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
