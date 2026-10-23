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

#ifndef __COMOTHREADSTATE_H__
#define __COMOTHREADSTATE_H__

#include "comotypes.h"

namespace como {

/**
 * How this runtime hears that the thread that calls is about to sit in a system
 * call, and that it is back out of it.
 *
 * A thread that waits inside a socket or a platform lock is not running
 * anything of the object graph, and a runtime that is told so can treat it the
 * way it treats a thread in native code: it may be suspended there and then,
 * which is what lets another thread take a monitor it is holding and turn it
 * into one that may be waited on. What a runtime that is *not* told does is what
 * this one did until now: the thread's state says runnable while it sits in the
 * call, nothing brings it to a place where it can be suspended, and the other
 * thread waits out a whole suspension timeout - ten seconds - before giving up
 * and trying again.
 *
 * The hooks are installed by the runtime at startup (see NativeRuntime::Start())
 * and are nothing when no runtime is up, so code below the runtime may call them
 * unconditionally.
 */
typedef void (*ComoThreadBlockingEnter)();
typedef void (*ComoThreadBlockingLeave)();

COM_PUBLIC void SetComoThreadBlockingHooks(
    /* [in] */ ComoThreadBlockingEnter enter,
    /* [in] */ ComoThreadBlockingLeave leave);

/**
 * Wraps a call that may sit in a system call for a long time. The hooks say
 * when it starts and when it is over; nesting is counted, so only the outermost
 * call says anything.
 */
class COM_PUBLIC ScopedComoNativeBlocking
{
public:
    ScopedComoNativeBlocking();

    ~ScopedComoNativeBlocking();

private:
    ScopedComoNativeBlocking(const ScopedComoNativeBlocking&) = delete;
    ScopedComoNativeBlocking& operator=(const ScopedComoNativeBlocking&) = delete;

    Boolean mEntered;
};

} // namespace como

#endif // __COMOTHREADSTATE_H__
