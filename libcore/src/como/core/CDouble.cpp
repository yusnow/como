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

#include "como/core/CDouble.h"
#include "como/core/Math.h"
#include "como/core/StringUtils.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {

/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::DoubleStatic::Class;
using como::core::DoubleStatic::IID_Class;

COMO_INTERFACE_IMPL_5(CDouble, SyncObject, IDouble, INumber, ISerializable,
        IComparable, Class);

COMO_OBJECT_IMPL(CDouble);

ECode CDouble::Constructor(
    /* [in] */ Double value)
{
    mValue = value;
    return NOERROR;
}

ECode CDouble::ParseDouble(
    /* [in] */ const String& str,
    /* [out] */ Double& value)
{
    return StringUtils::ParseDouble(str, value);
}

ECode CDouble::ToString(
    /* [in] */ Double value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CDouble::ToHexString(
    /* [in] */ Double value,
    /* [out] */ String& str)
{
    str = StringUtils::ToHexString(value);
    return NOERROR;
}

ECode CDouble::IsNaN(
    /* [in] */ Double value,
    /* [out] */ Boolean& result)
{
    result = Math::IsNaN(value);
    return NOERROR;
}

ECode CDouble::IsInfinite(
    /* [in] */ Double value,
    /* [out] */ Boolean& result)
{
    result = Math::IsInfinite(value);
    return NOERROR;
}

ECode CDouble::IsFinite(
    /* [in] */ Double value,
    /* [out] */ Boolean& result)
{
    result = Math::IsFinite(value);
    return NOERROR;
}

ECode CDouble::Max(
    /* [in] */ Double value,
    /* [in] */ Double anotherValue,
    /* [out] */ Double& result)
{
    result = Math::Max(value, anotherValue);
    return NOERROR;
}

ECode CDouble::Min(
    /* [in] */ Double value,
    /* [in] */ Double anotherValue,
    /* [out] */ Double& result)
{
    result = Math::Min(value, anotherValue);
    return NOERROR;
}

ECode CDouble::Sum(
    /* [in] */ Double value,
    /* [in] */ Double anotherValue,
    /* [out] */ Double& result)
{
    result = value + anotherValue;
    return NOERROR;
}

ECode CDouble::Compare(
    /* [in] */ Double value,
    /* [in] */ Double anotherValue,
    /* [out] */ Integer& result)
{
    result = Math::Compare(value, anotherValue);
    return NOERROR;
}

ECode CDouble::HashCode(
    /* [in] */ Double value,
    /* [out] */ Integer& result)
{
    // What java.lang.Double.hashCode answers: the bits of the number, its
    // two halves put through "exclusive or".
    Long bits = Math::DoubleToLongBits(value);
    result = (Integer)(bits ^ (Long)(((unsigned long long)bits) >> 32));
    return NOERROR;
}

ECode CDouble::DoubleToLongBits(
    /* [in] */ Double value,
    /* [out] */ Long& bits)
{
    bits = Math::DoubleToLongBits(value);
    return NOERROR;
}

ECode CDouble::DoubleToRawLongBits(
    /* [in] */ Double value,
    /* [out] */ Long& bits)
{
    bits = Math::DoubleToRawLongBits(value);
    return NOERROR;
}

ECode CDouble::LongBitsToDouble(
    /* [in] */ Long bits,
    /* [out] */ Double& value)
{
    value = Math::LongBitsToDouble(bits);
    return NOERROR;
}

ECode CDouble::ValueOf(
    /* [in] */ Double value,
    /* [out] */ AutoPtr<IDouble>& result)
{
    return CDouble::New(value, IID_IDouble, (IInterface**)&result);
}

ECode CDouble::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IDouble>& result)
{
    Double value;
    FAIL_RETURN(StringUtils::ParseDouble(str, value));
    return CDouble::New(value, IID_IDouble, (IInterface**)&result);
}

/**
 * The integer a number with a point narrows to. Java narrows one the way the
 * language says: a number that is not a number answers nought, a number
 * larger than any of the kind answers the largest of it and one smaller than
 * any answers the smallest, and every other number is rounded towards nought.
 * A plain cast answers something else at the ends, because a cast of a number
 * that does not fit is not a thing the language of C++ says anything about.
 */
static Integer NarrowToInteger94(
    /* [in] */ Double value)
{
    if (Math::IsNaN(value)) {
        return 0;
    }
    if (value >= 2147483647.0) {
        return 2147483647;
    }
    if (value <= -2147483648.0) {
        return -2147483647 - 1;
    }
    return (Integer)value;
}

/** The wide kind of the same narrowing, see NarrowToInteger94. */
static Long NarrowToLong94(
    /* [in] */ Double value)
{
    if (Math::IsNaN(value)) {
        return 0;
    }
    if (value >= 9223372036854775808.0) {
        return 9223372036854775807LL;
    }
    if (value <= -9223372036854775808.0) {
        return (-9223372036854775807LL - 1);
    }
    return (Long)value;
}

ECode CDouble::ByteValue(
    /* [out] */ Byte& value)
{
    value = (Byte)NarrowToInteger94(mValue);
    return NOERROR;
}

ECode CDouble::ShortValue(
    /* [out] */ Short& value)
{
    value = (Short)NarrowToInteger94(mValue);
    return NOERROR;
}

ECode CDouble::IntegerValue(
    /* [out] */ Integer& value)
{
    value = NarrowToInteger94(mValue);
    return NOERROR;
}

ECode CDouble::LongValue(
    /* [out] */ Long& value)
{
    value = NarrowToLong94(mValue);
    return NOERROR;
}

ECode CDouble::FloatValue(
    /* [out] */ Float& value)
{
    value = static_cast<Float>(mValue);
    return NOERROR;
}

ECode CDouble::DoubleValue(
    /* [out] */ Double& value)
{
    value = mValue;
    return NOERROR;
}

ECode CDouble::GetValue(
    /* [out] */ Double& value)
{
    value = mValue;
    return NOERROR;
}

ECode CDouble::IsInfinite(
    /* [out] */ Boolean& infinite)
{
    infinite = (mValue == POSITIVE_INFINITY) || (mValue == NEGATIVE_INFINITY);
    return NOERROR;
}

ECode CDouble::IsNaN(
    /* [out] */ Boolean& nan)
{
    nan = (mValue != mValue);
    return NOERROR;
}

ECode CDouble::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    // Nothing is not something to compare with: every compareTo of java
    // answers a NullPointerException there, and so does this library (the
    // BigInteger of this library already did). A value of another kind is
    // still answered by comparison - that difference is written down in
    // docs/libcore/jsr166_tests_migration.md, section 8.
    if (nullptr == other) {
        return E_NULL_POINTER_EXCEPTION;
    }

    IDouble* d = IDouble::Probe(other);
    if (nullptr == d) {
        result = -1;
        return NOERROR;
    }

    Double dv;
    d->GetValue(dv);
    // Double.compare. Where neither < nor > holds - which is every case a
    // NaN is in, and the two zeros as well - the bits are what tell them
    // apart: a NaN sorts above every other value, and zero with a sign on
    // it below zero without one.
    if (mValue < dv) {
        result = -1;
    }
    else if (mValue > dv) {
        result = 1;
    }
    else {
        Long thisBits = Math::DoubleToLongBits(mValue);
        Long anotherBits = Math::DoubleToLongBits(dv);
        result = (thisBits == anotherBits ? 0 :
                 (thisBits < anotherBits ? -1 : 1));
    }
    return NOERROR;
}

ECode CDouble::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    IDouble* d = IDouble::Probe(other);
    if (nullptr == d) {
        result = false;
        return NOERROR;
    }

    Double dv;
    d->GetValue(dv);
    // Double.equals reads the bits, not the number: a NaN is the same as
    // another NaN, and zero with a sign on it is not zero without one. This
    // is what makes equals answer the way hashCode already does - the hash
    // is worked out of these same bits.
    result = Math::DoubleToLongBits(mValue) == Math::DoubleToLongBits(dv);
    return NOERROR;
}

ECode CDouble::GetHashCode(
    /* [out] */ Long& hash)
{
    /**
     * The hash is the bits of the value, the high half of them folded into
     * the low one the way Double.hashCode does, and not the number the
     * value is cut down to: two values that differ only after the decimal
     * point do not answer the same hash, and one too wide for an Integer
     * is hashed out of its bits as well.
     */
    Long bits = Math::DoubleToLongBits(mValue);
    hash = static_cast<Integer>(bits ^
            (static_cast<unsigned long long>(bits) >> 32));
    return NOERROR;
}

ECode CDouble::ToString(
    /* [out] */ String& str)
{
    /**
     * The same answer as ToString(Double) asks of the number it is given:
     * java/lang/Double.java has the instance method call the static one, and
     * what is held in the box is written out as Double.toString would write
     * it - "1.5", and not the "1.500000" that "%f" once gave here.
     */
    str = StringUtils::ToString(mValue);
    return NOERROR;
}

}  // namespace core
}  // namespace como
