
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

project(BugHuntInvokePool CXX)

set(BUGHUNT_INVOKEPOOL_OBJ_DIR ${BUGHUNT_OBJ_DIR}/invokepool)

# ThreadPoolChannelInvoke is not exported from comort.so, so it is compiled
# into this test from the runtime source - the way test/runtime/util does it
# with the source of MemPool and mutex. What is tested is that source.
include_directories(
    ./
    ${INC_DIR}
    ${PROJECT_DIR}/como/runtime
    ${PROJECT_DIR}/como/runtime/util
    ${PROJECT_DIR}/como/runtime/rpc
    ${BUGHUNT_INVOKEPOOL_OBJ_DIR})

set(SOURCES
    main.cpp
    ${PROJECT_DIR}/como/runtime/rpc/ThreadPoolChannelInvoke.cpp)

# The runtime source above carries statics of its own - ThreadPoolChannelInvoke
# ::mWorkerList is one - and comort.so has the very same statics. Where nothing
# is hidden, which is every tree built without -fvisibility=hidden, the copy in
# this executable is the one the dynamic linker gives the library as well, so
# the one object is registered to be destroyed twice: once by this executable
# and once when the library is unloaded, and the second destruction walks a
# list that is gone. Making the copy that is compiled in here invisible to the
# dynamic linker leaves each with its own, which is what the trees that hide
# everything have always had.
set_source_files_properties(
    ${PROJECT_DIR}/como/runtime/rpc/ThreadPoolChannelInvoke.cpp
    PROPERTIES COMPILE_FLAGS "-fvisibility=hidden")

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testBugHuntInvokePool
    ${SOURCES})
target_link_libraries(testBugHuntInvokePool comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testBugHuntInvokePool libtest)

COPY(testBugHuntInvokePool ${BUGHUNT_INVOKEPOOL_OBJ_DIR}/testBugHuntInvokePool ${BIN_DIR})

install(FILES
    ${BUGHUNT_INVOKEPOOL_OBJ_DIR}/testBugHuntInvokePool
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
