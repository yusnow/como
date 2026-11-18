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

#ifndef COMO_UTIL_CONCURRENT_THREADFACTORY_H_
#define COMO_UTIL_CONCURRENT_THREADFACTORY_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.IThreadFactory.h"

using como::core::IRunnable;
using como::core::IThread;
using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * A factory that makes a plain thread around a body: java's default thread
 * factory, named after the body it was asked for.
 *
 * A thread this makes is not started - what is asked for is a thread to run
 * something, and starting it is the caller's business, as java's is.
 */
class COM_PUBLIC ThreadFactory
    : public SyncObject
    , public IThreadFactory
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode NewThread(
        /* [in] */ IRunnable* target,
        /* [out] */ AutoPtr<IThread>& thread) override;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_THREADFACTORY_H_
