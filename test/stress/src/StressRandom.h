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

#ifndef __COMO_STRESS_RANDOM_H__
#define __COMO_STRESS_RANDOM_H__

#include "StressCommon.h"
#include "StressScenarios.h"

namespace como {
namespace stress {

/**
 * How hard the randomized run pushes. It decides how many objects are around
 * at once, how much of each pass is work and how much of it is waiting, and
 * how often the service side is called instead of this process.
 */
enum class Intensity
{
    Low,
    Medium,
    High
};

/**
 * One failure of the randomized run, kept whole. A seed on its own only says
 * how to run it again; these are the other half - where in that run to look,
 * and what was being done there. It is what turns a crash nobody can see twice
 * into something somebody can walk up to.
 */
struct RandomFailure
{
    Boolean     recorded;
    Long        seed;
    Integer     workerIndex;
    Long        opNumber;
    char        operation[48];
    char        channel[16];
    char        detail[192];
    char        history[2048];

    RandomFailure();
};

/**
 * The seed the whole run draws from, decided before anything else happens.
 * Zero asks for one to be drawn from the clock and the pid, which is what a
 * run does that has no reason to be the same as any other; --seed is how a
 * failure is asked for again, and it is the first thing every fault report
 * says.
 */
Long ChooseSeed(
    /* [in] */ StressConfig& config);

/**
 * One worker of the randomized run. Every worker draws from a stream of its
 * own derived from the same seed, so that what each of them does next is
 * decided before it does it even though the order the threads take turns in is
 * not something anybody decides.
 */
void RunRandomWorker(
    /* [in] */ WorkerContext& ctx);

/**
 * The first failure the run had, or one whose recorded is false if it had
 * none.
 */
const RandomFailure& LastFailure();

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_RANDOM_H__
