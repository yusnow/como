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

#ifndef COMO_CORE_CSYSTEM_H_
#define COMO_CORE_CSYSTEM_H_

#include "como.core.ISystem.h"
#include "como.core.SystemStatic.Class.h"
#include "_como_core_CSystem.h"
#include <comoobj.h>

namespace como {
namespace core {

Coclass(CSystem), public Object, public ISystem, public SystemStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetCurrentTimeMillis(
        /* [out] */ Long& millis) override;

    ECode GetNanoTime(
        /* [out] */ Long& time) override;

    ECode GetSecurityManager(
        /* [out] */ AutoPtr<ISecurityManager>& manager) override;

    ECode GetProperty(
        /* [in] */ const String& key,
        /* [out] */ String& value) override;

    ECode GetProperty(
        /* [in] */ const String& key,
        /* [in] */ const String& def,
        /* [out] */ String& value) override;

    ECode GetEnv(
        /* [in] */ const String& name,
        /* [out] */ String& value) override;

    ECode GetLineSeparator(
        /* [out] */ String& value) override;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CSYSTEM_H_
