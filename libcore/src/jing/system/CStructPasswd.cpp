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

#include "jing/system/CStructPasswd.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructPasswd, Object, IStructPasswd);

COMO_OBJECT_IMPL(CStructPasswd);

ECode CStructPasswd::Constructor(
    /* [in] */ const String& pw_name,
    /* [in] */ Integer pw_uid,
    /* [in] */ Integer pw_gid,
    /* [in] */ const String& pw_dir,
    /* [in] */ const String& pw_shell)
{
    mName = pw_name;
    mUid = pw_uid;
    mGid = pw_gid;
    mDir = pw_dir;
    mShell = pw_shell;
    return NOERROR;
}

ECode CStructPasswd::GetName(
    /* [out] */ String* name)
{
    VALIDATE_NOT_NULL(name);
    *name = mName;
    return NOERROR;
}

ECode CStructPasswd::GetUid(
    /* [out] */ Integer* uid)
{
    VALIDATE_NOT_NULL(uid);
    *uid = mUid;
    return NOERROR;
}

ECode CStructPasswd::GetGid(
    /* [out] */ Integer* gid)
{
    VALIDATE_NOT_NULL(gid);
    *gid = mGid;
    return NOERROR;
}

ECode CStructPasswd::GetDir(
    /* [out] */ String* dir)
{
    VALIDATE_NOT_NULL(dir);
    *dir = mDir;
    return NOERROR;
}

ECode CStructPasswd::GetShell(
    /* [out] */ String* shell)
{
    VALIDATE_NOT_NULL(shell);
    *shell = mShell;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
