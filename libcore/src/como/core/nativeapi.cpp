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

#include <cerrno>
#include "como/core/nativeapi.h"
#include "como/core/NativeMonitor.h"
#include "como/core/NativeMonitorPool.h"
#include "como/core/NativeObject.h"
#include "como/core/NativeRuntime.h"
#include "como/core/NativeThread.h"
#include <comolog.h>
#include <execinfo.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace como {
namespace core {

size_t GetStackOverflowReservedBytes(
    /* [in] */ InstructionSet isa)
{
    switch (isa) {
        case kArm64:
            return kArm64StackOverflowReservedBytes;

        case kX86_64:
            return kX86_64StackOverflowReservedBytes;

        case kNone:
            Logger::E("nativeapi", "kNone has no stack overflow size");
            return 0;

        default:
            Logger::E("nativeapi", "Unknown instruction set%d", isa);
            return 0;
    }
}

void SetThreadName(
    /* [in] */ const String& name)
{
    const char* threadName = name.string();
    int hasAt = 0;
    int hasDot = 0;
    const char* s = threadName;
    while (*s != '\0') {
        if ('.' == *s) {
            hasDot = 1;
        }
        else if ('@' == *s) {
            hasAt = 1;
        }
        s++;
    }
    int len = s - threadName;
    if ((len < 15) || hasAt || (! hasDot)) {
        s = threadName;
    }
    else {
        s = threadName + len - 15;
    }
    // pthread_setname_np fails rather than truncating long strings.
    char buf[16];  // MAX_TASK_COMM_LEN=16 is hard-coded in the kernel.
    strncpy(buf, s, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    errno = pthread_setname_np(pthread_self(), buf);
    if (errno != 0) {
        Logger::W("nativeapi", "Unable to set the name of current thread to '%s'", buf);
    }
}

void DumpNativeStack(
    /* [in] */ String* os,
    /* [in] */ pid_t tid,
    /* [in] */ BacktraceMap* map,
    /* [in] */ const char* prefix,
    /* [in] */ void* ucontext)
{
    if (nullptr == os) {
        return;
    }

    if ((0 != tid) && (tid != GetTid())) {
        /**
         * Reading the stack of another thread means catching its registers at a
         * point of our choosing, which needs a signal taken by that thread and
         * an unwinder to walk it - neither is in this build. Said, rather than
         * answered with nothing, so that a line that asked does not look empty.
         */
        *os += "  (the stack of another thread cannot be read here)\n";
        return;
    }

    void* frames[40];
    int depth = backtrace(frames, sizeof(frames) / sizeof(frames[0]));

    /**
     * Where this library was loaded, so that the addresses below may be named
     * afterwards without the process being at hand:
     *     addr2line -f -C -e libcore.so <addr - base>
     * (or with the same objects relinked without --strip-all).
     */
    unsigned long base = 0;
    FILE* maps = fopen("/proc/self/maps", "r");
    if (nullptr != maps) {
        char line[512];
        while (nullptr != fgets(line, sizeof(line), maps)) {
            if (nullptr != strstr(line, "libcore")) {
                base = strtoul(line, nullptr, 16);
                break;
            }
        }
        fclose(maps);
    }

    if (nullptr == prefix) {
        prefix = "";
    }

    *os += String::Format("  %sbase=0x%lx depth=%d\n", prefix, base, depth);
    for (int i = 0;  i < depth;  i++) {
        *os += String::Format("  %s#%02d 0x%lx\n", prefix, i,
                              (unsigned long)frames[i]);
    }
}

HANDLE CreateNativeObject(
    /* [in] */ HANDLE comoObject)
{
    NativeObject* obj = new NativeObject(comoObject);
    if (nullptr == obj) {
        Logger::E("nativeapi", "Out of memory.");
    }
    return reinterpret_cast<HANDLE>(obj);
}

void DestroyNativeObject(
    /* [in] */ HANDLE handle)
{
    NativeObject* obj = reinterpret_cast<NativeObject*>(handle);
    if (nullptr == obj) {
        return;
    }

    // A monitor is inflated for an object the first time something waits on it,
    // and it is the monitor list that holds it from then on, until it is given
    // back. Nothing gave it back: the list is emptied when the runtime shuts
    // down and never before, so an object that was waited on and then went away
    // left its monitor behind, and so did the next one and the next one after
    // that - a monitor, with a lock and a condition variable of its own, kept
    // for as long as the process runs, for every object that ever waited.
    //
    // It is given back here, where the object goes away. Whatever waited on it
    // held it while it waited, so an object that is being destroyed is an object
    // nothing is waiting on; a thread that is not attached, or a runtime that is
    // on its way out, is left to the shutdown that empties the list anyway.
    NativeLockWord lockWord = obj->GetLockWord(false);
    if (lockWord.GetState() == NativeLockWord::kFatLocked) {
        NativeThread* self = NativeThread::Current();
        NativeRuntime* runtime = NativeRuntime::Current();
        if ((nullptr != self) && (nullptr != runtime) && (! runtime->IsShuttingDown(self))) {
            NativeMonitor* monitor = lockWord.FatLockMonitor();
            runtime->GetMonitorList()->Remove(monitor);
            NativeMonitorPool::ReleaseMonitor(self, monitor);
        }
    }

    delete obj;
}

ECode NativeObjectLock(
    /* [in] */ HANDLE handle)
{
    NativeThread* self = NativeThread::Current();
    return reinterpret_cast<NativeObject*>(handle)->MonitorEnter(self);
}

ECode NativeObjectUnlock(
    /* [in] */ HANDLE handle)
{
    NativeThread* self = NativeThread::Current();
    return reinterpret_cast<NativeObject*>(handle)->MonitorExit(self);
}

ECode NativeObjectNotify(
    /* [in] */ HANDLE handle)
{
    NativeThread* self = NativeThread::Current();
    return reinterpret_cast<NativeObject*>(handle)->Notify(self);
}

ECode NativeObjectNotifyAll(
    /* [in] */ HANDLE handle)
{
    NativeThread* self = NativeThread::Current();
    return reinterpret_cast<NativeObject*>(handle)->NotifyAll(self);
}

ECode NativeObjectWait(
    /* [in] */ HANDLE handle)
{
    NativeThread* self = NativeThread::Current();
    return reinterpret_cast<NativeObject*>(handle)->Wait(self);
}

ECode NativeObjectWait(
    /* [in] */ HANDLE handle,
    /* [in] */ Long ms,
    /* [in] */ Integer ns)
{
    NativeThread* self = NativeThread::Current();
    return reinterpret_cast<NativeObject*>(handle)->Wait(self, ms, ns);
}

Boolean MaybeCauseIcuException(
    /* [in] */ const char* function,
    /* [in] */ UErrorCode error)
{
    if (U_SUCCESS(error)) {
        return false;
    }
    const char* exceptionClass = "java/lang/RuntimeException";
    if (error == U_ILLEGAL_ARGUMENT_ERROR) {
        Logger::E("IcuException", "E_ILLEGAL_ARGUMENT_EXCEPTION");
    }
    else if ((error == U_INDEX_OUTOFBOUNDS_ERROR) || (error == U_BUFFER_OVERFLOW_ERROR)) {
        Logger::E("IcuException", "E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION");
    }
    else if (error == U_UNSUPPORTED_ERROR) {
        Logger::E("IcuException", "E_UNSUPPORTED_OPERATION_EXCEPTION");
    }
    else if (error == U_FORMAT_INEXACT_ERROR) {
        Logger::E("IcuException", "E_ARITHMETIC_EXCEPTION");
    }
    else {
        Logger::E("IcuException", "E_RUNTIME_EXCEPTION");
    }
    return true;
}

}  // namespace core
}  // namespace como
