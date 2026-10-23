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

#include "comothreadstate.h"
#include <atomic>

namespace como {

static std::atomic<ComoThreadBlockingEnter> sEnter(nullptr);
static std::atomic<ComoThreadBlockingLeave> sLeave(nullptr);

/**
 * Whether this thread is inside one of these calls already. A call that waits
 * inside another one that waits has nothing new to say to the runtime: the
 * outermost one has said it, and it is the one that will say it is over.
 */
static thread_local Integer sDepth = 0;

void SetComoThreadBlockingHooks(
    /* [in] */ ComoThreadBlockingEnter enter,
    /* [in] */ ComoThreadBlockingLeave leave)
{
    sLeave.store(leave, std::memory_order_release);
    sEnter.store(enter, std::memory_order_release);
}

ScopedComoNativeBlocking::ScopedComoNativeBlocking()
    : mEntered(false)
{
    if (0 == sDepth) {
        ComoThreadBlockingEnter enter = sEnter.load(std::memory_order_acquire);
        if (nullptr != enter) {
            enter();
            mEntered = true;
        }
    }
    sDepth++;
}

ScopedComoNativeBlocking::~ScopedComoNativeBlocking()
{
    sDepth--;
    if ((0 != sDepth) || !mEntered) {
        return;
    }

    ComoThreadBlockingLeave leave = sLeave.load(std::memory_order_acquire);
    if (nullptr != leave) {
        leave();
    }
}

} // namespace como
