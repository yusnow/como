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

#ifndef COMO_UTIL_OBJECTS_H_
#define COMO_UTIL_OBJECTS_H_

#include "como.util.IComparator.h"

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.Objects.
 *
 * Every method of this class tolerates a null reference, which is the very
 * reason why the Java class exists: it keeps the null checks of the callers
 * out of the calling code. The counterparts of the Java methods that throw a
 * NullPointerException or an IndexOutOfBoundsException return the matching
 * error code instead, so that they can be used with FAIL_RETURN.
 */
class COM_PUBLIC Objects {
public:
    /**
     * Returns true if the arguments are equal to each other and false
     * otherwise, using the deep comparison of the values when both of them
     * are arrays.
     */
    static Boolean Equals(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b);

    /**
     * Returns true if the arguments are deeply equal to each other and false
     * otherwise. Two null values are deeply equal, and two arrays are deeply
     * equal when they contain the same number of elements and every pair of
     * the corresponding elements is deeply equal.
     */
    static Boolean DeepEquals(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b);

    /**
     * Returns the hash code of a non-null argument and 0 for a null argument.
     */
    static Integer GetHashCode(
        /* [in] */ IInterface* o);

    /**
     * Generates a hash code for a sequence of input values. The hash code is
     * generated as if all the input values were placed into an array, and
     * that array were hashed by calling Arrays::GetHashCode().
     */
    static Integer Hash(
        /* [in] */ const Array<IInterface*>& values);

    /**
     * The counterpart of Objects.hash(value).
     */
    static Integer Hash(
        /* [in] */ IInterface* value);

    /**
     * The counterpart of Objects.hash(a, b).
     */
    static Integer Hash(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b);

    /**
     * Returns the result of calling ToString() on the given object, or the
     * string "null" when the object is null.
     */
    static String ToString(
        /* [in] */ IInterface* o);

    /**
     * Returns the result of calling ToString() on the given object, or the
     * given default string when the object is null.
     */
    static String ToString(
        /* [in] */ IInterface* o,
        /* [in] */ const String& nullDefault);

    /**
     * Compares two arguments with the given comparator, the counterpart of
     * Objects.compare().
     */
    static ECode Compare(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b,
        /* [in] */ IComparator* c,
        /* [out] */ Integer& result);

    /**
     * The counterpart of Objects.requireNonNull(Object): E_NULL_POINTER_EXCEPTION
     * is returned when the given object is null.
     */
    static ECode RequireNonNull(
        /* [in] */ IInterface* obj);

    /**
     * The counterpart of Objects.requireNonNull(Object, String), the message
     * is written to the log when the given object is null.
     */
    static ECode RequireNonNull(
        /* [in] */ IInterface* obj,
        /* [in] */ const String& message);

    /**
     * Returns the given object through the output parameter when it is not
     * null, and E_NULL_POINTER_EXCEPTION otherwise.
     */
    static ECode RequireNonNull(
        /* [in] */ IInterface* obj,
        /* [in] */ const String& message,
        /* [out] */ IInterface** result);

    /**
     * Returns true if the provided reference is null, and false otherwise.
     */
    static Boolean IsNull(
        /* [in] */ IInterface* o);

    /**
     * Returns true if the provided reference is non-null, and false otherwise.
     */
    static Boolean NonNull(
        /* [in] */ IInterface* o);

    /**
     * The counterpart of Objects.checkIndex(int, int).
     */
    static ECode CheckIndex(
        /* [in] */ Integer index,
        /* [in] */ Integer length,
        /* [out] */ Integer& result);

    /**
     * The counterpart of Objects.checkFromToIndex(int, int, int).
     */
    static ECode CheckFromToIndex(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ Integer length,
        /* [out] */ Integer& result);

    /**
     * The counterpart of Objects.checkFromIndexSize(int, int, int).
     */
    static ECode CheckFromIndexSize(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer size,
        /* [in] */ Integer length,
        /* [out] */ Integer& result);

private:
    Objects() {}

    static Integer HashArray(
        /* [in] */ IInterface* o);
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_OBJECTS_H_
