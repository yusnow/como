//=========================================================================
// Copyright (C) 2026 C++ Component Model(COMO) Open Source Project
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

#include "innerdef.h"
#include "como/core/Math.h"
#include "como/core/StringUtils.h"
#include "como/util/AbstractList.h"
#include "como/util/Arrays.h"
#include "como.core.IComparable.h"
#include "como.io.ISerializable.h"
#include "como.util.IRandomAccess.h"
#include <algorithm>
#include <comoobj.h>
#include <comolog.h>

using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::IComparable;
using como::core::Math;
using como::core::StringUtils;
using como::io::IID_ISerializable;
using como::io::ISerializable;
using como::util::IID_IRandomAccess;
using como::util::IRandomAccess;
using como::util::IIterator;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;

namespace como {
namespace util {

ECode Arrays::RangeCheck(
    /* [in] */ Integer arrayLength,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    if (fromIndex > toIndex) {
        Logger::E("Arrays", "fromIndex(%d) > toIndex(%d)", fromIndex, toIndex);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (fromIndex < 0) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (toIndex > arrayLength) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------
// Sorting and copying runs: java's Arrays.sort and Arrays.copyOfRange.
//-------------------------------------------------------------------------

namespace {

/**
 * The run a sort asks for, checked the way java checks it: a run that runs
 * backwards is not a run at all, and one that stands outside the array is
 * past its end.
 */
ECode ASortedRange(
    /* [in] */ Integer length,
    /* [in] */ Integer from,
    /* [in] */ Integer to)
{
    if (from > to) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (from < 0 || to > length) {
        return como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

/**
 * The run a copy asks for: where it begins has to stand inside the array, and
 * where it ends may reach past it - what is not there is filled with nothing,
 * which is what java's copyOfRange does.
 */
ECode ACopiedRange(
    /* [in] */ Integer length,
    /* [in] */ Integer from,
    /* [in] */ Integer to)
{
    if (from > to) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (from < 0 || from > length) {
        return como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

/** Sorts a run of elements that are compared as they stand. */
template<typename T>
void SortPrimitive(
    /* [in] */ Array<T>& a,
    /* [in] */ Integer from,
    /* [in] */ Integer to)
{
    T* run = a.GetPayload();
    std::sort(run + from, run + to);
}

/** Copies a run of elements that are values, filling what is not there. */
template<typename T>
ECode CopyPrimitive(
    /* [in] */ const Array<T>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<T>** newArray)
{
    ECode ec = ACopiedRange(original.GetLength(), from, to);
    if (FAILED(ec)) {
        return ec;
    }
    Integer length = to - from;
    Array<T> copy(length);
    if (copy.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer n = Math::Min(to, (Integer)original.GetLength()) - from;
    for (Integer i = 0; i < n; i++) {
        copy[i] = original[from + i];
    }
    *newArray = new Array<T>(copy);
    return (*newArray == nullptr) ? E_OUT_OF_MEMORY_ERROR : NOERROR;
}

/**
 * The order two elements of an array of objects are put in: their natural one
 * (IComparable) or the comparator given. What a comparison answers when it
 * fails is kept, since a sort that cannot order two elements must not answer
 * as one that did.
 */
class AnElementOrder
{
public:
    AnElementOrder(
        /* [in] */ IComparator* comparator,
        /* [in] */ Boolean natural)
        : mComparator(comparator)
        , mNatural(natural)
    {}

    Boolean operator()(
        /* [in] */ IInterface* one,
        /* [in] */ IInterface* other)
    {
        if (NOERROR != mError) {
            return false;
        }
        Integer result = 0;
        ECode ec;
        if (mNatural) {
            AutoPtr<IComparable> left = IComparable::Probe(one);
            AutoPtr<IComparable> right = IComparable::Probe(other);
            if (left == nullptr || right == nullptr) {
                // java answers ClassCastException for an element that cannot be
                // compared; this tree has no such code, and what it answers is
                // the one it answers for an element that is not what it must be.
                mError = E_ILLEGAL_ARGUMENT_EXCEPTION;
                return false;
            }
            ec = left->CompareTo(other, result);
        }
        else {
            ec = mComparator->Compare(one, other, result);
        }
        if (FAILED(ec)) {
            mError = ec;
            return false;
        }
        return result < 0;
    }

public:
    ECode mError = NOERROR;

private:
    IComparator* mComparator;
    Boolean mNatural;
};

}  // namespace

namespace {

/** The text of the parts, held between square brackets and parted by a comma
 * and a space, which is how java writes an array. */
void JoinParts(
    /* [in] */ const Array<String>& parts,
    /* [out] */ String& result)
{
    String text = "[";
    for (Integer i = 0; i < parts.GetLength(); i++) {
        if (i > 0) {
            text += ", ";
        }
        text += parts[i];
    }
    text += "]";
    result = text;
}

/** One character as text, which is what java writes for an element of a char
 * array. */
String ACharAsText(
    /* [in] */ Char c)
{
    Array<Char> one(1);
    if (one.IsNull()) {
        // What cannot be made is answered as nothing rather than taken as if
        // it stood there.
        return String("");
    }
    one[0] = c;
    return String(one);
}

}  // namespace

ECode Arrays::CheckOffsetAndCount(
    /* [in] */ Integer arrayLength,
    /* [in] */ Integer offset,
    /* [in] */ Integer count)
{
    if ((offset | count) < 0 || offset > arrayLength || arrayLength - offset < count) {
        return como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

Integer Arrays::BinarySearch(
    /* [in] */ const Array<Long>& a,
    /* [in] */ Long key)
{
    return BinarySearch0(a, 0, a.GetLength(), key);
}

Integer Arrays::BinarySearch0(
    /* [in] */ const Array<Long>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ Long key)
{
    Integer low = fromIndex;
    Integer high = toIndex - 1;

    while (low <= high) {
        /* The two ends are added before they are shifted, and the sum of the two
           widest there are does not fit in a signed one: it is added as
           unsigned, which is what the shift right is worked out from. */
        Integer mid = ((UInteger)low + (UInteger)high) >> 1;
        Long midVal = a[mid];

        if (midVal < key) {
            low = mid + 1;
        } else if (midVal > key) {
            high = mid - 1;
        } else {
            return mid;  // key found
        }
    }
    return -(low + 1);  // key not found.
}

Integer Arrays::BinarySearch(
    /* [in] */ const Array<String>& a,
    /* [in] */ const String& key)
{
    return BinarySearch0(a, 0, a.GetLength(), key);
}

Integer Arrays::BinarySearch0(
    /* [in] */ const Array<String>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ String key)
{
    Integer low = fromIndex;
    Integer high = toIndex - 1;

    while (low <= high) {
        /* The two ends are added before they are shifted, and the sum of the two
           widest there are does not fit in a signed one: it is added as
           unsigned, which is what the shift right is worked out from. */
        Integer mid = ((UInteger)low + (UInteger)high) >> 1;
        Integer cmp = a[mid].Compare(key);

        if (cmp < 0) {
            low = mid + 1;
        } else if (cmp > 0) {
            high = mid - 1;
        } else {
            return mid;  // key found
        }
    }
    return -(low + 1);  // key not found.
}

Integer Arrays::BinarySearch(
    /* [in] */ const Array<IInterface*>& a,
    /* [in] */ IInterface* key,
    /* [in] */ IComparator* c)
{
    return BinarySearch0(a, 0, a.GetLength(), key, c);
}

Integer Arrays::BinarySearch0(
    /* [in] */ const Array<IInterface*>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ IInterface* key)
{
    Integer low = fromIndex;
    Integer high = toIndex - 1;

    while (low <= high) {
        /* The two ends are added before they are shifted, and the sum of the two
           widest there are does not fit in a signed one: it is added as
           unsigned, which is what the shift right is worked out from. */
        Integer mid = ((UInteger)low + (UInteger)high) >> 1;
        IComparable* midVal = IComparable::Probe(a[mid]);
        CHECK(nullptr != midVal);
        Integer cmp;
        midVal->CompareTo(key, cmp);
        if (cmp < 0) {
            low = mid + 1;
        } else if (cmp > 0) {
            high = mid - 1;
        } else {
            return mid;  // key found;
        }
    }
    return -(low + 1);  // key not found;
}

Integer Arrays::BinarySearch0(
    /* [in] */ const Array<IInterface*>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ IInterface* key,
    /* [in] */ IComparator* c)
{
    if (nullptr == c) {
        return BinarySearch0(a, fromIndex, toIndex, key);
    }
    Integer low = fromIndex;
    Integer high = toIndex - 1;

    while (low <= high) {
        /* The two ends are added before they are shifted, and the sum of the two
           widest there are does not fit in a signed one: it is added as
           unsigned, which is what the shift right is worked out from. */
        Integer mid = ((UInteger)low + (UInteger)high) >> 1;
        IInterface* midVal = a[mid];
        Integer cmp;
        c->Compare(midVal, key, cmp);
        if (cmp < 0) {
            low = mid + 1;
        } else if (cmp > 0) {
            high = mid - 1;
        } else {
            return mid;  // key found;
        }
    }
    return -(low + 1);  // key not found;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<Long>& a,
    /* [in] */ const Array<Long>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (a[i] != a2[i]) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<Integer>& a,
    /* [in] */ const Array<Integer>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (a[i] != a2[i]) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<Short>& a,
    /* [in] */ const Array<Short>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (a[i] != a2[i]) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<Char>& a,
    /* [in] */ const Array<Char>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (a[i] != a2[i]) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<Byte>& a,
    /* [in] */ const Array<Byte>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (a[i] != a2[i]) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<Double>& a,
    /* [in] */ const Array<Double>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (Math::DoubleToLongBits(a[i]) != Math::DoubleToLongBits(a2[i])) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<IInterface*>& a,
    /* [in] */ const Array<IInterface*>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        IInterface* o1 = a[i];
        IInterface* o2 = a2[i];
        if (!(nullptr == o1 ? nullptr == o2 : Object::Equals(o1, o2))) {
            return false;
        }
    }

    return true;
}

Boolean Arrays::Equals(
    /* [in] */ const Array<String>& a,
    /* [in] */ const Array<String>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }

    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (!a[i].Equals(a2[i])) {
            return false;
        }
    }

    return true;
}

ECode Arrays::Fill(
    /* [out] */ Array<Integer>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ Integer val)
{
    FAIL_RETURN(RangeCheck(a.GetLength(), fromIndex, toIndex));
    for (Integer i = fromIndex; i < toIndex; i++) {
        a[i] = val;
    }
    return NOERROR;
}

ECode Arrays::Fill(
    /* [in] */ Array<Char>& a,
    /* [in] */ Char value)
{
    for (Integer i = 0, len = a.GetLength(); i < len; i++) {
        a[i] = value;
    }
    return NOERROR;
}

ECode Arrays::Fill(
    /* [out] */ Array<Char>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ Char value)
{
    FAIL_RETURN(RangeCheck(a.GetLength(), fromIndex, toIndex));
    for (Integer i = fromIndex; i < toIndex; i++) {
        a[i] = value;
    }
    return NOERROR;
}

ECode Arrays::Fill(
    /* [in] */ Array<Boolean>& a,
    /* [in] */ Boolean value)
{
    for (Integer i = 0, len = a.GetLength(); i < len; i++) {
        a[i] = value;
    }
    return NOERROR;
}

ECode Arrays::CopyOf(
    /* [in] */ const Array<Byte>& original,
    /* [in] */ Integer newLength,
    /* [out, callee] */ Array<Byte>** newArray)
{
    VALIDATE_NOT_NULL(newArray);

    // A length that is negative is the length of an array that cannot exist:
    // java answers NegativeArraySizeException here, not
    // IllegalArgumentException (copyOfRange answers the latter for a range).
    if (newLength < 0) {
        return como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    Array<Byte> copy(newLength);
    if (copy.IsNull())
        return E_OUT_OF_MEMORY_ERROR;

    Integer N = Math::Min((Integer)original.GetLength(), newLength);
    for (Integer i = 0; i < N; i++) {
        copy[i] = original[i];
    }
    *newArray = new Array<Byte>(copy);
    return NOERROR;
}

ECode Arrays::CopyOf(
    /* [in] */ const Array<Integer>& original,
    /* [in] */ Integer newLength,
    /* [out, callee] */ Array<Integer>** newArray)
{
    VALIDATE_NOT_NULL(newArray);

    // A length that is negative is the length of an array that cannot exist:
    // java answers NegativeArraySizeException here, not
    // IllegalArgumentException (copyOfRange answers the latter for a range).
    if (newLength < 0) {
        return como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    Array<Integer> copy(newLength);
    if (copy.IsNull())
        return E_OUT_OF_MEMORY_ERROR;

    Integer N = Math::Min((Integer)original.GetLength(), newLength);
    for (Integer i = 0; i < N; i++) {
        copy[i] = original[i];
    }
    *newArray = new Array<Integer>(copy);
    return NOERROR;
}

ECode Arrays::CopyOf(
    /* [in] */ const Array<Double>& original,
    /* [in] */ Integer newLength,
    /* [out, callee] */ Array<Double>** newArray)
{
    VALIDATE_NOT_NULL(newArray);

    // A length that is negative is the length of an array that cannot exist:
    // java answers NegativeArraySizeException here, not
    // IllegalArgumentException (copyOfRange answers the latter for a range).
    if (newLength < 0) {
        return como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    Array<Double> copy(newLength);
    if (copy.IsNull())
        return E_OUT_OF_MEMORY_ERROR;

    Integer N = Math::Min((Integer)original.GetLength(), newLength);
    for (Integer i = 0; i < N; i++) {
        copy[i] = original[i];
    }
    *newArray = new Array<Double>(copy);
    return NOERROR;
}

ECode Arrays::CopyOf(
    /* [in] */ const Array<String>& original,
    /* [in] */ Integer newLength,
    /* [out, callee] */ Array<String>** newArray)
{
    VALIDATE_NOT_NULL(newArray);

    // A length that is negative is the length of an array that cannot exist:
    // java answers NegativeArraySizeException here, not
    // IllegalArgumentException (copyOfRange answers the latter for a range).
    if (newLength < 0) {
        return como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    Array<String> copy(newLength);
    if (copy.IsNull())
        return E_OUT_OF_MEMORY_ERROR;

    Integer N = Math::Min((Integer)original.GetLength(), newLength);
    for (Integer i = 0; i < N; i++) {
        copy[i] = original[i];
    }
    *newArray = new Array<String>(copy);
    return NOERROR;
}

ECode Arrays::CopyOf(
    /* [in] */ const Array<IInterface*>& original,
    /* [in] */ Integer newLength,
    /* [out, callee] */ Array<IInterface*>** newArray)
{
    VALIDATE_NOT_NULL(newArray);

    // A length that is negative is the length of an array that cannot exist:
    // java answers NegativeArraySizeException here, not
    // IllegalArgumentException (copyOfRange answers the latter for a range).
    if (newLength < 0) {
        return como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    Array<IInterface*> copy(newLength);
    if (copy.IsNull())
        return E_OUT_OF_MEMORY_ERROR;

    Integer N = Math::Min((Integer)original.GetLength(), newLength);
    for (Integer i = 0; i < N; i++) {
        copy.Set(i, original[i]);
    }
    *newArray = new Array<IInterface*>(copy);
    return NOERROR;
}

ECode Arrays::CopyOf(
    /* [in] */ const Array<Long>& original,
    /* [in] */ Integer newLength,
    /* [out, callee] */ Array<Long>** newArray)
{
    VALIDATE_NOT_NULL(newArray);

    // A length that is negative is the length of an array that cannot exist:
    // java answers NegativeArraySizeException here, not
    // IllegalArgumentException (copyOfRange answers the latter for a range).
    if (newLength < 0) {
        return como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    Array<Long> copy(newLength);
    if (copy.IsNull())
        return E_OUT_OF_MEMORY_ERROR;

    Integer N = Math::Min((Integer)original.GetLength(), newLength);
    for (Integer i = 0; i < N; i++) {
        copy.Set(i, original[i]);
    }
    *newArray = new Array<Long>(copy);
    return NOERROR;
}

/**
 * The walk over a list made of an array: java gives that list a walk of its
 * own, which hands the elements over and refuses to take any of them out -
 * even before the first one is asked for, where the walk of a list that has
 * elements to remove answers an illegal state instead.
 */
class ArraysArrayIterator
    : public LightRefBase
    , public IIterator
{
public:
    ArraysArrayIterator(
        /* [in] */ const Array<IInterface*>& array)
        : mA(array)
    {}

    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override;

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override;

    ECode Remove() override;

private:
    Array<IInterface*> mA;
    Long mAt = 0;
};

COMO_INTERFACE_IMPL_LIGHT_1(ArraysArrayIterator, LightRefBase, IIterator);

ECode ArraysArrayIterator::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mAt < mA.GetLength());
    return NOERROR;
}

ECode ArraysArrayIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mAt >= mA.GetLength()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    object = mA[mAt++];
    return NOERROR;
}

ECode ArraysArrayIterator::Remove()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

class ArraysArrayList : public AbstractList, public IRandomAccess, public ISerializable {
public:
    ArraysArrayList(
        /* [in] */ const Array<IInterface*>& array)
        : mA(array)
    {
    }

    COMO_INTERFACE_DECL();

    ECode GetSize(
        /* [in] */ Integer& size) override;

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& obj) override;

    ECode Set(
        /* [in] */ Integer index,
        /* [in] */ IInterface* obj,
        /* [out] */ IInterface** prevObj = nullptr) override;

    ECode IndexOf(
        /* [in] */ IInterface* obj,
        /* [out] */ Integer& index) override;

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

private:
    Array<IInterface*> mA;
};

COMO_INTERFACE_IMPL_2(ArraysArrayList, AbstractList, IRandomAccess, ISerializable);

ECode ArraysArrayList::GetSize(
    /* [in] */ Integer& size)
{
    size = mA.GetLength();
    return NOERROR;
}

ECode ArraysArrayList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(mA.Clone());
    return NOERROR;
}

ECode ArraysArrayList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    Array<IInterface*> ret(mA.GetLength());
    for (Long i = 0; i < mA.GetLength(); i++) {
        /**
         * An element that is not there has nothing to be asked for, and it
         * is put back as it is. Each element is written in its own place:
         * writing them all in the first one is writing all but one of them
         * over.
         */
        ret.Set(i, (nullptr == mA[i]) ? nullptr : mA[i]->Probe(iid));
    }
    *objs = new Array<IInterface*>(ret);
    return NOERROR;
}

ECode ArraysArrayList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    // The array behind this list is only so wide: what is asked for has to
    // be in it, and an index that is not is refused rather than answered
    // with the first element it holds.
    if ((index < 0) || (index >= mA.GetLength())) {
        Logger::E("ArraysArrayList", "Index: %d, Size: %lld", index, mA.GetLength());
        return como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    obj = mA[index];
    return NOERROR;
}

ECode ArraysArrayList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    if ((index < 0) || (index >= mA.GetLength())) {
        Logger::E("ArraysArrayList", "Index: %d, Size: %lld", index, mA.GetLength());
        return como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    if (nullptr != prevObj) {
        *prevObj = mA[index];
        REFCOUNT_ADD(*prevObj);
    }
    mA.Set(index, obj);
    return NOERROR;
}

ECode ArraysArrayList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new ArraysArrayIterator(mA);
    if (nullptr == it.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode ArraysArrayList::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    for (Long i = 0; i < mA.GetLength(); i++) {
        if (nullptr == obj) {
            if (nullptr == mA[i]) {
                index = i;
                return NOERROR;
            }
        } else {
            if (Object::Equals(obj, mA[i])) {
                index = i;
                return NOERROR;
            }
        }
    }
    index = -1;
    return NOERROR;
}

ECode ArraysArrayList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    Integer index;
    IndexOf(obj, index);
    result = index != -1;
    return NOERROR;
}

ECode Arrays::AsList(
    /* [in] */ const Array<IInterface*>& a,
    /* [out] */ IList** list)
{
    VALIDATE_NOT_NULL(list);

    *list = new ArraysArrayList(a);
    REFCOUNT_ADD(*list);
    return NOERROR;
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Long>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Long element : a) {
        Integer elementHash = (Integer)(element ^ (((ULong)element) >> 32));
        result = 31u * result + (UInteger)elementHash;
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Integer>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Integer element : a) {
        result = 31u * result + (UInteger)element;
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Short>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Short element : a) {
        result = 31u * result + (UInteger)element;
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Char>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Char element : a) {
        result = 31u * result + (UInteger)element;
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Byte>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Byte element : a) {
        result = 31u * result + (UInteger)element;
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Boolean>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Boolean element : a) {
        result = 31u * result + (UInteger)(element ? 1231 : 1237);
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Float>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Float element : a) {
        result = 31u * result + (UInteger)Math::FloatToIntegerBits(element);
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<Double>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (Double element : a) {
        Long bits = Math::DoubleToLongBits(element);
        result = 31u * result + (UInteger)(bits ^ (((ULong)bits) >> 32));
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<String>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (String element : a) {
        result = 31u * result + (UInteger)(element.IsNull() ? 0 : element.GetHashCode());
    }

    return static_cast<Integer>(result);
}

Integer Arrays::GetHashCode(
    /* [in] */ const Array<IInterface*>& a)
{
    if (a.IsNull()) {
        return 0;
    }

    UInteger result = 1;
    for (IInterface* element : a) {
        result = 31u * result + (UInteger)(nullptr == element ? 0 : Object::GetHashCode(element));
    }

    return static_cast<Integer>(result);
}

Boolean Arrays::DeepEquals(
    /* [in] */ const Array<Array<String>>& a,
    /* [in] */ const Array<Array<String>>& a2)
{
    if (a == a2) {
        return true;
    }
    if (a.IsNull() || a2.IsNull()) {
        return false;
    }
    Integer length = a.GetLength();
    if (a2.GetLength() != length) {
        return false;
    }

    for (Integer i = 0; i < length; i++) {
        if (!Equals(a[i], a2[i])) {
            return false;
        }
    }

    return true;
}

ECode Arrays::Sort(
    /* [in] */ Array<Byte>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Byte>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Byte>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Byte>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<Char>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Char>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Char>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Char>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<Short>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Short>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Short>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Short>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<Integer>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Integer>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Integer>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Integer>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<Long>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Long>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Long>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Long>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<Float>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Float>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Float>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Float>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<Double>& a)
{
    return Sort(a, 0, a.GetLength());
}

ECode Arrays::Sort(
    /* [in] */ Array<Double>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        // Nothing to put in order: one element, or none.
        return NOERROR;
    }
    SortPrimitive(a, fromIndex, toIndex);
    return NOERROR;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<Double>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<Double>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    return CopyPrimitive(original, from, to, newArray);
}

ECode Arrays::Sort(
    /* [in] */ Array<IInterface*>& a)
{
    return Sort(a, 0, a.GetLength(), nullptr);
}

ECode Arrays::Sort(
    /* [in] */ Array<IInterface*>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    return Sort(a, fromIndex, toIndex, nullptr);
}

ECode Arrays::Sort(
    /* [in] */ Array<IInterface*>& a,
    /* [in] */ IComparator* comparator)
{
    return Sort(a, 0, a.GetLength(), comparator);
}

ECode Arrays::Sort(
    /* [in] */ Array<IInterface*>& a,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ IComparator* comparator)
{
    FAIL_RETURN(ASortedRange(a.GetLength(), fromIndex, toIndex));
    if (toIndex - fromIndex < 2) {
        return NOERROR;
    }
    // A stable sort, since java's sort of objects promises that elements which
    // compare equal keep the order they were in.
    AnElementOrder order(comparator, comparator == nullptr);
    IInterface** run = a.GetPayload();
    std::stable_sort(run + fromIndex, run + toIndex, order);
    return order.mError;
}

ECode Arrays::CopyOfRange(
    /* [in] */ const Array<IInterface*>& original,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [out, callee] */ Array<IInterface*>** newArray)
{
    VALIDATE_NOT_NULL(newArray);
    ECode ec = ACopiedRange(original.GetLength(), from, to);
    if (FAILED(ec)) {
        return ec;
    }
    Integer length = to - from;
    Array<IInterface*> copy(length);
    if (copy.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer n = Math::Min(to, (Integer)original.GetLength()) - from;
    for (Integer i = 0; i < n; i++) {
        // What is copied is one more hold on the same object, which is what a
        // copy of an array of objects is in java as well.
        copy.Set(i, original[from + i]);
    }
    *newArray = new Array<IInterface*>(copy);
    return (*newArray == nullptr) ? E_OUT_OF_MEMORY_ERROR : NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Boolean>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Byte>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Short>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Integer>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Long>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Float>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Double>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = StringUtils::ToString(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<String>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = a[i].IsNull() ? String("null") : a[i];
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::ToString(
    /* [in] */ const Array<Char>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        // What is not there is written as java writes it.
        result = "null";
        return NOERROR;
    }
    Array<String> parts(a.GetLength());
    for (Integer i = 0; i < a.GetLength(); i++) {
        parts[i] = ACharAsText(a[i]);
    }
    JoinParts(parts, result);
    return NOERROR;
}

ECode Arrays::DeepToString(
    /* [in] */ const Array<Array<String>>& a,
    /* [out] */ String& result)
{
    if (a.IsNull()) {
        result = "null";
        return NOERROR;
    }
    String text = "[";
    for (Integer i = 0; i < a.GetLength(); i++) {
        if (i > 0) {
            text += ", ";
        }
        if (a[i].IsNull()) {
            text += "null";
        }
        else {
            String row;
            ECode ec = ToString(a[i], row);
            if (FAILED(ec)) {
                return ec;
            }
            text += row;
        }
    }
    text += "]";
    result = text;
    return NOERROR;
}

Integer Arrays::DeepHashCode(
    /* [in] */ const Array<Array<String>>& a)
{
    if (a.IsNull()) {
        return 0;
    }
    UInteger result = 1;
    for (Integer i = 0; i < a.GetLength(); i++) {
        result = 31u * result + (UInteger)(a[i].IsNull() ? 0 : GetHashCode(a[i]));
    }
    return static_cast<Integer>(result);
}

}  // namespace util
}  // namespace como
