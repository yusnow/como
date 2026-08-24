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

#include "como/util/CStdVectorInterface.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_2(CStdVectorInterface, SyncObject, IStdVector, IStdVectorInterface);
COMO_OBJECT_IMPL(CStdVectorInterface);

ECode CStdVectorInterface::Constructor()
{
    return NOERROR;
}

STDVECTOR_BASE_IMPL(CStdVectorInterface, como::TypeKind::Interface)

/*
 * The element methods below are implemented by hand instead of expanding
 * the STDVECTOR_TYPE_IMPL macro, because an interface element owns the
 * lifetime of the referred object. Following the reflection helpers, every
 * input IInterface* is taken over by an AutoPtr<IInterface> immediately,
 * so the container keeps the object alive; every output element is
 * returned through an AutoPtr<IInterface>& reference.
 */

ECode CStdVectorInterface::GetAt(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& element)
{
    ECode ec = CheckGetIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    element = mVector[static_cast<size_t>(index)];
    return NOERROR;
}

ECode CStdVectorInterface::SetAt(
    /* [in] */ Integer index,
    /* [in] */ IInterface* element)
{
    ECode ec = CheckSetIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    mVector[static_cast<size_t>(index)] = AutoPtr<IInterface>(element);
    return NOERROR;
}

ECode CStdVectorInterface::GetFront(
    /* [out] */ AutoPtr<IInterface>& element)
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    element = mVector.front();
    return NOERROR;
}

ECode CStdVectorInterface::GetBack(
    /* [out] */ AutoPtr<IInterface>& element)
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    element = mVector.back();
    return NOERROR;
}

ECode CStdVectorInterface::PushBack(
    /* [in] */ IInterface* element)
{
    mVector.push_back(AutoPtr<IInterface>(element));
    return NOERROR;
}

ECode CStdVectorInterface::PopBack()
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    mVector.pop_back();
    return NOERROR;
}

ECode CStdVectorInterface::Insert(
    /* [in] */ Integer index,
    /* [in] */ IInterface* element)
{
    ECode ec = CheckInsertIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    mVector.insert(mVector.begin() + index, AutoPtr<IInterface>(element));
    return NOERROR;
}

ECode CStdVectorInterface::Erase(
    /* [in] */ Integer index)
{
    ECode ec = CheckGetIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    mVector.erase(mVector.begin() + index);
    return NOERROR;
}

ECode CStdVectorInterface::Resize(
    /* [in] */ Integer size,
    /* [in] */ IInterface* element)
{
    if (size < 0) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mVector.resize(static_cast<size_t>(size), AutoPtr<IInterface>(element));
    return NOERROR;
}

} // namespace util
} // namespace como
