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

#include "como/util/CStdVector.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(CStdVector, SyncObject, IStdVector);
COMO_OBJECT_IMPL(CStdVector);

ECode CStdVector::Constructor()
{
    return NOERROR;
}

ECode CStdVector::GetStdVector(
    /* [out] */ HANDLE& stdvec)
{
    stdvec = reinterpret_cast<HANDLE>(&mVector);
    return NOERROR;
}

ECode CStdVector::SetStdVector(
    /* [in] */ HANDLE stdvec)
{
    if (stdvec == 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVector = *reinterpret_cast<std::vector<void*>*>(stdvec);
    return NOERROR;
}

ECode CStdVector::GetSize(
    /* [out] */ Integer& size)
{
    size = mVector.size();
    return NOERROR;
}

ECode CStdVector::IsEmpty(
    /* [out] */ Boolean& empty)
{
    empty = mVector.empty();
    return NOERROR;
}

ECode CStdVector::GetCapacity(
    /* [out] */ Integer& capacity)
{
    capacity = mVector.capacity();
    return NOERROR;
}

ECode CStdVector::Reserve(
    /* [in] */ Integer capacity)
{
    if (capacity < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVector.reserve(capacity);
    return NOERROR;
}

ECode CStdVector::Resize(
    /* [in] */ Integer size)
{
    if (size < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVector.resize(size);
    return NOERROR;
}

ECode CStdVector::Resize(
    /* [in] */ Integer size,
    /* [in] */ HANDLE value)
{
    if (size < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVector.resize(size, reinterpret_cast<void*>(value));
    return NOERROR;
}

ECode CStdVector::GetAt(
    /* [in] */ Integer index,
    /* [out] */ HANDLE& element)
{
    if (index < 0 || index >= static_cast<Integer>(mVector.size())) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    element = reinterpret_cast<HANDLE>(mVector[index]);
    return NOERROR;
}

ECode CStdVector::SetAt(
    /* [in] */ Integer index,
    /* [in] */ HANDLE element)
{
    if (index < 0 || index >= static_cast<Integer>(mVector.size())) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mVector[index] = reinterpret_cast<void*>(element);
    return NOERROR;
}

ECode CStdVector::GetFront(
    /* [out] */ HANDLE& element)
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    element = reinterpret_cast<HANDLE>(mVector.front());
    return NOERROR;
}

ECode CStdVector::GetBack(
    /* [out] */ HANDLE& element)
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    element = reinterpret_cast<HANDLE>(mVector.back());
    return NOERROR;
}

ECode CStdVector::PushBack(
    /* [in] */ HANDLE element)
{
    mVector.push_back(reinterpret_cast<void*>(element));
    return NOERROR;
}

ECode CStdVector::PopBack()
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mVector.pop_back();
    return NOERROR;
}

ECode CStdVector::Insert(
    /* [in] */ Integer index,
    /* [in] */ HANDLE element)
{
    if (index < 0 || index > static_cast<Integer>(mVector.size())) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mVector.insert(mVector.begin() + index, reinterpret_cast<void*>(element));
    return NOERROR;
}

ECode CStdVector::Erase(
    /* [in] */ Integer index)
{
    if (index < 0 || index >= static_cast<Integer>(mVector.size())) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mVector.erase(mVector.begin() + index);
    return NOERROR;
}

ECode CStdVector::Clear()
{
    mVector.clear();
    return NOERROR;
}

ECode CStdVector::Swap(
    /* [in] */ IInterface* other)
{
    IStdVector* o = IStdVector::Probe(other);
    if (o == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    HANDLE otherVec;
    ECode ec = o->GetStdVector(otherVec);
    if (FAILED(ec)) {
        return ec;
    }
    if (otherVec == 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVector.swap(*reinterpret_cast<std::vector<void*>*>(otherVec));
    return NOERROR;
}

ECode CStdVector::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    IStdVector* o = IStdVector::Probe(other);
    if (o == nullptr) {
        result = -1;
        return NOERROR;
    }

    HANDLE otherVec;
    ECode ec = o->GetStdVector(otherVec);
    if (FAILED(ec)) {
        result = -1;
        return ec;
    }
    if (otherVec == 0) {
        result = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::vector<void*>* ov = reinterpret_cast<std::vector<void*>*>(otherVec);
    if (mVector.size() < ov->size()) {
        result = -1;
    }
    else if (mVector.size() > ov->size()) {
        result = 1;
    }
    else {
        result = 0;
        for (size_t i = 0; i < mVector.size(); i++) {
            if (mVector[i] < (*ov)[i]) {
                result = -1;
                break;
            }
            if (mVector[i] > (*ov)[i]) {
                result = 1;
                break;
            }
        }
    }
    return NOERROR;
}

} // namespace util
} // namespace como
