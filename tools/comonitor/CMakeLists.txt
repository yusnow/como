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

project(comonitor CXX)

set(COMONITOR_OBJ_DIR ${OBJ_DIR}/tools/comonitor)

include_directories(
    ./
    ${INC_DIR}
    # RuntimeMonitor.h asks for the buffers the monitor writes into, and those
    # are not headers of the runtime.
    ${EXTERNAL_DIR}/circularbuffer
    ${EXTERNAL_DIR}/lwrb
    # What is asked over is the session bus: the tool is one of the two halves
    # of that conversation (it asks on one connection and picks the answers up
    # on another), so the headers of it are asked for here.
    /usr/include/dbus-1.0
    /usr/lib/x86_64-linux-gnu/dbus-1.0/include)

set(SOURCES
    main.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libservicemanager.so)

add_executable(comonitor ${SOURCES})
target_link_libraries(comonitor comort.so libservicemanager.so dbus-1 pthread)
add_dependencies(comonitor comort libservicemanager)

COPY(comonitor ${COMONITOR_OBJ_DIR}/comonitor ${BIN_DIR})

install(FILES
    ${COMONITOR_OBJ_DIR}/comonitor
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
