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

#include "jing/system/CStructTimeval.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructTimeval, Object, IStructTimeval);

COMO_OBJECT_IMPL(CStructTimeval);

ECode CStructTimeval::Constructor(
    /* [in] */ Long tv_sec,
    /* [in] */ Long tv_usec)
{
    mSec = tv_sec;
    mUsec = tv_usec;
    return NOERROR;
}

ECode CStructTimeval::GetSec(
    /* [out] */ Long* sec)
{
    VALIDATE_NOT_NULL(sec);
    *sec = mSec;
    return NOERROR;
}

ECode CStructTimeval::GetUsec(
    /* [out] */ Long* usec)
{
    VALIDATE_NOT_NULL(usec);
    *usec = mUsec;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
