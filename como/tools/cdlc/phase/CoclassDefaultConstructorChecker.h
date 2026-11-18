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

#ifndef __CDLC_COCLASSDEFAULTCONSTRUCTORCHECKER_H__
#define __CDLC_COCLASSDEFAULTCONSTRUCTORCHECKER_H__

#include "ast/CoclassType.h"
#include "ast/Module.h"
#include "parser/Phase.h"

namespace cdlc {

/**
 * What a module is told after it was compiled: a coclass that carries the
 * interface "Class" - the reserved one the static methods of it are called
 * through - has to be made without arguments.
 *
 * The reason is that the static methods are reached through an object of the
 * coclass: whoever wants to call one asks the component for an object of that
 * kind and calls through the interface "Class" of it. A coclass whose every
 * constructor takes arguments cannot be made like that, so its static methods
 * cannot be reached at all - not without making an object the long way round
 * first, which is not something a caller of a static method should have to
 * know about.
 *
 * This is a hint and not a refusal: cdlc says what it found and goes on, and
 * what to do about it - add a constructor taking no arguments, or keep the
 * statics where they are - is the provider's call. Nothing here changes what
 * is generated.
 *
 * It is a phase, and one that has to run BEFORE the class object builder:
 * that builder rewrites every constructor into a "CreateObject" that takes the
 * interface id and the object to fill in besides the parameters the
 * constructor was declared with, so after it has run no constructor takes
 * none any more and every coclass would look like it had no constructor that
 * can be called without arguments.
 */
class CoclassDefaultConstructorChecker
    : public Phase
{
public:
    inline CoclassDefaultConstructorChecker();

    /**
     * Says, for every coclass of the module that carries static methods but
     * cannot be made without arguments, that this is so. Nothing is refused:
     * this answers true whatever it found.
     */
    bool Process() override;

private:
    /**
     * Whether the coclass carries the interface "Class", which is where its
     * static methods stand.
     */
    static bool HasStaticMethods(
        /* [in] */ CoclassType* coclass);

    /**
     * Whether an object of the coclass can be made without arguments: either
     * no constructor was declared (the default one stands) or one of those
     * declared takes nothing. A coclass whose constructor was deleted cannot
     * be made at all, which counts as a no.
     */
    static bool CanBeMadeWithoutArguments(
        /* [in] */ CoclassType* coclass);

private:
    Module* mModule = nullptr;
};

CoclassDefaultConstructorChecker::CoclassDefaultConstructorChecker()
{
    mModule = mWorld->GetWorkingModule();
}

} // namespace cdlc

#endif // __CDLC_COCLASSDEFAULTCONSTRUCTORCHECKER_H__
