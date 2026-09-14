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

#ifndef __COMO_CORE_CMETHOD_H__
#define __COMO_CORE_CMETHOD_H__

#include "_como_core_CMethod.h"
#include "como/core/Method.h"

namespace como {
namespace core {

/**
 * The method of a type a component hands over the boundary, a Method the
 * metadata can name and CreateObject can build.
 */
Coclass(CMethod)
    , public Method
{
public:
    COMO_OBJECT_DECL();
};

} // namespace core
} // namespace como

#endif // __COMO_CORE_CMETHOD_H__
