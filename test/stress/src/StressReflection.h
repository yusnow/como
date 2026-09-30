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

#ifndef __COMO_STRESS_REFLECTION_H__
#define __COMO_STRESS_REFLECTION_H__

#include "StressScenarios.h"

namespace como {
namespace stress {

/**
 * What one method says about the arguments it takes: how many there are, that
 * the array the component fills has one in every place, and that each of them
 * knows its own name, its place, whether it goes in or comes out, and what
 * kind of value it is.
 *
 * The number and the array are built the first time somebody asks and read by
 * everybody after that, and every check here is a check of both: a list that
 * was half built when a thread read it is a list with holes in it, and the
 * holes are what the soak run is looking for.
 */
void ReflectionParameters(
    /* [in] */ WorkerContext& ctx);

/**
 * The same walk one level up: the interfaces of a coclass, the methods an
 * interface says it has, and the one method that is asked for by name and
 * signature, which has to be the one the walk found. What an interface has to
 * refuse - a method it does not have - is asked for here too.
 */
void ReflectionInterfaces(
    /* [in] */ WorkerContext& ctx);

/**
 * The enumerations and the constants of a component: how many enumerators an
 * enumeration has, that the array has one in every place, that each of them
 * answers with a name and a value of its own, and that what an enumeration
 * says about itself and what its enumerators say about it agree.
 */
void ReflectionEnumerationsAndConstants(
    /* [in] */ WorkerContext& ctx);

/**
 * Calling through the metadata with every kind of argument the language has,
 * and not only with an Integer: a method of sixteen scalars, one of a String,
 * and one of an enumeration, each of them given its inputs through an argument
 * list and asked for its outputs through one. What comes back has to be what
 * went in.
 */
void ReflectionTypeMatrix(
    /* [in] */ WorkerContext& ctx);

/**
 * The same questions asked of a component two orders of magnitude larger than
 * the one under test: libcore, whose coclasses nobody in this process has
 * asked about before the run starts walking them. It is where a list that is
 * built when it is first asked for is asked for for the first time, over and
 * over, which is the only way to make that happen more than once.
 */
void ReflectionBigComponent(
    /* [in] */ WorkerContext& ctx);

/**
 * A burst of threads asking one coclass nobody has asked about before for its
 * methods, their parameters and an argument list, all of them at the same
 * moment. This is the one that asks whether the building is safe when it is
 * several threads that arrive while it is being done: the others ask it of
 * lists that were built long ago.
 */
void ReflectionConcurrentBuild(
    /* [in] */ WorkerContext& ctx);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_REFLECTION_H__
