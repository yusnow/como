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

#ifndef COMO_UTIL_CSTDVECTORBASE_H_
#define COMO_UTIL_CSTDVECTORBASE_H_

#include "libcore.h"
#include "comosp.h"
#include "comotypekind.h"
#include <vector>

namespace como {
namespace util {

/*
 * The common storage and index-check helpers shared by all typed
 * std::vector coclasses (CStdVectorByte, CStdVectorChar, ...).
 */
template <typename T>
class CStdVectorBase {
protected:
    std::vector<T> mVector;

    ECode CheckGetIndex(Integer index) const {
        if (index < 0 || static_cast<size_t>(index) >= mVector.size()) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        return NOERROR;
    }

    ECode CheckSetIndex(Integer index) const
    {
        return CheckGetIndex(index);
    }

    ECode CheckInsertIndex(Integer index) const {
        if (index < 0 || static_cast<size_t>(index) > mVector.size()) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        return NOERROR;
    }
};

/*
 * Whether a count of elements of this width is one nothing can hold.
 *
 * The bytes it asks for are worked out in a Long, because what it takes is
 * the product of two things neither of which knows about the other: a count
 * near the top of what an Integer holds, and an element one or eight bytes
 * wide. Grown instead of asked for, what follows is not refused by anybody -
 * thirty-two thousand million bytes are reserved and then touched one page
 * after another, which takes the better part of an hour and answers nothing.
 * That is not a caller being told there is no room; it is a caller being
 * made to wait for bad news. So it is refused here, before any of it, and
 * what the vector had is left exactly as it was.
 */
template <typename T>
inline Boolean BeyondWhatAnybodyCanHold(
    /* [in] */ Integer count)
{
    const Long most = 2147483639LL;   // what an Integer holds, less eight

    return ((Long)count * (Long)sizeof(T)) > most;
}

}  // namespace util
}  // namespace como

/*
 * Declares the base interface (IStdVector) methods inside a coclass.
 */
#define STDVECTOR_BASE_DECL()                                        \
    ECode GetElementType(/* [out] */ como::TypeKind& type) override; \
    ECode GetSize(/* [out] */ Integer& size) override;               \
    ECode IsEmpty(/* [out] */ Boolean& empty) override;              \
    ECode GetCapacity(/* [out] */ Integer& capacity) override;       \
    ECode Reserve(/* [in] */ Integer capacity) override;             \
    ECode Resize(/* [in] */ Integer size) override;                  \
    ECode Clear() override;

/*
 * Declares the typed element methods of a typed sub-interface.
 * OutT is the element output type, InT is the element input type.
 */
#define STDVECTOR_TYPE_DECL(OutT, InT)                                         \
    ECode GetAt(/* [in] */ Integer index, /* [out] */ OutT& element) override; \
    ECode SetAt(/* [in] */ Integer index, /* [in] */ InT element) override;    \
    ECode GetFront(/* [out] */ OutT& element) override;                        \
    ECode GetBack(/* [out] */ OutT& element) override;                         \
    ECode PushBack(/* [in] */ InT element) override;                           \
    ECode PopBack() override;                                                  \
    ECode Insert(/* [in] */ Integer index, /* [in] */ InT element) override;   \
    ECode Erase(/* [in] */ Integer index) override;                            \
    ECode Resize(/* [in] */ Integer size, /* [in] */ InT element) override;

/*
 * Implements the base interface (IStdVector) methods for IClass.
 * EType is the como::TypeKind enumerator reported by GetElementType.
 */
#define STDVECTOR_BASE_IMPL(IClass, EType)                           \
    ECode IClass::GetElementType(/* [out] */ como::TypeKind& type) { \
        type = EType;                                                \
        return NOERROR;                                              \
    }                                                                \
    ECode IClass::GetSize(/* [out] */ Integer& size) {               \
        size = static_cast<Integer>(this->mVector.size());           \
        return NOERROR;                                              \
    }                                                                \
    ECode IClass::IsEmpty(/* [out] */ Boolean& empty) {              \
        empty = this->mVector.empty();                               \
        return NOERROR;                                              \
    }                                                                \
    ECode IClass::GetCapacity(/* [out] */ Integer& capacity) {       \
        capacity = static_cast<Integer>(this->mVector.capacity());   \
        return NOERROR;                                              \
    }                                                                \
    ECode IClass::Reserve(/* [in] */ Integer capacity) {             \
        if (capacity < 0) {                                          \
            return como::E_ILLEGAL_ARGUMENT_EXCEPTION;               \
        }                                                            \
        if (como::util::BeyondWhatAnybodyCanHold<                    \
                decltype(this->mVector)::value_type>(capacity)) {     \
            return como::E_OUT_OF_MEMORY_ERROR;                \
        }                                                            \
        this->mVector.reserve(static_cast<size_t>(capacity));        \
        return NOERROR;                                              \
    }                                                                \
    ECode IClass::Resize(/* [in] */ Integer size) {                  \
        if (size < 0) {                                              \
            return como::E_ILLEGAL_ARGUMENT_EXCEPTION;               \
        }                                                            \
        if (como::util::BeyondWhatAnybodyCanHold<                    \
                decltype(this->mVector)::value_type>(size)) {         \
            return como::E_OUT_OF_MEMORY_ERROR;                \
        }                                                            \
        this->mVector.resize(static_cast<size_t>(size));             \
        return NOERROR;                                              \
    }                                                                \
    ECode IClass::Clear() {                                          \
        this->mVector.clear();                                       \
        return NOERROR;                                              \
    }

/*
 * Implements the typed element methods for IClass.
 * OutT is the element output type, InT is the element input type.
 */
#define STDVECTOR_TYPE_IMPL(IClass, OutT, InT)                                 \
    ECode IClass::GetAt(/* [in] */ Integer index, /* [out] */ OutT& element) { \
        ECode ec = this->CheckGetIndex(index);                                 \
        if (FAILED(ec)) {                                                      \
            return ec;                                                         \
        }                                                                      \
        element = this->mVector[static_cast<size_t>(index)];                   \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::SetAt(/* [in] */ Integer index, /* [in] */ InT element) {    \
        ECode ec = this->CheckSetIndex(index);                                 \
        if (FAILED(ec)) {                                                      \
            return ec;                                                         \
        }                                                                      \
        this->mVector[static_cast<size_t>(index)] = element;                   \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::GetFront(/* [out] */ OutT& element) {                        \
        if (this->mVector.empty()) {                                           \
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;                \
        }                                                                      \
        element = this->mVector.front();                                       \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::GetBack(/* [out] */ OutT& element) {                         \
        if (this->mVector.empty()) {                                           \
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;                \
        }                                                                      \
        element = this->mVector.back();                                        \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::PushBack(/* [in] */ InT element) {                           \
        this->mVector.push_back(element);                                      \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::PopBack() {                                                  \
        if (this->mVector.empty()) {                                           \
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;                \
        }                                                                      \
        this->mVector.pop_back();                                              \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::Insert(/* [in] */ Integer index, /* [in] */ InT element) {   \
        ECode ec = this->CheckInsertIndex(index);                              \
        if (FAILED(ec)) {                                                      \
            return ec;                                                         \
        }                                                                      \
        this->mVector.insert(this->mVector.begin() + index, element);          \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::Erase(/* [in] */ Integer index) {                            \
        ECode ec = this->CheckGetIndex(index);                                 \
        if (FAILED(ec)) {                                                      \
            return ec;                                                         \
        }                                                                      \
        this->mVector.erase(this->mVector.begin() + index);                    \
        return NOERROR;                                                        \
    }                                                                          \
    ECode IClass::Resize(/* [in] */ Integer size, /* [in] */ InT element) {    \
        if (size < 0) {                                                        \
            return como::E_ILLEGAL_ARGUMENT_EXCEPTION;                         \
        }                                                                      \
        if (como::util::BeyondWhatAnybodyCanHold<                              \
                decltype(this->mVector)::value_type>(size)) {                   \
            return como::E_OUT_OF_MEMORY_ERROR;                          \
        }                                                                      \
        this->mVector.resize(static_cast<size_t>(size), element);              \
        return NOERROR;                                                        \
    }

#endif  // COMO_UTIL_CSTDVECTORBASE_H_
