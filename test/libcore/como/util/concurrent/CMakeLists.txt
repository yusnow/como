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

set(LIBCORE_COMO_UTIL_CONCURRENT_SRC_DIR ${LIBCORE_COMO_UTIL_SRC_DIR}/concurrent)
set(LIBCORE_COMO_UTIL_CONCURRENT_OBJ_DIR ${LIBCORE_COMO_UTIL_OBJ_DIR}/concurrent)

add_subdirectory(atomic)
add_subdirectory(blockingqueue)
add_subdirectory(linkedblockingdeque)
add_subdirectory(phaser)
add_subdirectory(executor)
add_subdirectory(copyonwrite)
add_subdirectory(skiplist)
add_subdirectory(soak)
add_subdirectory(concurrenthashmap)
add_subdirectory(reentrantlock)
add_subdirectory(readwritelock)
add_subdirectory(stampedlock)
add_subdirectory(semaphore)
add_subdirectory(synchronousqueue)
add_subdirectory(priorityblockingqueue)
add_subdirectory(timeunit)
add_subdirectory(random)
add_subdirectory(concurrentlinkeddeque)
add_subdirectory(arrayblockingqueue)
add_subdirectory(delayqueue)
add_subdirectory(linkedtransferqueue)
add_subdirectory(concurrentlinkedqueue)
add_subdirectory(skiplistmap)
add_subdirectory(countdownlatch)
add_subdirectory(cyclicbarrier)
add_subdirectory(exchanger)
