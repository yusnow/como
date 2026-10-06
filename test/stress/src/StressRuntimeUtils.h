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

#ifndef __COMO_STRESS_RUNTIME_UTILS_H__
#define __COMO_STRESS_RUNTIME_UTILS_H__

#include "StressScenarios.h"

namespace como {
namespace stress {

/**
 * The runtime's own toolkit, drawn at random: the string helpers, the block
 * allocator that cuts one buffer into pieces, and what it says about the
 * processes it shares the machine with. None of these are objects, none of
 * them are channels, and none of them were being drawn before - which is the
 * whole of the reason for this file, because what a caller meets most often is
 * what it asks about most often.
 *
 * These are NOT asked "does it succeed". They are asked the one thing that
 * holds whatever the answer turns out to be:
 *
 *   - it neither writes nor reads outside the buffer it was handed - checked
 *     with bytes armed either side of every destination, so that a single byte
 *     past the end is seen;
 *   - what it writes ends inside the room it was told about, NUL included;
 *   - a piece it hands out of a pool lies inside that pool, and it hands out
 *     no more pieces than that pool holds;
 *   - asked about a process that is not there, it answers nothing rather than
 *     an answer about something else;
 *   - the two spellings of a uuid64 agree on the machine they name, and the
 *     one that takes a number from elsewhere leaves that number's half alone.
 *
 * Those are properties a caller can insist on without already knowing what the
 * right answer is, and that is what makes them worth asking at random.
 */
void RuntimeUtils(
    /* [in] */ WorkerContext& ctx);

/**
 * One round of the above, picked and shaped by `seedHint` so that a failure
 * comes with the draw that produced it.
 */
void RandomRuntimeUtils(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Long seedHint);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_RUNTIME_UTILS_H__
