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

set(TEST_SRC_DIR ${PROJECT_DIR}/test)
set(TEST_OBJ_DIR ${OBJ_DIR}/test)

add_subdirectory(compiler)
add_subdirectory(compiler_extra)
add_subdirectory(runtime)
add_subdirectory(libtest)
add_subdirectory(entrypoint)
add_subdirectory(support)
add_subdirectory(property)
add_subdirectory(libcore)
add_subdirectory(ComplexTest)
add_subdirectory(bug_hunting)
add_subdirectory(bench)
add_subdirectory(llm_device)

# The soak test is not one of the functional tests, and it is not built with
# them: it is built only when COMO_WITH_STRESS_TEST is set, which is what
# tools/runStressTest.sh does. It needs the RPC support, because half of what
# it does is calls that go to another process.
if("$ENV{COMO_WITH_STRESS_TEST}" STREQUAL "enable")
    if("$ENV{COMO_WITH_RPC}" STREQUAL "rpc")
        add_subdirectory(stress)
    else()
        message(WARNING "COMO_WITH_STRESS_TEST is set but COMO_WITH_RPC is not "
                        "rpc: the soak test is left out")
    endif()
endif()
