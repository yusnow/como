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

project(servicemanager CXX)

set(SM_EXE_SRC_DIR ${SM_SRC_DIR}/exe/linux)
set(SM_EXE_OBJ_DIR ${SM_OBJ_DIR}/exe/linux)

if("$ENV{RPC_OVER_ZeroMQ_SUPPORT_Enable}" STREQUAL "enable")
    # ====== COMO Over ZeroMQ Support ======
    set(COMO_RUNTIME_DIR $ENV{ROOT}/como/runtime)
    set(RPC_ZeroMQ_INC
        ${EXTERNAL_DIR}/libcrc/include
        ${COMO_RUNTIME_DIR}
        ${COMO_RUNTIME_DIR}/rpc
        ${COMO_RUNTIME_DIR}/rpc/ZeroMQ
        ${EXTERNAL_DIR}/libzmq/include
    )
    # RpcOverZeroMQ.cpp only: everything of the runtime that is asked for
    # here comes out of comort.so. These sources used to be compiled into
    # this executable as well (and into libservicemanager.so), which gave
    # the process three copies of every static in them - and in a tree
    # without -fvisibility=hidden the copies are all preempted by the one
    # in comort.so, so the same static is constructed twice and its
    # destructor is registered twice: __cxa_finalize then frees the same
    # memory twice, see known-issues B21.
    set(RPC_ZeroMQ_SOURCES
        RpcOverZeroMQ.cpp
    )
    set(RPC_ZeroMQ_LIBS
        pthread
        ${EXTERNAL_DIR}/libzmq/build/lib/libzmq.a
    )
    set(RPC_ZeroMQ_DEFINITIONS -DRPC_OVER_ZeroMQ_SUPPORT)
    # ^^^^^^ COMO Over ZeroMQ Support ^^^^^^
else()
    set(RPC_ZeroMQ_INC "")
    set(RPC_ZeroMQ_SOURCES "")
    set(RPC_ZeroMQ_LIBS "")
    set(RPC_ZeroMQ_DEFINITIONS "")
endif()

include_directories(
    ./
    ${INC_DIR}
    ${SM_EXE_OBJ_DIR}
    /usr/include/dbus-1.0
    /usr/lib/x86_64-linux-gnu/dbus-1.0/include
    ${RPC_ZeroMQ_INC}
    ${EXTERNAL_DIR}/phxpaxos/export_como
    ${EXTERNAL_DIR}/phxpaxos/include
    # sm.h includes <ComoPhxFscp.h>, which is one of its own neighbours under
    # angle brackets: the directory itself has to be searched for that one to
    # be found, and the ZeroMQ side below already lists it for the same reason.
    ${EXTERNAL_DIR}/phxpaxos/include/phxpaxos
    ${EXTERNAL_DIR}/phxpaxos/third_party/leveldb/include
)

if("$ENV{RedundantComputing_SUPPORT_Enable}" STREQUAL "enable")
    set(PhxpaxosLib
        ${EXTERNAL_DIR}/phxpaxos/export_como/libPhxPaxosComo.a
        ${EXTERNAL_DIR}/phxpaxos/.lib/libphxpaxos.a
        ${EXTERNAL_DIR}/phxpaxos/third_party/leveldb/libleveldb.a
        ${EXTERNAL_DIR}/phxpaxos/third_party/protobuf/lib/libprotobuf.a
        ${EXTERNAL_DIR}/phxpaxos/third_party/gflags/lib/libgflags.a
    )
    set(PhxpaxosSrc "")

    # Whether the registry of services is kept in a paxos group instead of in
    # memory is the business of this support, and it is what the
    # RedundantComputing_SUPPORT blocks in ServiceManager.cpp ask. It used to
    # be COMO_FUNCTION_SAFETY - which is the timeout of a call, and has
    # nothing to say about where the registry of services is - and that macro
    # is defined for the whole build, which is where the redefinition warning
    # that got this line commented out came from. With the two of them apart,
    # a build with the timeouts in it no longer has to link the paxos
    # libraries to build servicemanager at all.
    set(Phxpaxos_DEFINITIONS -DRedundantComputing_SUPPORT)
else()
    set(PhxpaxosLib "")
    set(PhxpaxosSrc "")
    set(Phxpaxos_DEFINITIONS "")
endif()

set(SOURCES
    ServiceManager.cpp
    main.cpp
    ServiceManagerOptions.cpp
    ServiceManagerMonitor.cpp
    ${RPC_ZeroMQ_SOURCES}
    ${PhxpaxosSrc}
)

IMPORT_LIBRARY(comort.so)

add_definitions(-DCOMO_WITH_RPC ${RPC_ZeroMQ_DEFINITIONS} ${Phxpaxos_DEFINITIONS})

add_executable(servicemanager
    ${SOURCES})
target_link_libraries(servicemanager
    comort.so
    dbus-1
    pthread
    ${RPC_ZeroMQ_LIBS}
    ${PhxpaxosLib}
)
add_dependencies(servicemanager comort)

COPY(servicemanager ${SM_EXE_OBJ_DIR}/servicemanager ${BIN_DIR})

install(FILES
    ${SM_EXE_OBJ_DIR}/servicemanager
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

