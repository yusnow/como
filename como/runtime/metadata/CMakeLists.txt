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

project(libmetadata CXX)

include_directories(
    ../)

set(LIBMETADATA_SOURCES
    MetadataSerializer.cpp)

add_library(metadata STATIC
    ${LIBMETADATA_SOURCES})

# The host tools are linked against this library on its own: they get neither
# the runtime util library, where the Logger lives, nor EasyLogger, which util
# is built on. The logs are compiled out there (Logger_D expands to nothing),
# and are kept everywhere the Logger is available.
if($ENV{PRODUCT} STREQUAL comotools)
    target_compile_definitions(metadata PRIVATE DISABLE_LOGGER)
endif()
