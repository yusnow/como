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

#include "jing/system/CStructUcred.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructUcred, Object, IStructUcred);

COMO_OBJECT_IMPL(CStructUcred);

ECode CStructUcred::Constructor(
    /* [in] */ Integer pid,
    /* [in] */ Integer uid,
    /* [in] */ Integer gid)
{
    mPid = pid;
    mUid = uid;
    mGid = gid;
    return NOERROR;
}

ECode CStructUcred::GetPid(
    /* [out] */ Integer* pid)
{
    VALIDATE_NOT_NULL(pid);
    *pid = mPid;
    return NOERROR;
}

ECode CStructUcred::GetUid(
    /* [out] */ Integer* uid)
{
    VALIDATE_NOT_NULL(uid);
    *uid = mUid;
    return NOERROR;
}

ECode CStructUcred::GetGid(
    /* [out] */ Integer* gid)
{
    VALIDATE_NOT_NULL(gid);
    *gid = mGid;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
