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

#include "como/util/concurrent/ThreadFactory.h"

#include "como/core/CThread.h"

using como::core::CThread;
using como::core::IID_IThread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(ThreadFactory, SyncObject, IThreadFactory);

ECode ThreadFactory::Constructor()
{
    return NOERROR;
}

ECode ThreadFactory::NewThread(
    /* [in] */ IRunnable* target,
    /* [out] */ AutoPtr<IThread>& thread)
{
    if (nullptr == target) {
        return E_POINTER_NULL_EXCEPTION;
    }

    /**
     * A thread around the body, which is what CThread(IRunnable) makes: it is
     * the thread java's Thread(Runnable) makes, with the name it gives such a
     * thread.
     */
    AutoPtr<IInterface> made;
    FAIL_RETURN(CThread::New(target, IID_IThread, (IInterface**)&made));

    thread = (IThread*)made.Get();
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
