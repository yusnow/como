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

#ifndef JING_SYSTEM_CSTRUCTPASSWD_H_
#define JING_SYSTEM_CSTRUCTPASSWD_H_

#include "jing.system.IStructPasswd.h"
#include "_jing_system_CStructPasswd.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructPasswd), public Object, public IStructPasswd {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const String& pw_name,
        /* [in] */ Integer pw_uid,
        /* [in] */ Integer pw_gid,
        /* [in] */ const String& pw_dir,
        /* [in] */ const String& pw_shell);

    ECode GetName(
        /* [out] */ String* name) override;

    ECode GetUid(
        /* [out] */ Integer* uid) override;

    ECode GetGid(
        /* [out] */ Integer* gid) override;

    ECode GetDir(
        /* [out] */ String* dir) override;

    ECode GetShell(
        /* [out] */ String* shell) override;

private:
    /** User name. */
    String mName;

    /** User ID. */
    Integer mUid;

    /** Group ID. */
    Integer mGid;

    /** Initial working directory. */
    String mDir;

    /** Program to use as shell. */
    String mShell;
};

}  // namespace system
}  // namespace jing

#endif  // JING_SYSTEM_CSTRUCTPASSWD_H_
