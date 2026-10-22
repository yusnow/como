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

#ifndef COMO_SECURITY_CCA_INSTANCE_H_
#define COMO_SECURITY_CCA_INSTANCE_H_

#include "como/core/SyncObject.h"
#include "como.security.IProvider.h"
#include "como.security.cca.IInstance.h"
#include <comosp.h>

using como::core::SyncObject;

namespace como {
namespace security {
namespace cca {

/**
 * One working that has been found and made ready, the counterpart of
 * GetInstance.Instance, see libcore/luni java/security/Provider.java and
 * sun/security/jca/GetInstance.java.
 *
 * java keeps the two things apart that a caller of getInstance() needs and
 * cannot tell apart by itself: the working that was made, and the supplier it
 * was made by. They travel together in this one object, so a caller given a
 * working may also say who offers it without asking the roll again - which is
 * what SecureRandom, Signature and the rest do with the pair.
 *
 * The object is not made by a caller: InstanceFactory makes it, exactly as
 * GetInstance does in java.
 */
class COM_PUBLIC Instance
    : public SyncObject
    , public IInstance
{
public:
    COMO_INTERFACE_DECL();

    Instance(
        /* [in] */ IInterface* impl,
        /* [in] */ IProvider* provider);

    ECode GetImpl(
        /* [out] */ AutoPtr<IInterface>& impl) override;

    ECode GetProvider(
        /* [out] */ AutoPtr<IProvider>& provider) override;

private:
    /* The working itself, as the supplier's service made it. */
    AutoPtr<IInterface> mImpl;

    /* The supplier it came from. */
    AutoPtr<IProvider> mProvider;
};

}  // namespace cca
}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_CCA_INSTANCE_H_
