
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

# An agent that comes to a device it has never seen and is given nothing but
# a way to ask what the device can do: it discovers the capabilities through
# reflection, understands them from what the metadata says, makes the calls
# itself, and is asked to keep the device's runtime as it found it.
#
#   component/  the device: one component with the capabilities of a consumer
#               device, written in CDL as any other component would be
#   agent/      the agent: an MCP-shaped bridge over COMO reflection, and the
#               things asked of the device through it

add_subdirectory(component)
add_subdirectory(agent)
