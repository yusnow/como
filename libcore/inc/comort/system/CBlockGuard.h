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

#ifndef COMORT_SYSTEM_CBLOCKGUARD_H_
#define COMORT_SYSTEM_CBLOCKGUARD_H_

#include "comort.system.IBlockGuard.h"
#include "_comort_system_CBlockGuard.h"
#include <comoobj.h>

namespace comort {
namespace system {

Coclass(CBlockGuard), public Object, public IBlockGuard {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetLaxPolicy(
        /* [out] */ IBlockGuardPolicy** policy) override;

    ECode GetThreadPolicy(
        /* [out] */ IBlockGuardPolicy** policy) override;

    ECode SetThreadPolicy(
        /* [in] */ IBlockGuardPolicy* policy) override;
};

}  // namespace system
}  // namespace comort

#endif  // COMORT_SYSTEM_CBLOCKGUARD_H_
