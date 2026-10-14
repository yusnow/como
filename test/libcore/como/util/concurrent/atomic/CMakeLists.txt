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

set(LIBCORE_COMO_UTIL_CONCURRENT_ATOMIC_SRC_DIR ${LIBCORE_COMO_UTIL_CONCURRENT_SRC_DIR}/atomic)
set(LIBCORE_COMO_UTIL_CONCURRENT_ATOMIC_OBJ_DIR ${LIBCORE_COMO_UTIL_CONCURRENT_OBJ_DIR}/atomic)

add_subdirectory(atomicboolean)
add_subdirectory(atomicreference)
add_subdirectory(atomicinteger)
add_subdirectory(atomiclong)
add_subdirectory(longadder)
add_subdirectory(stampedreference)
add_subdirectory(markablereference)
add_subdirectory(doubleadder)
add_subdirectory(integerarray)
add_subdirectory(longarray)
add_subdirectory(referencearray)
