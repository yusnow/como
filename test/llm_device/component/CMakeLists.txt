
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

# The capabilities of one consumer device, as a component: what the agent in
# test/llm_device/agent is given to discover, understand and call.

project(DeviceCapability CXX)

set(DEVICE_SRC_DIR ${PROJECT_DIR}/test/llm_device/component)
set(DEVICE_OBJ_DIR ${TEST_OBJ_DIR}/llm_device/component)

include_directories(
    ./
    ${INC_DIR}
    ${DEVICE_OBJ_DIR})

set(SOURCES
    DeviceCapabilityImpl.cpp)

set(GENERATED_SOURCES
    ${DEVICE_OBJ_DIR}/_cdlc_generated_all.cpp)

IMPORT_LIBRARY(comort.so)

add_library(DeviceCapability
    SHARED
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(DeviceCapability comort.so)
add_dependencies(DeviceCapability comort)

file(GLOB COMPONENT_CDL_SOURCES CONFIGURE_DEPENDS "${DEVICE_SRC_DIR}/*.cdl")

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-component
        -i "${DEVICE_SRC_DIR}"
        -d ${DEVICE_OBJ_DIR}
        -c "${DEVICE_SRC_DIR}/DeviceCapability.cdl"
    DEPENDS
        ${COMPONENT_CDL_SOURCES}
        "$ENV{CDLC}")

COPY(DeviceCapability ${DEVICE_OBJ_DIR}/DeviceCapability.so ${BIN_DIR})

install(FILES
    ${DEVICE_OBJ_DIR}/DeviceCapability.so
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
