//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

#include "libcore/io/CSocketOptions.h"

namespace libcore {
namespace io {

// Every selector is a constant on the interface, so there is nothing to do
// here beyond the identity by which the object is made.
COMO_INTERFACE_IMPL_1(CSocketOptions, Object, ISocketOptions);

COMO_OBJECT_IMPL(CSocketOptions);

}  // namespace io
}  // namespace libcore
