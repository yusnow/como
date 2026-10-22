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

#ifndef COMORT_SYSTEM_BLOCKGUARD_H_
#define COMORT_SYSTEM_BLOCKGUARD_H_

#include "como.core.IThreadLocal.h"
#include "comort.system.IBlockGuardPolicy.h"
#include <comosp.h>
#include <comoobj.h>

using namespace como;
using como::core::IThreadLocal;

namespace comort {
namespace system {

/**
 * The place where the restriction a thread follows is kept, the counterpart of
 * dalvik.system.BlockGuard, see libcore/dalvik dalvik/system/BlockGuard.java.
 *
 * Each thread follows a policy of its own: stating one for this thread changes
 * nothing for any other, which is what a variable that has one value per thread
 * is for. A thread that has stated none follows the policy that lets everything
 * pass, and so does a thread the runtime does not back with a managed Thread -
 * such a thread has nowhere to keep a value, so it reads the initial one.
 *
 * What a thread follows is never nothing. This is a place from which the policy
 * is taken rather than a thing a caller makes, which is why the class cannot be
 * made either - the counterpart of the private constructor in Java.
 */
class BlockGuard {
public:
    /**
     * The policy that lets everything pass, the counterpart of
     * BlockGuard.LAX_POLICY: none of the four calls it answers does anything,
     * and the mask it stands for is nought.
     */
    class Policy
        : public Object
        , public IBlockGuardPolicy
    {
    public:
        COMO_INTERFACE_DECL();

        ECode OnWriteToDisk() override;

        ECode OnReadFromDisk() override;

        ECode OnNetwork() override;

        ECode OnUnbufferedIO() override;

        ECode GetPolicyMask(
            /* [out] */ Integer* mask) override;
    };

public:
    /**
     * Answers the policy the thread in hand follows. Never answers nothing: a
     * thread that has stated none answers the permissive policy.
     *
     * Always answers NOERROR.
     */
    static ECode GetThreadPolicy(
        /* [out] */ IBlockGuardPolicy** policy);

    /**
     * States the policy the thread in hand follows, the thread in hand being
     * the one that calls this. A policy that is nothing is refused rather than
     * taken; to let this thread through again, state the permissive policy.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the given policy is null.
     */
    static ECode SetThreadPolicy(
        /* [in] */ IBlockGuardPolicy* policy);

    /**
     * Answers the policy that lets everything pass, the one a thread follows
     * when it has stated none. It is one policy for the whole program, so that
     * two threads that have stated nothing follow the very same one.
     */
    static AutoPtr<IBlockGuardPolicy> GetLAX_POLICY();

private:
    /**
     * Answers the variable that keeps the policy of each thread, making the
     * variable the first time it is asked for. The variable is one for the
     * whole program - the threads share it and each keeps its own value in it -
     * and the value a thread reads before it states one is the permissive
     * policy.
     */
    static AutoPtr<IThreadLocal> GetPolicyThreadLocal();

private:
    BlockGuard();
};

}  // namespace system
}  // namespace comort

#endif  // COMORT_SYSTEM_BLOCKGUARD_H_
