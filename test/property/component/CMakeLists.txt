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

project(PropertyTestUnit CXX)

set(COMPONENT_SRC_DIR ${PROPERTY_TEST_SRC_DIR}/component)
set(COMPONENT_OBJ_DIR ${PROPERTY_TEST_OBJ_DIR}/component)

include_directories(
    ./
    ${INC_DIR}
    # the interfaces libcore's headers include (como.core.ISynchronize.h and
    # the rest) are generated into the component entrypoint directory
    ${OBJ_DIR}/system/entrypoint
    ${COMPONENT_OBJ_DIR})

set(SOURCES
    CDataService.cpp)

set_source_files_properties(
    CDataService.cpp
    PROPERTIES
        OBJECT_DEPENDS "${COMPONENT_OBJ_DIR}/_como_test_property_CDataService.h")

set(GENERATED_SOURCES
    ${COMPONENT_OBJ_DIR}/_como_test_property_CDataService.cpp
    ${COMPONENT_OBJ_DIR}/PropertyTestUnitPub.cpp
    ${COMPONENT_OBJ_DIR}/MetadataWrapper.cpp)

IMPORT_LIBRARY(comort.so)

add_library(PropertyTestUnit
    SHARED
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(PropertyTestUnit comort.so)
add_dependencies(PropertyTestUnit comort)

file(GLOB COMPONENT_CDL_SOURCES CONFIGURE_DEPENDS "${COMPONENT_SRC_DIR}/*.cdl")

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-component
        -i "${COMPONENT_SRC_DIR}"
        -d ${COMPONENT_OBJ_DIR}
        -c "${COMPONENT_SRC_DIR}/PropertyTestUnit.cdl"
    DEPENDS
        ${COMPONENT_CDL_SOURCES}
        "$ENV{CDLC}")

COPY(PropertyTestUnit ${COMPONENT_OBJ_DIR}/PropertyTestUnit.so ${BIN_DIR})

install(FILES
    ${COMPONENT_OBJ_DIR}/PropertyTestUnit.so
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
