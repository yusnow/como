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

#include "como/security/CPermissions.h"
#include "como/security/CSecureRandom.h"
#include "como/security/action/CGetPropertyAction.h"
#include <comoapi.h>
#include <new>

namespace como {
namespace security {

COMO_OBJECT_IMPL(CPermissions);
COMO_OBJECT_IMPL(CSecureRandom);

/* The coclass serves the source of numbers and the statics of the class, so the
 * one interface the base answers is asked for here together with the other. */
COMO_INTERFACE_IMPL_2(CSecureRandom, SecureRandom, ISecureRandom, Class);
ECode CSecureRandom::New(
    /* [in] */ ISecureRandomSpi* secureRandomSpi,
    /* [in] */ IProvider* provider,
    /* [in] */ const String& algorithm,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    AutoPtr<IClassObject> clsObject;
    ECode ec = CoAcquireClassFactory(CID_CSecureRandom, nullptr, clsObject);
    if (FAILED(ec))
        return ec;

    void* addr = calloc(sizeof(CSecureRandom), 1);
    if (nullptr == addr)
        return E_OUT_OF_MEMORY_ERROR;

    CSecureRandom* _obj = new (addr) CSecureRandom();
    ec = _obj->Constructor(secureRandomSpi, provider, algorithm);
    if (FAILED(ec)) {
        free(addr);
        return ec;
    }

    AutoPtr<IMetaComponent> comp;
    clsObject->GetMetadata(comp);
    _obj->AttachMetadata(comp, String("como::security::CSecureRandom"));
    *object = _obj->Probe(iid);
    REFCOUNT_ADD(*object);
    return NOERROR;
};

ECode CSecureRandom::GetInstance(
    /* [in] */ const String& algorithm,
    /* [out] */ AutoPtr<ISecureRandom>& sr)
{
    return SecureRandom::GetInstance(algorithm, sr);
}

ECode CSecureRandom::GetInstance(
    /* [in] */ const String& algorithm,
    /* [in] */ const String& provider,
    /* [out] */ AutoPtr<ISecureRandom>& sr)
{
    return SecureRandom::GetInstance(algorithm, provider, sr);
}

ECode CSecureRandom::GetInstance(
    /* [in] */ const String& algorithm,
    /* [in] */ IProvider* provider,
    /* [out] */ AutoPtr<ISecureRandom>& sr)
{
    return SecureRandom::GetInstance(algorithm, provider, sr);
}

namespace action {

COMO_OBJECT_IMPL(CGetPropertyAction);

}

}  // namespace security
}  // namespace como
