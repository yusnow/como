//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#ifndef COMO_SECURITY_PERMISSIONS_H_
#define COMO_SECURITY_PERMISSIONS_H_

#include "como/security/PermissionCollection.h"
#include "como.io.ISerializable.h"
#include "como.util.IEnumeration.h"
#include "como.security.IPermission.h"

#include <vector>

using como::io::ISerializable;
using como::util::IEnumeration;

namespace como {
namespace security {

class COM_PUBLIC Permissions
    : public PermissionCollection
    , public ISerializable
{
public:
    COMO_INTERFACE_DECL();

    ECode Add(
        /* [in] */ IPermission* permission) override;

    ECode Implies(
        /* [in] */ IPermission* permission,
        /* [out] */ Boolean& result) override;

    ECode GetElements(
        /* [out] */ AutoPtr<IEnumeration>& elements) override;

private:
    // What was added, held whole: java's Permissions groups them by their
    // kind and answers implies by asking every group; the group here is one,
    // and what one of them says goes for the whole (B261).
    std::vector<AutoPtr<IPermission>> mHeld;
};

}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_PERMISSIONS_H_
