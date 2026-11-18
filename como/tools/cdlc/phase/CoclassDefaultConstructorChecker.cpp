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

#include "phase/CoclassDefaultConstructorChecker.h"
#include "ast/Method.h"
#include "util/Logger.h"

namespace cdlc {

static const char* TAG = "cdlc";

/** The reserved name of the interface the static methods of a coclass stand in. */
static const char* STATIC_INTERFACE_NAME = "Class";

bool CoclassDefaultConstructorChecker::Process()
{
    if (nullptr == mModule) {
        return true;
    }

    for (int i = 0;  i < mModule->GetCoclassNumber();  i++) {
        AutoPtr<CoclassType> coclass = mModule->GetCoclass(i);
        if (nullptr == coclass) {
            continue;
        }
        if (! HasStaticMethods(coclass)) {
            continue;
        }
        if (CanBeMadeWithoutArguments(coclass)) {
            continue;
        }

        Logger::W(TAG,
                "module \"%s\": coclass \"%s\" carries static methods (the "
                "interface \"%s\") but cannot be made without arguments: none "
                "of its constructors takes no parameter, so no object of it can "
                "stand behind those static methods and they cannot be reached. "
                "Add a constructor that takes none, e.g. \"Constructor();\", or "
                "move the static methods somewhere they do not need an object of "
                "this kind. (A hint: nothing was refused and nothing was "
                "changed.)",
                mModule->GetName().string(),
                coclass->GetName().string(),
                STATIC_INTERFACE_NAME);
    }

    return true;
}

bool CoclassDefaultConstructorChecker::HasStaticMethods(
    /* [in] */ CoclassType* coclass)
{
    for (int i = 0;  i < coclass->GetInterfaceNumber();  i++) {
        AutoPtr<InterfaceType> interface = coclass->GetInterface(i);
        if (interface == nullptr) {
            continue;
        }
        if (interface->GetName().Equals(STATIC_INTERFACE_NAME)) {
            return true;
        }
    }
    return false;
}

bool CoclassDefaultConstructorChecker::CanBeMadeWithoutArguments(
    /* [in] */ CoclassType* coclass)
{
    /**
     * A coclass that declares no constructor at all has the default one, and
     * one whose only constructor was deleted (`Constructor() = deleted`) has
     * none: the first is a yes, the second a no.
     */
    if (coclass->IsConstructorDeleted()) {
        return false;
    }

    int number = coclass->GetConstructorNumber();
    if (0 == number) {
        return true;
    }

    for (int i = 0;  i < number;  i++) {
        AutoPtr<Method> constructor = coclass->GetConstructor(i);
        if (constructor == nullptr) {
            continue;
        }
        if (constructor->IsDeleted()) {
            continue;
        }
        if (0 == constructor->GetParameterNumber()) {
            return true;
        }
    }
    return false;
}

} // namespace cdlc
