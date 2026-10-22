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

#include "comort/system/BlockGuard.h"
#include "comort/system/CBlockGuard.h"

namespace comort {
namespace system {

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(CBlockGuard, Object, IBlockGuard);

COMO_OBJECT_IMPL(CBlockGuard);

ECode CBlockGuard::GetLaxPolicy(
    /* [out] */ IBlockGuardPolicy** policy)
{
    VALIDATE_NOT_NULL(policy);

    AutoPtr<IBlockGuardPolicy> permissive = BlockGuard::GetLAX_POLICY();
    permissive.MoveTo(policy);
    return NOERROR;
}

ECode CBlockGuard::GetThreadPolicy(
    /* [out] */ IBlockGuardPolicy** policy)
{
    return BlockGuard::GetThreadPolicy(policy);
}

ECode CBlockGuard::SetThreadPolicy(
    /* [in] */ IBlockGuardPolicy* policy)
{
    return BlockGuard::SetThreadPolicy(policy);
}

}  // namespace system
}  // namespace comort
