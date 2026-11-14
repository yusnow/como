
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

# Bug hunting: tests written to find bugs, not to show that there are none.
# They are ordinary functional tests as far as the build and runAllTests.sh
# are concerned - quick, and no peers needed - so they run with the rest.
#
# What is here:
#   core        the boundary of the text, the numbers, the bits and the uuids
#   collections the index, the element and the walk over a collection
#   parse       the text of a number, and the base64 of a block of bytes
#   lifecycle   the count of references, and what several threads make of it
#   uuid        the text a UUID is read from, whatever that text happens to be
#   metadata    the metadata of a component: changed, made up, or not there
#   load        a component got from a path, a file, a name, or let go of
#   concurrency what several threads ask of the runtime at the same time
#   invokepool the pool a call is handed to when a timeout is declared for it
#   soak        the same things over and over, for --duration seconds
#   parcel      the block of bytes a call is carried in, read back or refused
#   reflect     a method called through reflection, and what it is called with
#   reflectstress reflection asked for ten thousand times, in an order made
#               up by chance: every kind of parameter, every way of finding a
#               method, several threads, and what is left behind
#   rpc         a call made over RPC, and the service that answers taken away
#   nio         a buffer of bytes, its views, and the indexes given to them
#   rpcproto    the bytes of a request, and what the stub makes of them
#   monitor     what the runtime monitor shows a call was made with
#   util        what the runtime hands to a shell, and what it asks of /proc
#   zeromq      a request over the wire that is shorter than what it speaks of

set(BUGHUNT_OBJ_DIR ${TEST_OBJ_DIR}/bug_hunting)

add_subdirectory(core)
add_subdirectory(collections)
add_subdirectory(parse)
add_subdirectory(lifecycle)
add_subdirectory(uuid)
add_subdirectory(metadata)
add_subdirectory(load)
add_subdirectory(concurrency)
add_subdirectory(invokepool)
add_subdirectory(soak)
add_subdirectory(parcel)
add_subdirectory(reflect)
add_subdirectory(reflectstress)
add_subdirectory(libcoreargs)
add_subdirectory(stateful)
add_subdirectory(rpc)
add_subdirectory(nio)
add_subdirectory(rpcproto)
add_subdirectory(monitor)
add_subdirectory(monitorcmd)
add_subdirectory(util)
add_subdirectory(memory)

# Nothing here speaks ZeroMQ unless the transport was built with it, see
# test/runtime/rpc/CMakeLists.txt.
if("$ENV{RPC_OVER_ZeroMQ_SUPPORT_Enable}" STREQUAL "enable")
    add_subdirectory(zeromq)
    # Its own binary: what it asks about is a pool with no room left in it, and
    # a pool in that state is not one to leave behind for the cases after it.
    add_subdirectory(zmqworkerlist)
endif()

add_subdirectory(nullprobe)
add_subdirectory(reflectdriven)
