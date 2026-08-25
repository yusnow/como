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

Coclass(CStdVectorInterface)
    , public SyncObject
    , public IStdVector
    , public IStdVectorInterface
    , public CStdVectorBase<AutoPtr<IInterface>>
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor();

    STDVECTOR_BASE_DECL();

    /*
     * The element methods are declared by hand instead of expanding the
     * STDVECTOR_TYPE_DECL macro, because an interface element owns the
     * lifetime of the referred object. Following the reflection helpers,
     * every input element is a raw IInterface* that the implementation
     * takes over with an AutoPtr<IInterface>; every output element is
     * returned through an AutoPtr<IInterface>& reference.
     */

    ECode GetAt(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override;

    ECode SetAt(
        /* [in] */ Integer index,
        /* [in] */ IInterface* element) override;

    ECode GetFront(
        /* [out] */ AutoPtr<IInterface>& element) override;

    ECode GetBack(
        /* [out] */ AutoPtr<IInterface>& element) override;

    ECode PushBack(
        /* [in] */ IInterface* element) override;

    ECode PopBack() override;

    ECode Insert(
        /* [in] */ Integer index,
        /* [in] */ IInterface* element) override;

    ECode Erase(
        /* [in] */ Integer index) override;

    ECode Resize(
        /* [in] */ Integer size,
        /* [in] */ IInterface* element) override;

    /*
     * The functional operations below accept their callbacks as interface
     * pointers (IPredicate/IFunction/IBinaryOperator), because COMO
     * interface parameters cannot carry C++ function objects. The callbacks
     * are probed on the caller side and every produced interface is taken
     * over by an AutoPtr.
     */

    ECode Filter(
        /* [in] */ IInterface* predicate,
        /* [out] */ AutoPtr<IStdVectorInterface>& result) override;

    ECode Map(
        /* [in] */ IInterface* mapper,
        /* [out] */ AutoPtr<IStdVectorInterface>& result) override;

    ECode Reduce(
        /* [in] */ IInterface* reducer,
        /* [in] */ IInterface* identity,
        /* [out] */ AutoPtr<IInterface>& result) override;
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_CSTDVECTORINTERFACE_H__
