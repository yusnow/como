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

#include "como/core/ThreadLocal.h"
#include "comort/system/BlockGuard.h"
#include "comort/system/CBlockGuard.h"
#include <comolog.h>

using como::core::ThreadLocal;

namespace comort {
namespace system {

AutoPtr<IBlockGuardPolicy> BlockGuard::GetLAX_POLICY()
{
    static AutoPtr<IBlockGuardPolicy> LAX_POLICY = new Policy();
    if (nullptr == LAX_POLICY) {
        Logger::E("BlockGuard", "policy == null");
    }

    return LAX_POLICY;
}

/**
 * The comort ThreadLocal based policy storage crashes when first touched from
 * non-comort threads (e.g. ark_js_vm JS threads): constructing the
 * comort ThreadLocal dereferences runtime state that is never initialized in
 * the embedded scenario. All policy implementations shipped with this libcore
 * are no-op LAX policies, so a process-wide static storage is equivalent.
 */
static AutoPtr<IBlockGuardPolicy>& GetPolicyRef()
{
    static AutoPtr<IBlockGuardPolicy> sPolicy;
    return sPolicy;
}

ECode BlockGuard::GetThreadPolicy(
    /* [out] */ IBlockGuardPolicy** policy)
{
    VALIDATE_NOT_NULL(policy);

    AutoPtr<IBlockGuardPolicy> p = GetPolicyRef();
    if (nullptr == p) {
        p = GetLAX_POLICY();
    }
    *policy = p.Get();
    if (nullptr != *policy) {
        REFCOUNT_ADD(*policy);
    }
    return NOERROR;
}

ECode BlockGuard::SetThreadPolicy(
    /* [in] */ IBlockGuardPolicy* policy)
{
    if (nullptr == policy) {
        Logger::E("BlockGuard", "policy == null");
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    GetPolicyRef() = policy;
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(BlockGuard::Policy, Object, IBlockGuardPolicy);

ECode BlockGuard::Policy::OnWriteToDisk()
{
    return NOERROR;
}

ECode BlockGuard::Policy::OnReadFromDisk()
{
    return NOERROR;
}

ECode BlockGuard::Policy::OnNetwork()
{
    return NOERROR;
}

ECode BlockGuard::Policy::OnUnbufferedIO()
{
    return NOERROR;
}

ECode BlockGuard::Policy::GetPolicyMask(
    /* [out] */ Integer* mask)
{
    VALIDATE_NOT_NULL(mask);

    *mask = 0;
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(CBlockGuard, Object, IBlockGuard);

COMO_OBJECT_IMPL(CBlockGuard);

ECode CBlockGuard::GetLaxPolicy(
    /* [out] */ IBlockGuardPolicy** policy)
{
    VALIDATE_NOT_NULL(policy);

    AutoPtr<IBlockGuardPolicy> p = BlockGuard::GetLAX_POLICY();
    p.MoveTo(policy);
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
