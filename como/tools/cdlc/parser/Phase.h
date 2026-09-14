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

#ifndef __CDLC_PHASE_H__
#define __CDLC_PHASE_H__

#include "parser/World.h"
#include "util/LightRefBase.h"

namespace cdlc {

class Phase
    : public LightRefBase
{
public:
    inline Phase();

    virtual bool Process() = 0;

protected:
    /**
     * Find a type by name, first in "module" (the module being compiled), then
     * in the other modules known by World (the compiler-rt module, which holds
     * the builtin types, and the dependent ones, i.e. comort). A type found
     * outside "module" is cloned into it, just like Parser::FindType does.
     */
    static inline AutoPtr<Type> FindType(
        /* [in] */ World* world,
        /* [in] */ Module* module,
        /* [in] */ const String& typeName);

    AutoPtr<World> mWorld;
};

Phase::Phase()
{
    mWorld = World::GetInstance();
}

inline AutoPtr<Type> Phase::FindType(
    /* [in] */ World* world,
    /* [in] */ Module* module,
    /* [in] */ const String& typeName)
{
    if (nullptr == module) {
        return nullptr;
    }

    AutoPtr<Type> type = module->FindType(typeName);
    if ((nullptr == type) && (nullptr != world)) {
        type = world->FindType(typeName);
        if (nullptr != type) {
            type = type->Clone(module, true);
        }
    }

    return type;
}

}

#endif // __CDLC_PHASE_H__
