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

#ifndef __COMO_STRESS_CORELIB_H__
#define __COMO_STRESS_CORELIB_H__

#include "StressScenarios.h"

namespace como {
namespace stress {

/**
 * Whether libcore answers at all. One object is made here before the run
 * starts, so that a run which cannot reach it says so once instead of
 * recording the same fault once per iteration for hours.
 */
Boolean CorelibProbe(
    /* [in] */ WorkerContext& ctx);

/**
 * The collections: a map, a list, a linked list, a set and a stack, each one
 * made, filled, read back, and let go of. What they have to answer is known
 * before they are asked, so a collection that loses an entry, grows without
 * being filled, or keeps hold of what was removed says so at once.
 */
void CorelibCollections(
    /* [in] */ WorkerContext& ctx);

/**
 * What several threads use at once: a concurrent map, a concurrent queue, and
 * an atomic integer. The workers of the run are the contention, and what these
 * have to answer is exact even so - a queue keeps its order, and an atomic
 * integer never loses an increment.
 */
void CorelibConcurrent(
    /* [in] */ WorkerContext& ctx);

/**
 * Numbers: the math component, a seeded random, and the boxing that goes
 * between a value of the language and an object of the runtime. Round trips
 * both ways, with the answer worked out here and not taken from the component.
 */
void CorelibNumbers(
    /* [in] */ WorkerContext& ctx);

/**
 * Text, bits, properties and time: a string builder, the string itself, a bit
 * set, a property table, and a date and a calendar that have to agree about
 * what time it is.
 */
void CorelibTextTime(
    /* [in] */ WorkerContext& ctx);

/**
 * The collections that keep an order of their own: a tree map and a tree set
 * sorted by their comparator, a linked hash map that remembers the order the
 * entries were put in, the legacy hash table, and the synchronized vector.
 * The order is part of the answer here, and not only what is in them.
 */
void CorelibOrderedCollections(
    /* [in] */ WorkerContext& ctx);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_CORELIB_H__
