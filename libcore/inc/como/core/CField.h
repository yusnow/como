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

#ifndef __COMO_CORE_CFIELD_H__
#define __COMO_CORE_CFIELD_H__

#include "_como_core_CField.h"
#include "como/core/Field.h"

namespace como {
namespace core {

/**
 * The field of a type a component hands over the boundary, a Field the
 * metadata can name and CreateObject can build.
 */
Coclass(CField)
    , public Field
{
public:
    COMO_OBJECT_DECL();
};

} // namespace core
} // namespace como

#endif // __COMO_CORE_CFIELD_H__
