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

#include "como.core.IArray.h"
#include "como/util/Arrays.h"
#include "como/util/Objects.h"
#include <comolog.h>
#include <comoobj.h>

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IArray;

namespace como {
namespace util {

Boolean Objects::Equals(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b)
{
    if (a == b) {
        return true;
    }
    if ((nullptr == a) || (nullptr == b)) {
        return false;
    }
    return Object::Equals(a, b);
}

Boolean Objects::DeepEquals(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b)
{
    if (a == b) {
        return true;
    }
    if ((nullptr == a) || (nullptr == b)) {
        return false;
    }

    IArray* arrayA = IArray::Probe(a);
    IArray* arrayB = IArray::Probe(b);
    if ((nullptr == arrayA) || (nullptr == arrayB)) {
        return Object::Equals(a, b);
    }

    Long lengthA;
    Long lengthB;
    arrayA->GetLength(lengthA);
    arrayB->GetLength(lengthB);
    if (lengthA != lengthB) {
        return false;
    }

    for (Long i = 0; i < lengthA; i++) {
        AutoPtr<IInterface> elementA;
        AutoPtr<IInterface> elementB;
        arrayA->Get(i, elementA);
        arrayB->Get(i, elementB);
        if (!DeepEquals(elementA, elementB)) {
            return false;
        }
    }
    return true;
}

Integer Objects::GetHashCode(
    /* [in] */ IInterface* o)
{
    return (nullptr == o) ? 0 : (Integer)Object::GetHashCode(o);
}

Integer Objects::Hash(
    /* [in] */ const Array<IInterface*>& values)
{
    return Arrays::GetHashCode(values);
}

Integer Objects::Hash(
    /* [in] */ IInterface* value)
{
    Array<IInterface*> values(1);
    if (values.IsNull()) {
        return 0;
    }
    values.Set(0, value);
    return Arrays::GetHashCode(values);
}

Integer Objects::Hash(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b)
{
    Array<IInterface*> values(2);
    if (values.IsNull()) {
        return 0;
    }
    values.Set(0, a);
    values.Set(1, b);
    return Arrays::GetHashCode(values);
}

String Objects::ToString(
    /* [in] */ IInterface* o)
{
    return Object::ToString(o);
}

String Objects::ToString(
    /* [in] */ IInterface* o,
    /* [in] */ const String& nullDefault)
{
    return (nullptr == o) ? nullDefault : Object::ToString(o);
}

ECode Objects::Compare(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b,
    /* [in] */ IComparator* c,
    /* [out] */ Integer& result)
{
    if (nullptr == c) {
        Logger::E("Objects", "The comparator must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }
    return c->Compare(a, b, result);
}

ECode Objects::RequireNonNull(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        Logger::E("Objects", "The object must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }
    return NOERROR;
}

ECode Objects::RequireNonNull(
    /* [in] */ IInterface* obj,
    /* [in] */ const String& message)
{
    if (nullptr == obj) {
        Logger::E("Objects", "%s", message.string());
        return E_NULL_POINTER_EXCEPTION;
    }
    return NOERROR;
}

ECode Objects::RequireNonNull(
    /* [in] */ IInterface* obj,
    /* [in] */ const String& message,
    /* [out] */ IInterface** result)
{
    VALIDATE_NOT_NULL(result);

    if (nullptr == obj) {
        Logger::E("Objects", "%s", message.string());
        *result = nullptr;
        return E_NULL_POINTER_EXCEPTION;
    }
    *result = obj;
    REFCOUNT_ADD(*result);
    return NOERROR;
}

Boolean Objects::IsNull(
    /* [in] */ IInterface* o)
{
    return nullptr == o;
}

Boolean Objects::NonNull(
    /* [in] */ IInterface* o)
{
    return nullptr != o;
}

ECode Objects::CheckIndex(
    /* [in] */ Integer index,
    /* [in] */ Integer length,
    /* [out] */ Integer& result)
{
    if ((index < 0) || (index >= length)) {
        Logger::E("Objects", "Index %d is out of bounds for length %d.", index, length);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    result = index;
    return NOERROR;
}

ECode Objects::CheckFromToIndex(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ Integer length,
    /* [out] */ Integer& result)
{
    if ((fromIndex < 0) || (fromIndex > toIndex) || (toIndex > length)) {
        Logger::E("Objects", "Range [%d, %d) is out of bounds for length %d.", fromIndex, toIndex,
                  length);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    result = fromIndex;
    return NOERROR;
}

ECode Objects::CheckFromIndexSize(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer size,
    /* [in] */ Integer length,
    /* [out] */ Integer& result)
{
    /**
     * The three are asked the way java asks them: a length that is not there
     * is refused on its own, and the size is measured against what is left of
     * the length after the start. Asking instead whether the size is larger
     * than length - size and than length - from lets a length of the smallest
     * Integer through whenever no size is asked for, because that subtraction
     * wraps round to the largest one.
     */
    if ((length < 0) || (fromIndex < 0) || (size < 0) ||
        (size > length - fromIndex)) {
        Logger::E("Objects", "Range [%d, %d + %d) is out of bounds for length %d.", fromIndex,
                  fromIndex, size, length);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    result = fromIndex;
    return NOERROR;
}

Integer Objects::HashArray(
    /* [in] */ IInterface* o)
{
    return (nullptr == o) ? 0 : (Integer)Object::GetHashCode(o);
}

}  // namespace util
}  // namespace como
