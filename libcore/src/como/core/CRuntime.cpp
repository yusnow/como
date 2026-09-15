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

#include "como/core/CRuntime.h"
#include "como/core/Runtime.h"

namespace como {
namespace core {

COMO_INTERFACE_IMPL_1(CRuntime, Object, IRuntime);
COMO_OBJECT_IMPL(CRuntime);

AutoPtr<IRuntime> CRuntime::GetRuntimeInstance()
{
    AutoPtr<IRuntime> runtime;
    Runtime::GetRuntime(&runtime);
    return runtime;
}

ECode CRuntime::AddShutdownHook(
    /* [in] */ IThread* hook)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->AddShutdownHook(hook);
}

ECode CRuntime::AvailableProcessors(
    /* [out] */ Integer& ncpu)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->AvailableProcessors(ncpu);
}

ECode CRuntime::Exit(
    /* [in] */ Integer status)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->Exit(status);
}

ECode CRuntime::Halt(
    /* [in] */ Integer status)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->Halt(status);
}

ECode CRuntime::RemoveShutdownHook(
    /* [in] */ IThread* hook,
    /* [out] */ Boolean& removed)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->RemoveShutdownHook(hook, removed);
}

ECode CRuntime::TraceInstructions(
    /* [in] */ Boolean on)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->TraceInstructions(on);
}

ECode CRuntime::TraceMethodCalls(
    /* [in] */ Boolean on)
{
    AutoPtr<IRuntime> runtime = GetRuntimeInstance();
    if (nullptr == runtime) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return runtime->TraceMethodCalls(on);
}

}  // namespace core
}  // namespace como
