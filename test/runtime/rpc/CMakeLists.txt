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

project(test-rpc CXX)

set(RPC_SRC_DIR ${RUNTIME_SRC_DIR}/rpc)
set(RPC_OBJ_DIR ${RUNTIME_OBJ_DIR}/rpc)

add_subdirectory(component)
add_subdirectory(client)
add_subdirectory(service)
# Not a channel test: the objects of the component, made and called in this
# process. It needs no service and no ZeroMQ, so it runs everywhere.
add_subdirectory(localObject)

if("$ENV{RPC_OVER_ZeroMQ_SUPPORT_Enable}" STREQUAL "enable")
    add_subdirectory(clientZMQ)
    add_subdirectory(clientZMQConcurrent)
    add_subdirectory(clientZMQObjectLeak)
    add_subdirectory(serviceZMQ)
    add_subdirectory(testZMQ)
    add_subdirectory(clientMonitor)
    add_subdirectory(RedundantComputing)
    add_subdirectory(serviceZMQ_remote_speed)
    add_subdirectory(clientZMQ_remote_speed)
    # A coclass that says it is to be watched, and one that says nothing of the
    # kind: what the two of them leave behind is what the constant of a coclass
    # is asked about, and no other .cdl of the project declares one.
    add_subdirectory(componentMonitorZMQ)
    add_subdirectory(serviceMonitorZMQ)
    add_subdirectory(clientMonitorZMQ)
    # The same monitor, asked over the session bus instead of over a channel:
    # what is asked and what is answered are signals, and no peer process is
    # needed to ask. It uses the component above for what it writes down.
    add_subdirectory(clientMonitorDBus)
    # A sustained run of many services and many callers, driven by a script and
    # by a seed. Not collected by runAllTests.sh (it is not named test*).
    add_subdirectory(stressRpc)
endif()
