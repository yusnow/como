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

#include "como/security/Permissions.h"

#include <como/util/ElementEquals.h>
#include "como.security.IPermission.h"

#include <utility>

using como::io::IID_ISerializable;

namespace como {
namespace security {

COMO_INTERFACE_IMPL_1(Permissions, PermissionCollection, ISerializable);

ECode Permissions::Add(
    /* [in] */ IPermission* permission)
{
    if (nullptr == permission) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if (mReadOnly) {
        // java's add refuses a read-only collection with a SecurityException;
        // the family this tree answers with for "not permitted here" is the
        // unsupported one (B261).
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    mHeld.push_back(permission);
    return NOERROR;
}

ECode Permissions::Implies(
    /* [in] */ IPermission* permission,
    /* [out] */ Boolean& result)
{
    // java's implies asks every permission it holds and is satisfied by the
    // first one that says so (B261 - this one answered true for everything).
    result = false;
    for (AutoPtr<IPermission>& one : mHeld) {
        Boolean each = false;
        FAIL_RETURN(one->Implies(permission, each));
        if (each) {
            result = true;
            break;
        }
    }
    return NOERROR;
}

ECode Permissions::GetElements(
    /* [out] */ AutoPtr<IEnumeration>& elements)
{
    class _Enumeration
        : public SyncObject
        , public IEnumeration
    {
    public:
        _Enumeration(const std::vector<AutoPtr<IPermission>>& held)
            : mHeld(held)
        {}

        Integer AddRef(
            /* [in] */ HANDLE id) override
        {
            return Object::AddRef(id);
        }

        Integer Release(
            /* [in] */ HANDLE id) override
        {
            return Object::Release(id);
        }

        IInterface* Probe(
            /* [in] */ const InterfaceID& iid) override
        {
            if (iid == IID_IInterface) {
                return (IInterface*)(IEnumeration*)this;
            }
            else if (iid == como::util::IID_IEnumeration) {
                return (IEnumeration*)this;
            }
            return SyncObject::Probe(iid);
        }

        ECode GetInterfaceID(
            /* [in] */ IInterface* object,
            /* [out] */ InterfaceID& iid) override
        {
            if (object == (IInterface*)(IEnumeration*)this) {
                iid = como::util::IID_IEnumeration;
                return NOERROR;
            }
            return SyncObject::GetInterfaceID(object, iid);
        }

        ECode HasMoreElements(
            /* [out] */ Boolean& result) override
        {
            result = (mAt < (Integer)mHeld.size());
            return NOERROR;
        }

        ECode NextElement(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            if (mAt >= (Integer)mHeld.size()) {
                return como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
            }
            object = mHeld[mAt++];
            return NOERROR;
        }

    private:
        std::vector<AutoPtr<IPermission>> mHeld;
        Integer mAt = 0;
    };

    // What is walked is what stood at the moment of the asking, the way
    // java hands back an enumeration of what it held - a reading of it, not
    // the holding itself: asking for the elements used to move mHeld into
    // the walk, which left the gathering empty and made it allow nothing
    // from then on.
    elements = new _Enumeration(mHeld);
    return NOERROR;
}

}  // namespace security
}  // namespace como
