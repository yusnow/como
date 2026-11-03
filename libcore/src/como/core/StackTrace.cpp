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
#include "como/core/System.h"
#include "como/core/CStackTraceElement.h"
#include "como/core/NativeBacktrace.h"
#include "como/core/StackTrace.h"
#include "como.core.IStackTraceElement.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_2(StackTrace, SyncObject, IStackTrace, ISerializable);

ECode StackTrace::Constructor()
{
    FillInStackTrace();
    return NOERROR;
}

ECode StackTrace::Constructor(
    /* [in] */ const String& message)
{
    FillInStackTrace();
    mDetailMessage = message;
    return NOERROR;
}

ECode StackTrace::PrintStackTrace()
{
    /**
     * java prints it to the error stream of the system, and so does this: a
     * stack that is asked to be printed and answers that it was, while nothing
     * came out anywhere, is the one thing a stack trace cannot do.
     */
    AutoPtr<IPrintStream> err = System::GetErr();
    if (nullptr == err) {
        return NOERROR;
    }

    ECode ec = PrintStackTrace(err.Get());
    if (FAILED(ec)) {
        return ec;
    }

    /**
     * Printed means out: the error stream of the system is a buffered one, and
     * a caller that asked for the stack is one that wants to read it now.
     * CheckError is the call of a print stream that pushes what was written
     * out, and it also says whether a write had failed.
     */
    Boolean failed = false;
    return err->CheckError(failed);
}

ECode StackTrace::PrintStackTrace(
    /* [in] */ IPrintStream* s)
{
    if (nullptr == s) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<PrintStreamOrWriter> ps = new WrappedPrintStream(s);
    if (nullptr == ps)
        return E_OUT_OF_MEMORY_ERROR;

    return PrintStackTrace(ps);
}

ECode StackTrace::PrintStackTrace(
    /* [in] */ PrintStreamOrWriter* s)
{
    AutoLock lock(s->Lock());

    Array<IStackTraceElement*> trace = GetOurStackTrace();
    for (Integer i = 0; i < trace.GetLength(); i++) {
        IStackTraceElement* traceElement = trace[i];
        s->Println(traceElement);
    }
    return NOERROR;
}

ECode StackTrace::PrintStackTrace(
    /* [in] */ IPrintWriter* s)
{
    if (nullptr == s) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<PrintStreamOrWriter> ps = new WrappedPrintWriter(s);
    if (nullptr == ps)
        return E_OUT_OF_MEMORY_ERROR;

    return PrintStackTrace(ps);
}

ECode StackTrace::FillInStackTrace()
{
    mFrameCount = GetBacktrace(mFrames.GetPayload(), mFrameSps.GetPayload(), mFrames.GetLength());
    return NOERROR;
}

ECode StackTrace::GetStackTrace(
    /* [out, callee] */ Array<IStackTraceElement*>** stack)
{
    VALIDATE_NOT_NULL(stack);

    *stack = new Array<IStackTraceElement*>(GetOurStackTrace().Clone());
    return NOERROR;
}

/**
 * The message the trace was created with, the counterpart of
 * Throwable.getMessage. java keeps the message beside the elements and
 * answers a null string when none was given, and a trace created without
 * one answers the same here.
 */
ECode StackTrace::GetMessage(
    /* [out] */ String& message)
{
    message = mDetailMessage;
    return NOERROR;
}

Array<IStackTraceElement*> StackTrace::GetOurStackTrace()
{
    if (mFrameCount > 0) {
        Array<IStackTraceElement*> frameElements(mFrameCount);

        DumpBacktrace(mFrames.GetPayload(), mFrameSps.GetPayload(), mFrameCount, frameElements);
        // The elements DumpBacktrace just built are the trace, keeping
        // the frame count here would leave a trace made of nulls.
        VOLATILE_SET(mStackTrace, frameElements);
        // The raw frames are turned into elements once, every caller
        // after that is handed the same ones.
        mFrameCount = 0;
    }

    return mStackTrace;
}

}  // namespace core
}  // namespace como
