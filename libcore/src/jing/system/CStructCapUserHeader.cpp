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

#include "jing/system/CStructCapUserHeader.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructCapUserHeader, Object, IStructCapUserHeader);

COMO_OBJECT_IMPL(CStructCapUserHeader);

ECode CStructCapUserHeader::Constructor(
    /* [in] */ Integer ver,
    /* [in] */ Integer pid)
{
    mVersion = ver;
    mPid = pid;
    return NOERROR;
}

ECode CStructCapUserHeader::GetVersion(
    /* [out] */ Integer* ver)
{
    VALIDATE_NOT_NULL(ver);
    *ver = mVersion;
    return NOERROR;
}

ECode CStructCapUserHeader::SetVersion(
    /* [in] */ Integer ver)
{
    mVersion = ver;
    return NOERROR;
}

ECode CStructCapUserHeader::GetPid(
    /* [out] */ Integer* pid)
{
    VALIDATE_NOT_NULL(pid);
    *pid = mPid;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
