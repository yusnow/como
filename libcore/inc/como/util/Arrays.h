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

#ifndef COMO_UTIL_ARRAYS_H_
#define COMO_UTIL_ARRAYS_H_

#include "como.util.IComparator.h"
#include "como.util.IList.h"

namespace como {
namespace util {

class COM_PUBLIC Arrays {
public:
    static ECode CheckOffsetAndCount(
        /* [in] */ Integer arrayLength,
        /* [in] */ Integer offset,
        /* [in] */ Integer count);

    static Integer BinarySearch(
        /* [in] */ const Array<Long>& a,
        /* [in] */ Long key);

    static Integer BinarySearch(
        /* [in] */ const Array<String>& a,
        /* [in] */ const String& key);

    static Integer BinarySearch(
        /* [in] */ const Array<IInterface*>& a,
        /* [in] */ IInterface* key,
        /* [in] */ IComparator* c);

    static Boolean Equals(
        /* [in] */ const Array<Long>& a,
        /* [in] */ const Array<Long>& a2);

    static Boolean Equals(
        /* [in] */ const Array<Integer>& a,
        /* [in] */ const Array<Integer>& a2);

    static Boolean Equals(
        /* [in] */ const Array<Short>& a,
        /* [in] */ const Array<Short>& a2);

    static Boolean Equals(
        /* [in] */ const Array<Char>& a,
        /* [in] */ const Array<Char>& a2);

    static Boolean Equals(
        /* [in] */ const Array<Byte>& a,
        /* [in] */ const Array<Byte>& a2);

    static Boolean Equals(
        /* [in] */ const Array<Double>& a,
        /* [in] */ const Array<Double>& a2);

    static Boolean Equals(
        /* [in] */ const Array<IInterface*>& a,
        /* [in] */ const Array<IInterface*>& a2);

    static Boolean Equals(
        /* [in] */ const Array<String>& a,
        /* [in] */ const Array<String>& a2);

    static ECode Fill(
        /* [out] */ Array<Integer>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ Integer val);

    static ECode Fill(
        /* [out] */ Array<Char>& a,
        /* [in] */ Char value);

    static ECode Fill(
        /* [out] */ Array<Char>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ Char value);

    static ECode Fill(
        /* [out] */ Array<Boolean>& a,
        /* [in] */ Boolean value);

    static ECode CopyOf(
        /* [in] */ const Array<Byte>& original,
        /* [in] */ Integer newLength,
        /* [out, callee] */ Array<Byte>** newArray);

    static ECode CopyOf(
        /* [in] */ const Array<Long>& original,
        /* [in] */ Integer newLength,
        /* [out, callee] */ Array<Long>** newArray);

    static ECode CopyOf(
        /* [in] */ const Array<Integer>& original,
        /* [in] */ Integer newLength,
        /* [out, callee] */ Array<Integer>** newArray);

    static ECode CopyOf(
        /* [in] */ const Array<Double>& original,
        /* [in] */ Integer newLength,
        /* [out, callee] */ Array<Double>** newArray);

    static ECode CopyOf(
        /* [in] */ const Array<String>& original,
        /* [in] */ Integer newLength,
        /* [out, callee] */ Array<String>** newArray);

    static ECode CopyOf(
        /* [in] */ const Array<IInterface*>& original,
        /* [in] */ Integer newLength,
        /* [out, callee] */ Array<IInterface*>** newArray);

    static ECode AsList(
        /* [in] */ const Array<IInterface*>& a,
        /* [out] */ IList** list);

    static Integer GetHashCode(
        /* [in] */ const Array<Long>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Integer>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Short>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Char>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Byte>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Boolean>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Float>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<Double>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<String>& a);

    static Integer GetHashCode(
        /* [in] */ const Array<IInterface*>& a);

    static Boolean DeepEquals(
        /* [in] */ const Array<Array<String>>& a,
        /* [in] */ const Array<Array<String>>& a2);


    /**
     * Sorts the whole array from the least to the greatest, the order java's
     * sort puts them in. For the arrays of objects the elements are compared
     * by their natural order (IComparable), or by the comparator given, and
     * the sort is a stable one - two elements that compare equal keep the
     * order they were in, which is what java's sort of objects promises.
     *
     * The ranges follow java: fromIndex is where the run begins (included) and
     * toIndex where it ends (excluded); E_ILLEGAL_ARGUMENT_EXCEPTION when the
     * run runs backwards or stands outside the array, and (for the arrays of
     * objects) whatever the comparison answered when it failed.
     */
    static ECode Sort(
        /* [in] */ Array<Byte>& a);

    static ECode Sort(
        /* [in] */ Array<Byte>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<Char>& a);

    static ECode Sort(
        /* [in] */ Array<Char>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<Short>& a);

    static ECode Sort(
        /* [in] */ Array<Short>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<Integer>& a);

    static ECode Sort(
        /* [in] */ Array<Integer>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<Long>& a);

    static ECode Sort(
        /* [in] */ Array<Long>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<Float>& a);

    static ECode Sort(
        /* [in] */ Array<Float>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<Double>& a);

    static ECode Sort(
        /* [in] */ Array<Double>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<IInterface*>& a);

    static ECode Sort(
        /* [in] */ Array<IInterface*>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static ECode Sort(
        /* [in] */ Array<IInterface*>& a,
        /* [in] */ IComparator* comparator);

    static ECode Sort(
        /* [in] */ Array<IInterface*>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ IComparator* comparator);

    /**
     * Answers a copy of the run of original that begins at from (included) and
     * ends at to (excluded), the counterpart of java's copyOfRange: a run that
     * reaches past the end is filled with the nothing of the kind of element
     * (0 or null), and a run that ends before it is cut short.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when from is greater than to,
     * E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION when from is negative or past the
     * end of original, and E_OUT_OF_MEMORY_ERROR when there is no room.
     */
    static ECode CopyOfRange(
        /* [in] */ const Array<Byte>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Byte>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<Char>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Char>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<Short>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Short>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<Integer>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Integer>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<Long>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Long>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<Float>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Float>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<Double>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<Double>** newArray);

    static ECode CopyOfRange(
        /* [in] */ const Array<IInterface*>& original,
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out, callee] */ Array<IInterface*>** newArray);


    /**
     * Answers the text of the array the way java's toString writes one: the
     * elements in the order they stand, each written as java writes it, held
     * between square brackets and parted by a comma and a space ("[1, 2, 3]");
     * an array of nothing is "[]", and an array that is not there is "null".
     */
    static ECode ToString(
        /* [in] */ const Array<Boolean>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Byte>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Char>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Short>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Integer>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Long>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Float>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<Double>& a,
        /* [out] */ String& result);

    static ECode ToString(
        /* [in] */ const Array<String>& a,
        /* [out] */ String& result);

    /**
     * Answers the text of an array whose elements are themselves arrays, the
     * counterpart of java's deepToString: every row is written as ToString
     * writes one, and a row that is not there is written as "null".
     */
    static ECode DeepToString(
        /* [in] */ const Array<Array<String>>& a,
        /* [out] */ String& result);

    /**
     * Answers the hash of an array whose elements are themselves arrays, the
     * counterpart of java's deepHashCode: each row is hashed as GetHashCode
     * hashes one, and a row that is not there counts as nothing.
     */
    static Integer DeepHashCode(
        /* [in] */ const Array<Array<String>>& a);

private:
    Arrays() {}

    static ECode RangeCheck(
        /* [in] */ Integer arrayLength,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    static Integer BinarySearch0(
        /* [in] */ const Array<Long>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ Long key);

    static Integer BinarySearch0(
        /* [in] */ const Array<String>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ String key);

    static Integer BinarySearch0(
        /* [in] */ const Array<IInterface*>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ IInterface* key);

    static Integer BinarySearch0(
        /* [in] */ const Array<IInterface*>& a,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ IInterface* key,
        /* [in] */ IComparator* c);
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_ARRAYS_H_
