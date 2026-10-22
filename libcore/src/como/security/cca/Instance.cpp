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

#include "como/security/cca/Instance.h"

namespace como {
namespace security {
namespace cca {

COMO_INTERFACE_IMPL_1(Instance, SyncObject, IInstance);

Instance::Instance(
    /* [in] */ IInterface* impl,
    /* [in] */ IProvider* provider)
    : mImpl(impl)
    , mProvider(provider)
{}

ECode Instance::GetImpl(
    /* [out] */ AutoPtr<IInterface>& impl)
{
    impl = mImpl;
    return NOERROR;
}

ECode Instance::GetProvider(
    /* [out] */ AutoPtr<IProvider>& provider)
{
    provider = mProvider;
    return NOERROR;
}

}  // namespace cca
}  // namespace security
}  // namespace como
