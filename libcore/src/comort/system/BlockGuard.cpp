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
#include <comolog.h>

using como::core::ThreadLocal;

namespace comort {
namespace system {

AutoPtr<IBlockGuardPolicy> BlockGuard::GetLAX_POLICY()
{
    // The one policy that lets everything pass. It is made the first time it is
    // asked for and kept for as long as the program runs, so that every thread
    // that has stated nothing follows the very same one - which is what Java
    // means by its LAX_POLICY being a single object.
    static AutoPtr<IBlockGuardPolicy> LAX_POLICY = new Policy();
    if (nullptr == LAX_POLICY) {
        Logger::E("BlockGuard", "policy == null");
    }

    return LAX_POLICY;
}

namespace {

/**
 * The variable that keeps the policy of each thread. The value a thread reads
 * before stating one is the permissive policy, which is the counterpart of the
 * initialValue() the Java class overrides its thread local with.
 */
class PolicyThreadLocal
    : public ThreadLocal
{
protected:
    AutoPtr<IInterface> InitialValue() override
    {
        return BlockGuard::GetLAX_POLICY().Get();
    }
};

AutoPtr<IThreadLocal> CreatePolicyThreadLocal()
{
    AutoPtr<PolicyThreadLocal> policyThreadLocal = new PolicyThreadLocal();
    if (nullptr == policyThreadLocal) {
        Logger::E("BlockGuard", "no place to keep the policy of a thread");
        return nullptr;
    }

    // Without this the variable has no place of its own in the map of the
    // thread, and every lookup would start from a number nobody gave it.
    policyThreadLocal->Constructor();
    return policyThreadLocal.Get();
}

}  // namespace

AutoPtr<IThreadLocal> BlockGuard::GetPolicyThreadLocal()
{
    // A variable of this kind is made once, the first time control reaches
    // this, and the language sees to it that two threads reaching it at the
    // same moment still make one.
    static AutoPtr<IThreadLocal> sThreadPolicy = CreatePolicyThreadLocal();
    return sThreadPolicy;
}

ECode BlockGuard::GetThreadPolicy(
    /* [out] */ IBlockGuardPolicy** policy)
{
    VALIDATE_NOT_NULL(policy);

    AutoPtr<IThreadLocal> threadPolicy = GetPolicyThreadLocal();
    if (nullptr == threadPolicy) {
        // Nowhere to keep a value, so the only thing that can be followed is
        // the policy that lets everything pass. A caller is never handed
        // nothing, which is what Java states for this call.
        AutoPtr<IBlockGuardPolicy> permissive = GetLAX_POLICY();
        permissive.MoveTo(policy);
        return NOERROR;
    }

    AutoPtr<IInterface> stated;
    FAIL_RETURN(threadPolicy->Get(stated));

    AutoPtr<IBlockGuardPolicy> followed = IBlockGuardPolicy::Probe(stated);
    if (nullptr == followed) {
        followed = GetLAX_POLICY();
    }
    followed.MoveTo(policy);
    return NOERROR;
}

ECode BlockGuard::SetThreadPolicy(
    /* [in] */ IBlockGuardPolicy* policy)
{
    // A policy that is nothing is refused rather than taken: the place a thread
    // keeps its policy is never empty, so a thread that must be let through
    // again states the permissive policy instead.
    if (nullptr == policy) {
        Logger::E("BlockGuard", "policy == null");
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IThreadLocal> threadPolicy = GetPolicyThreadLocal();
    if (nullptr == threadPolicy) {
        Logger::E("BlockGuard", "no place to keep the policy of a thread");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return threadPolicy->Set(policy);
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

}  // namespace system
}  // namespace comort
