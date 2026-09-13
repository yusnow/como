//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#ifndef __COMO_CORE_CRUNTIME_H__
#define __COMO_CORE_CRUNTIME_H__

#include "como.core.IRuntime.h"
#include "_como_core_CRuntime.h"
#include <comoobj.h>

namespace como {
namespace core {

/**
 * A handle on the one runtime of the process, the counterpart of
 * java.lang.Runtime.
 *
 * The CDL declares no Constructor for it, for the same reason the class
 * it stands for has none: the runtime is a singleton whose state - the
 * shutdown hooks - belongs to the process. Every CRuntime object is a
 * handle on that shared capability and forwards to the instance
 * Runtime::GetRuntime() hands out, so two handles and the singleton all
 * observe the same hooks.
 */
Coclass(CRuntime)
    , public Object
    , public IRuntime
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode AddShutdownHook(
        /* [in] */ IThread* hook) override;

    ECode AvailableProcessors(
        /* [out] */ Integer& ncpu) override;

    ECode Exit(
        /* [in] */ Integer status) override;

    ECode Halt(
        /* [in] */ Integer status) override;

    ECode RemoveShutdownHook(
        /* [in] */ IThread* hook,
        /* [out] */ Boolean& removed) override;

    ECode TraceInstructions(
        /* [in] */ Boolean on) override;

    ECode TraceMethodCalls(
        /* [in] */ Boolean on) override;

private:
    static AutoPtr<IRuntime> GetRuntimeInstance();
};

} // namespace core
} // namespace como

#endif // __COMO_CORE_CRUNTIME_H__
