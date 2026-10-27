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

#include "como/core/CFloat.h"
#include "como/core/Math.h"
#include "como/core/StringUtils.h"

#include <cstdio>
#include <string>

using como::io::IID_ISerializable;

namespace como {
namespace core {

/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::FloatStatic::Class;
using como::core::FloatStatic::IID_Class;

COMO_INTERFACE_IMPL_5(CFloat, SyncObject, IFloat, INumber, ISerializable,
        IComparable, Class);

COMO_OBJECT_IMPL(CFloat);

ECode CFloat::Constructor(
    /* [in] */ Float value)
{
    mValue = value;
    return NOERROR;
}

/*
 * What java.lang.Float.toHexString writes: the bits of the number taken
 * apart, so that a number that is a power of two comes out with nothing
 * after the point's digit. The significand of a Float is 23 bits wide, six
 * hex digits are therefore enough to write it out in full.
 */
static String HexStringOfAFloat(
    /* [in] */ Float value)
{
    if (! Math::IsFinite(value) || Math::IsNaN(value)) {
        return StringUtils::ToString(value);
    }

    Integer bits = Math::FloatToRawIntegerBits(value);
    Integer exponent = (bits >> 23) & 0xFF;
    Integer significand = bits & 0x7FFFFF;

    std::string text;
    if (0 != (bits & 0x80000000)) {
        text += '-';
    }
    text += "0x";

    if ((0 == exponent) && (0 == significand)) {
        text += "0.0p0";
        return String(text.c_str());
    }

    // Six hex digits hold the significand: it stands to the right of the
    // point, and one bit of it is left over, so it is shifted up by one.
    char digits[8];
    snprintf(digits, sizeof(digits), "%06x",
                                (unsigned)((Integer)significand * 2));
    std::string fraction(digits);
    while (! fraction.empty() && ('0' == fraction[fraction.length() - 1])) {
        fraction.erase(fraction.length() - 1);
    }
    if (fraction.empty()) {
        fraction = "0";
    }

    if (0 == exponent) {
        // A number too small to be written with a leading one: java.lang
        // writes it with a leading nought and the least exponent of all.
        text += "0.";
        text += fraction;
        text += "p-126";
    }
    else {
        text += "1.";
        text += fraction;
        char power[16];
        snprintf(power, sizeof(power), "p%d", (int)(exponent - 127));
        text += power;
    }
    return String(text.c_str());
}

ECode CFloat::ParseFloat(
    /* [in] */ const String& str,
    /* [out] */ Float& value)
{
    return StringUtils::ParseFloat(str, value);
}

ECode CFloat::ToString(
    /* [in] */ Float value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CFloat::ToHexString(
    /* [in] */ Float value,
    /* [out] */ String& str)
{
    str = HexStringOfAFloat(value);
    return NOERROR;
}

ECode CFloat::IsNaN(
    /* [in] */ Float value,
    /* [out] */ Boolean& result)
{
    result = Math::IsNaN(value);
    return NOERROR;
}

ECode CFloat::IsInfinite(
    /* [in] */ Float value,
    /* [out] */ Boolean& result)
{
    result = Math::IsInfinite(value);
    return NOERROR;
}

ECode CFloat::IsFinite(
    /* [in] */ Float value,
    /* [out] */ Boolean& result)
{
    result = Math::IsFinite(value);
    return NOERROR;
}

ECode CFloat::Max(
    /* [in] */ Float value,
    /* [in] */ Float anotherValue,
    /* [out] */ Float& result)
{
    result = Math::Max(value, anotherValue);
    return NOERROR;
}

ECode CFloat::Min(
    /* [in] */ Float value,
    /* [in] */ Float anotherValue,
    /* [out] */ Float& result)
{
    result = Math::Min(value, anotherValue);
    return NOERROR;
}

ECode CFloat::Sum(
    /* [in] */ Float value,
    /* [in] */ Float anotherValue,
    /* [out] */ Float& result)
{
    result = value + anotherValue;
    return NOERROR;
}

ECode CFloat::Compare(
    /* [in] */ Float value,
    /* [in] */ Float anotherValue,
    /* [out] */ Integer& result)
{
    result = Math::Compare(value, anotherValue);
    return NOERROR;
}

ECode CFloat::HashCode(
    /* [in] */ Float value,
    /* [out] */ Integer& result)
{
    result = Math::FloatToIntegerBits(value);
    return NOERROR;
}

ECode CFloat::FloatToIntBits(
    /* [in] */ Float value,
    /* [out] */ Integer& bits)
{
    bits = Math::FloatToIntegerBits(value);
    return NOERROR;
}

ECode CFloat::FloatToRawIntBits(
    /* [in] */ Float value,
    /* [out] */ Integer& bits)
{
    bits = Math::FloatToRawIntegerBits(value);
    return NOERROR;
}

ECode CFloat::IntBitsToFloat(
    /* [in] */ Integer bits,
    /* [out] */ Float& value)
{
    value = Math::IntegerBitsToFloat(bits);
    return NOERROR;
}

ECode CFloat::ValueOf(
    /* [in] */ Float value,
    /* [out] */ AutoPtr<IFloat>& result)
{
    return CFloat::New(value, IID_IFloat, (IInterface**)&result);
}

ECode CFloat::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IFloat>& result)
{
    Float value;
    FAIL_RETURN(StringUtils::ParseFloat(str, value));
    return CFloat::New(value, IID_IFloat, (IInterface**)&result);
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

ECode CFloat::ByteValue(
    /* [out] */ Byte& value)
{
    value = (Byte)NarrowToInteger94(mValue);
    return NOERROR;
}

ECode CFloat::ShortValue(
    /* [out] */ Short& value)
{
    value = (Short)NarrowToInteger94(mValue);
    return NOERROR;
}

ECode CFloat::IntegerValue(
    /* [out] */ Integer& value)
{
    value = NarrowToInteger94(mValue);
    return NOERROR;
}

ECode CFloat::LongValue(
    /* [out] */ Long& value)
{
    value = NarrowToLong94(mValue);
    return NOERROR;
}

ECode CFloat::FloatValue(
    /* [out] */ Float& value)
{
    value = mValue;
    return NOERROR;
}

ECode CFloat::DoubleValue(
    /* [out] */ Double& value)
{
    value = static_cast<Double>(mValue);
    return NOERROR;
}

ECode CFloat::GetValue(
    /* [out] */ Float& value)
{
    value = mValue;
    return NOERROR;
}

ECode CFloat::IsInfinite(
    /* [out] */ Boolean& infinite)
{
    infinite = ((mValue == POSITIVE_INFINITY) || (mValue == NEGATIVE_INFINITY));
    return NOERROR;
}

ECode CFloat::IsNaN(
    /* [out] */ Boolean& nan)
{
    nan = mValue != mValue;
    return NOERROR;
}

ECode CFloat::CompareTo(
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

    IFloat* f = IFloat::Probe(other);
    if (nullptr == f) {
        result = -1;
        return NOERROR;
    }

    Float fv;
    f->GetValue(fv);
    // Float.compare, which reads the bits where neither < nor > holds: a
    // NaN sorts above every other value, and zero with a sign on it below
    // zero without one.
    if (mValue < fv) {
        result = -1;
    }
    else if (mValue > fv) {
        result = 1;
    }
    else {
        Integer thisBits = Math::FloatToIntegerBits(mValue);
        Integer anotherBits = Math::FloatToIntegerBits(fv);
        result = (thisBits == anotherBits ? 0 :
                 (thisBits < anotherBits ? -1 : 1));
    }
    return NOERROR;
}

ECode CFloat::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    IFloat* f = IFloat::Probe(other);
    if (nullptr == f) {
        result = false;
        return NOERROR;
    }

    Float fv;
    f->GetValue(fv);
    // Float.equals reads the bits, as Float.hashCode already does: a NaN is
    // the same as another NaN, and zero with a sign on it is not zero
    // without one.
    result = Math::FloatToIntegerBits(mValue) == Math::FloatToIntegerBits(fv);
    return NOERROR;
}

ECode CFloat::GetHashCode(
    /* [out] */ Long& hash)
{
    /**
     * The hash is the bits of the value, the way Float.hashCode reads
     * them, and not the number the value is cut down to: two values that
     * differ only after the decimal point do not answer the same hash.
     */
    hash = Math::FloatToIntegerBits(mValue);
    return NOERROR;
}

ECode CFloat::ToString(
    /* [out] */ String& str)
{
    /**
     * The same answer as ToString(Float) asks of the number it is given:
     * java/lang/Float.java has the instance method call the static one, and
     * what is held in the box is written out as Float.toString would write
     * it - "1.5", and not the "1.500000" that "%f" once gave here.
     */
    str = StringUtils::ToString(mValue);
    return NOERROR;
}

}  // namespace core
}  // namespace como
