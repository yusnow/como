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

#include "jing/system/CStructLinger.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructLinger, Object, IStructLinger);

COMO_OBJECT_IMPL(CStructLinger);

ECode CStructLinger::Constructor(
    /* [in] */ Integer l_onoff,
    /* [in] */ Integer l_linger)
{
    mOnoff = l_onoff;
    mLinger = l_linger;
    return NOERROR;
}

ECode CStructLinger::GetLinger(
    /* [out] */ Integer* linger)
{
    VALIDATE_NOT_NULL(linger);
    *linger = mLinger;
    return NOERROR;
}

ECode CStructLinger::GetOnoff(
    /* [out] */ Integer* onoff)
{
    VALIDATE_NOT_NULL(onoff);
    *onoff = mOnoff;
    return NOERROR;
}

ECode CStructLinger::IsOn(
    /* [out] */ Boolean* on)
{
    VALIDATE_NOT_NULL(on);
    *on = (mOnoff != 0);
    return NOERROR;
}

}  // namespace system
}  // namespace jing
