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

set(CDL_OBJ_DIR ${RUNTIME_OBJ_DIR}/cdl)
set(CDL_SRC_DIR ${RUNTIME_SRC_DIR}/cdl)

include_directories(
    ../
    ../type
    ../util
    ${INC_DIR})

set(GENERATED_SOURCES
    ${CDL_OBJ_DIR}/comouuids.cpp
    ${CDL_OBJ_DIR}/MetadataWrapper.cpp)

add_library(cdl STATIC
    ${GENERATED_SOURCES})

# What the runtime's metadata is generated from: the .cdl files beside the one
# named below (every one of them, the includes as well) and cdlc itself. Without
# this the metadata is written once, and a change to a .cdl then silently does
# not happen.
file(GLOB COMPONENT_CDL_SOURCES CONFIGURE_DEPENDS "${CDL_SRC_DIR}/*.cdl")

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-runtime
        -d "${CDL_OBJ_DIR}"
        -i "${CDL_SRC_DIR}"
        -c "${CDL_SRC_DIR}/comort.cdl"
    COMMAND
        "${CMAKE_COMMAND}"
        -E copy ${CDL_OBJ_DIR}/_comointfs.h ${INC_DIR}
    DEPENDS
        ${COMPONENT_CDL_SOURCES}
        "$ENV{CDLC}")

# The header above is handed out by the command that generates it, so it only
# reaches $INC_DIR when that command runs - and it does not run again once its
# outputs are there. A tree whose inc directory was emptied would then compile
# nothing that includes comoapi.h. Put what a build before has already written
# back where the compiles look for it, while the tree is configured.
if (EXISTS ${CDL_OBJ_DIR}/_comointfs.h)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            ${CDL_OBJ_DIR}/_comointfs.h ${INC_DIR}
        ERROR_QUIET)
endif()
