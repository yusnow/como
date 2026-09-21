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

#ifndef COMO_CORE_RUNTIME_H_
#define COMO_CORE_RUNTIME_H_

#include "como/core/SyncObject.h"
#include "como.core.IRuntime.h"
#include "como.util.IList.h"
#include <comosp.h>

using como::util::IList;

namespace como {
namespace core {

class COM_PUBLIC Runtime
    : public SyncObject
    , public IRuntime
{
public:
    COMO_INTERFACE_DECL();

    static ECode GetRuntime(
        /* [out] */ IRuntime** runtime);

    ECode Exit(
        /* [in] */ Integer status) override;

    ECode AddShutdownHook(
        /* [in] */ IThread* hook) override;

    ECode AvailableProcessors(
        /* [out] */ Integer& ncpu) override;

    ECode Halt(
        /* [in] */ Integer status) override;

    ECode RemoveShutdownHook(
        /* [in] */ IThread* hook,
        /* [out] */ Boolean& removed) override;

    /**
     * Java hands the two trace switches to the virtual machine and
     * allows it to ignore them; ignoring them is what the reference
     * implementation does, so there is nothing to trace here either.
     */
    ECode TraceInstructions(
        /* [in] */ Boolean on) override;

    ECode TraceMethodCalls(
        /* [in] */ Boolean on) override;

private:
    Runtime();

    static void NativeExit(
        /* [in] */ Integer status);

private:
    AutoPtr<IList> mShutdownHooks;

    Boolean mShuttingDown = false;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_RUNTIME_H_
