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

#ifndef __COMO_CORE_CCONSTRUCTOR_H__
#define __COMO_CORE_CCONSTRUCTOR_H__

#include "_como_core_CConstructor.h"
#include "como/core/Constructor.h"

namespace como {
namespace core {

/**
 * The constructor of a coclass a component hands over the boundary, a
 * Constructor the metadata can name and CreateObject can build.
 *
 * The method the metadata creates a CConstructor with is named
 * "Constructor", which the class Constructor can not declare for itself:
 * a member function spelled like its class is a constructor. It is
 * declared here, the only place the name is legal, and forwards to
 * Constructor::Init.
 */
Coclass(CConstructor)
    , public Constructor
{
public:
    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ IMetaConstructor* constructor,
        /* [in] */ IClass* declaringClass);
};

} // namespace core
} // namespace como

#endif // __COMO_CORE_CCONSTRUCTOR_H__
