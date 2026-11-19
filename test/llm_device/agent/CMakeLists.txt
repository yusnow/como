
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

# The agent: an MCP-shaped bridge over COMO reflection, and what is asked of
# a consumer device through it. It is an ordinary functional test as far as
# the build and runAllTests.sh are concerned - quick, and no peers needed.

project(LlmDeviceAgent CXX)

set(DEVICE_AGENT_OBJ_DIR ${TEST_OBJ_DIR}/llm_device/agent)

include_directories(
    ./
    ${INC_DIR}
    ${DEVICE_AGENT_OBJ_DIR})

set(SOURCES
    main.cpp
    mcpbridge.cpp
    newbound.cpp)

# The prototypes cdlc writes for a component this bridge did not write: for
# every coclass, the New of every constructor it has. newbound.cpp names a
# dozen of them, and the client-mode libcore.cpp compiled beside it is what
# defines them (libcore.so does not export them in the trees built with
# visibility hidden) - the same thing any test outside libcore does to call a
# coclass's New.

set(GENERATED_SOURCES
    ${DEVICE_AGENT_OBJ_DIR}/libcore.cpp)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${DEVICE_AGENT_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

IMPORT_LIBRARY(comort.so)
IMPORT_GTEST()

add_executable(testLlmDevice
    ${SOURCES}
    ${GENERATED_SOURCES})

target_link_libraries(testLlmDevice comort.so ${GTEST_LIBS})
add_dependencies(testLlmDevice comort gtest gtest_main DeviceCapability libcore)

COPY(testLlmDevice ${DEVICE_AGENT_OBJ_DIR}/testLlmDevice ${BIN_DIR})

# The same six tools over a pipe, so that anything able to run a child
# process can reach the device. Named without the "test" prefix on purpose:
# runAllTests.sh looks for ${OUT_PATH}/test/${TEST_NAME} matching -name 'test*',
# and this one is a server with nothing to assert - it is driven by whoever
# started it, which here means the agent in ../arkts.

add_executable(mcpDeviceServer
    mcpserver.cpp
    mcpbridge.cpp
    newbound.cpp
    ${GENERATED_SOURCES})

target_link_libraries(mcpDeviceServer comort.so)
add_dependencies(mcpDeviceServer comort DeviceCapability libcore)

COPY(mcpDeviceServer ${DEVICE_AGENT_OBJ_DIR}/mcpDeviceServer ${BIN_DIR})

install(FILES
    ${DEVICE_AGENT_OBJ_DIR}/testLlmDevice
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
