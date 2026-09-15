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

#ifndef JING_SYSTEM_CSTRUCTUCRED_H_
#define JING_SYSTEM_CSTRUCTUCRED_H_

#include "jing.system.IStructUcred.h"
#include "_jing_system_CStructUcred.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructUcred), public Object, public IStructUcred {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Integer pid,
        /* [in] */ Integer uid,
        /* [in] */ Integer gid);

    ECode GetPid(
        /* [out] */ Integer* pid) override;

    ECode GetUid(
        /* [out] */ Integer* uid) override;

    ECode GetGid(
        /* [out] */ Integer* gid) override;

private:
    Integer mPid;
    Integer mUid;
    Integer mGid;
};

}  // namespace system
}  // namespace jing

#endif  // JING_SYSTEM_CSTRUCTUCRED_H_
