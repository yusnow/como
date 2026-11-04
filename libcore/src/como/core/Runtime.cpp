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

#include "como/core/AutoLock.h"
#include "como/core/Runtime.h"
#include "como/core/Thread.h"
#include "como/util/CArrayList.h"
#include "libcore/io/Libcore.h"
#include "jing/system/OsConstants.h"
#include <comolog.h>
#include <unistd.h>

using como::util::CArrayList;
using como::util::IID_IList;
using jing::system::OsConstants;
using libcore::io::Libcore;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_1(Runtime, SyncObject, IRuntime);

Runtime::Runtime()
{
    // Judge whether the construction is successful by judging whether
    // mShutdownHooks is nullptr
    mShutdownHooks = nullptr;

    CArrayList::New(IID_IList, (IInterface**)&mShutdownHooks);
}

void Runtime::NativeExit(
    /* [in] */ Integer status)
{
    exit(status);
}

ECode Runtime::GetRuntime(
    /* [out] */ IRuntime** runtime)
{
    VALIDATE_NOT_NULL(runtime);

    static AutoPtr<IRuntime> sCurrentRuntime = new Runtime();
    if (nullptr == sCurrentRuntime)
        return E_OUT_OF_MEMORY_ERROR;

    *runtime = sCurrentRuntime;
    REFCOUNT_ADD(*runtime);
    return NOERROR;
}

ECode Runtime::Exit(
    /* [in] */ Integer status)
{
    AutoLock lock(this);

    if (!mShuttingDown) {
        mShuttingDown = true;

        Array<IThread*> hooks;
        Array<IThread*>* hooksHeld = nullptr;
        {
            AutoLock lock(ISynchronize::Probe(mShutdownHooks));
            mShutdownHooks->ToArray((Array<IInterface*>**)&hooksHeld);
            if (nullptr != hooksHeld) {
                hooks = *hooksHeld;
                delete hooksHeld;
            }
        }

        for (Integer i = 0; i < hooks.GetLength(); i++) {
            hooks[i]->Start();
        }

        for (Integer i = 0; i < hooks.GetLength(); i++) {
            hooks[i]->Join();
        }

        NativeExit(status);
    }

    return NOERROR;
}

ECode Runtime::AddShutdownHook(
    /* [in] */ IThread* hook)
{
    if (nullptr == hook) {
        Logger::E("Runtime", "hook == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    if (mShuttingDown) {
        Logger::E("Runtime", "Process already shutting down");
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    if (Thread::From(hook)->mStarted) {
        Logger::E("Runtime", "Hook has already been started");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoLock lock(ISynchronize::Probe(mShutdownHooks));

    Boolean constains;
    if (mShutdownHooks->Contains(hook, constains), constains) {
        Logger::E("Runtime", "Hook already registered.");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mShutdownHooks->Add(hook);

    return NOERROR;
}

ECode Runtime::AvailableProcessors(
    /* [out] */ Integer& ncpu)
{
    Long result;
    Libcore::GetOs()->Sysconf(OsConstants::_SC_NPROCESSORS_CONF_, &result);
    ncpu = result;
    return NOERROR;
}

ECode Runtime::Halt(
    /* [in] */ Integer status)
{
    /**
     * The other half of Exit(): the process stops right here, without
     * running the shutdown hooks, which is the whole reason halt() is
     * there besides exit().
     */
    _exit(status);
}

ECode Runtime::RemoveShutdownHook(
    /* [in] */ IThread* hook,
    /* [out] */ Boolean& removed)
{
    if (nullptr == hook) {
        Logger::E("Runtime", "hook == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    if (mShuttingDown) {
        Logger::E("Runtime", "Process already shutting down");
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    AutoLock lock(ISynchronize::Probe(mShutdownHooks));

    Boolean result;
    if (mShutdownHooks->Remove(hook, &result), result) {
        removed = true;
    } else {
        /** Not registered is not an error, the caller is told so. */
        removed = false;
    }

    return NOERROR;
}

ECode Runtime::TraceInstructions(
    /* [in] */ Boolean on)
{
    return NOERROR;
}

ECode Runtime::TraceMethodCalls(
    /* [in] */ Boolean on)
{
    return NOERROR;
}

}  // namespace core
}  // namespace como
