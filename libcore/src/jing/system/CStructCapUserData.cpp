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

#include "jing/system/CStructCapUserData.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructCapUserData, Object, IStructCapUserData);

COMO_OBJECT_IMPL(CStructCapUserData);

ECode CStructCapUserData::Constructor(
    /* [in] */ Integer effective,
    /* [in] */ Integer permitted,
    /* [in] */ Integer inheritable)
{
    mEffective = effective;
    mPermitted = permitted;
    mInheritable = inheritable;
    return NOERROR;
}

ECode CStructCapUserData::GetEffective(
    /* [out] */ Integer* effective)
{
    VALIDATE_NOT_NULL(effective);
    *effective = mEffective;
    return NOERROR;
}

ECode CStructCapUserData::GetPermitted(
    /* [out] */ Integer* permitted)
{
    VALIDATE_NOT_NULL(permitted);
    *permitted = mPermitted;
    return NOERROR;
}

ECode CStructCapUserData::GetInheritable(
    /* [out] */ Integer* inheritable)
{
    VALIDATE_NOT_NULL(inheritable);
    *inheritable = mInheritable;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
