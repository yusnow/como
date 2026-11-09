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

#ifndef COMO_SECURITY_PERMISSIONCOLLECTION_H_
#define COMO_SECURITY_PERMISSIONCOLLECTION_H_

#include "como/core/SyncObject.h"
#include "como.security.IPermissionCollection.h"

using como::core::SyncObject;

namespace como {
namespace security {

class COM_PUBLIC PermissionCollection
    : public SyncObject
    , public IPermissionCollection
{
public:
    COMO_INTERFACE_DECL();

    ECode SetReadOnly() override;

    ECode IsReadOnly(
        /* [out] */ Boolean& readonly) override;

protected:
    // Whether what is added from now on is refused, the way java's
    // PermissionCollection keeps it: false until setReadOnly is called
    // (B261 - this one answered true always).
    Boolean mReadOnly = false;
};

}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_PERMISSIONCOLLECTION_H_
