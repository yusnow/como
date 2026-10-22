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

#ifndef COMO_SECURITY_CSECURERANDOM_H_
#define COMO_SECURITY_CSECURERANDOM_H_

#include "como/security/SecureRandom.h"
#include "como.security.SecureRandomStatic.Class.h"
#include "_como_security_CSecureRandom.h"

namespace como {
namespace security {

/* The macro takes an interface by plain name, so bring the one it needs - the
 * interface and its InterfaceID - into scope unqualified. */
using como::security::SecureRandomStatic::Class;
using como::security::SecureRandomStatic::IID_Class;

/**
 * The coclass of ISecureRandom. Besides the source of numbers itself it serves
 * the statics of the class - the three ways of asking the suppliers on the roll
 * for one - which is what libcore::icu's CICU does for ICU.
 *
 * The static calls live on SecureRandom, as they do in java; the members
 * declared here only carry them over to the interface metadata can reach.
 */
Coclass(CSecureRandom)
    , public SecureRandom
    , public SecureRandomStatic::Class
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    static ECode New(
        /* [in] */ ISecureRandomSpi* secureRandomSpi,
        /* [in] */ IProvider* provider,
        /* [in] */ const String& algorithm,
        /* [in] */ const InterfaceID& iid,
        /* [out] */ IInterface** object);

    using _CSecureRandom::New;

    ECode GetInstance(
        /* [in] */ const String& algorithm,
        /* [out] */ AutoPtr<ISecureRandom>& sr) override;

    ECode GetInstance(
        /* [in] */ const String& algorithm,
        /* [in] */ const String& provider,
        /* [out] */ AutoPtr<ISecureRandom>& sr) override;

    ECode GetInstance(
        /* [in] */ const String& algorithm,
        /* [in] */ IProvider* provider,
        /* [out] */ AutoPtr<ISecureRandom>& sr) override;
};

}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_CSECURERANDOM_H_
