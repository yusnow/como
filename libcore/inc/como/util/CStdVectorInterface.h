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

#ifndef __COMO_UTIL_CSTDVECTORINTERFACE_H__
#define __COMO_UTIL_CSTDVECTORINTERFACE_H__

#include "como/core/SyncObject.h"
#include "como.util.IStdVector.h"
#include "como.util.IStdVectorInterface.h"
#include "_como_util_CStdVectorInterface.h"
#include "como/util/CStdVectorBase.h"

using como::core::SyncObject;

namespace como {
namespace util {

typedef AutoPtr<IInterface> IInterfacePtr;

Coclass(CStdVectorInterface)
    , public SyncObject
    , public IStdVector
    , public IStdVectorInterface
    , public CStdVectorBase<IInterfacePtr>
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor();

    STDVECTOR_BASE_DECL();

    STDVECTOR_TYPE_DECL(IInterfacePtr, IInterface*);
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_CSTDVECTORINTERFACE_H__
