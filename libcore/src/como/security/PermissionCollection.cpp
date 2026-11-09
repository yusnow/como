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

#include "como/security/PermissionCollection.h"

namespace como {
namespace security {

COMO_INTERFACE_IMPL_1(PermissionCollection, SyncObject, IPermissionCollection);

ECode PermissionCollection::SetReadOnly()
{
    // java's setReadOnly marks the collection so that what is added from now
    // on is refused (B261).
    mReadOnly = true;
    return NOERROR;
}

ECode PermissionCollection::IsReadOnly(
    /* [out] */ Boolean& readonly)
{
    // java's isReadOnly answers false until setReadOnly is called (B261 -
    // this one answered true always, which made every collection look
    // read-only and nothing look like what it was).
    readonly = mReadOnly;
    return NOERROR;
}

}  // namespace security
}  // namespace como
