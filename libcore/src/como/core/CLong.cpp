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

#include "como/core/CLong.h"
#include "como/core/StringUtils.h"
#include "innerdef.h"
#include "como/core/System.h"
#include "como/core/Math.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {


/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::LongStatic::Class;
using como::core::LongStatic::IID_Class;

COMO_INTERFACE_IMPL_5(CLong, SyncObject, ILong, INumber, ISerializable,
        IComparable, Class);

COMO_OBJECT_IMPL(CLong);

/*
 * Writes a Long out in the radix asked for, as though it had no sign, which
 * is what java.lang.Long.toBinaryString, toOctalString, toHexString and
 * toUnsignedString answer. The number is taken as unsigned on purpose: the
 * writing of a negative number in radix two is sixty-four digits, not a
 * sign followed by the digits of its magnitude.
 */
static String UnsignedStringOfALong(
    /* [in] */ Long value,
    /* [in] */ Integer radix)
{
    static const char* digits = "0123456789abcdefghijklmnopqrstuvwxyz";

    unsigned long long rest = static_cast<unsigned long long>(value);
    char buffer[64];
    Integer at = 64;

    do {
        buffer[--at] = digits[rest % radix];
        rest /= radix;
    } while (0 != rest);

    return String(buffer + at, 64 - at);
}

ECode CLong::Constructor(
    /* [in] */ Long value)
{
    mValue = value;
    return NOERROR;
}

ECode CLong::ByteValue(
    /* [out] */ Byte& value)
{
    value = static_cast<Byte>(mValue);
    return NOERROR;
}

ECode CLong::ShortValue(
    /* [out] */ Short& value)
{
    value = static_cast<Short>(mValue);
    return NOERROR;
}

ECode CLong::IntegerValue(
    /* [out] */ Integer& value)
{
    value = static_cast<Integer>(mValue);
    return NOERROR;
}

ECode CLong::LongValue(
    /* [out] */ Long& value)
{
    value = mValue;
    return NOERROR;
}

ECode CLong::FloatValue(
    /* [out] */ Float& value)
{
    value = static_cast<Float>(mValue);
    return NOERROR;
}

ECode CLong::DoubleValue(
    /* [out] */ Double& value)
{
    value = static_cast<Double>(mValue);
    return NOERROR;
}

ECode CLong::GetValue(
    /* [out] */ Long& value)
{
    value = mValue;
    return NOERROR;
}

ECode CLong::CompareTo(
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

    ILong* l = ILong::Probe(other);
    if (nullptr == l) {
        result = -1;
        return NOERROR;
    }

    Long lv;
    l->GetValue(lv);
    result = (mValue == lv ? 0 : (mValue > lv ? 1 : -1));
    return NOERROR;
}

ECode CLong::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    ILong* l = ILong::Probe(other);
    if (nullptr == l) {
        result = false;
        return NOERROR;
    }

    Long lv;
    l->GetValue(lv);
    result = mValue == lv;
    return NOERROR;
}

ECode CLong::GetHashCode(
    /* [out] */ Long& hash)
{
    /**
     * The hash is built out of the whole value, and not out of the number
     * the value is cut down to: the high half of it is folded into the low
     * one, the way Long.hashCode does, so that two values that are the
     * same only in the width of an Integer do not answer the same hash.
     */
    hash = static_cast<Integer>(mValue ^
            (static_cast<unsigned long long>(mValue) >> 32));
    return NOERROR;
}

ECode CLong::ToString(
    /* [out] */ String& str)
{
    str = String::Format("%lld", mValue);
    return NOERROR;
}

ECode CLong::ParseLong(
    /* [in] */ const String& str,
    /* [in] */ Integer radix,
    /* [out] */ Long& value)
{
    return StringUtils::ParseLong(str, radix, value);
}

ECode CLong::ParseLong(
    /* [in] */ const String& str,
    /* [out] */ Long& value)
{
    return StringUtils::ParseLong(str, value);
}

ECode CLong::ToString(
    /* [in] */ Long value,
    /* [in] */ Integer radix,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value, radix);
    return NOERROR;
}

ECode CLong::ToString(
    /* [in] */ Long value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CLong::BitCount(
    /* [in] */ Long value,
    /* [out] */ Integer& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    result = 0;
    while (u != 0) {
        result++;
        u &= (u - 1);
    }
    return NOERROR;
}

ECode CLong::HighestOneBit(
    /* [in] */ Long value,
    /* [out] */ Long& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    u |= (u >> 1);
    u |= (u >> 2);
    u |= (u >> 4);
    u |= (u >> 8);
    u |= (u >> 16);
    u |= (u >> 32);
    result = static_cast<Long>(u - (u >> 1));
    return NOERROR;
}

ECode CLong::LowestOneBit(
    /* [in] */ Long value,
    /* [out] */ Long& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    result = static_cast<Long>(u & (0ULL - u));
    return NOERROR;
}

ECode CLong::NumberOfLeadingZeros(
    /* [in] */ Long value,
    /* [out] */ Integer& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    Integer n = 64;
    while (u != 0) {
        u >>= 1;
        n--;
    }
    result = n;
    return NOERROR;
}

ECode CLong::NumberOfTrailingZeros(
    /* [in] */ Long value,
    /* [out] */ Integer& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    if (u == 0) {
        result = 64;
        return NOERROR;
    }
    Integer n = 0;
    while ((u & 1ULL) == 0) {
        n++;
        u >>= 1;
    }
    result = n;
    return NOERROR;
}

ECode CLong::Reverse(
    /* [in] */ Long value,
    /* [out] */ Long& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    u = ((u >> 1) & 0x5555555555555555ULL) | ((u & 0x5555555555555555ULL) << 1);
    u = ((u >> 2) & 0x3333333333333333ULL) | ((u & 0x3333333333333333ULL) << 2);
    u = ((u >> 4) & 0xf0f0f0f0f0f0f0fULL) | ((u & 0xf0f0f0f0f0f0f0fULL) << 4);
    u = ((u >> 8) & 0xff00ff00ff00ffULL) | ((u & 0xff00ff00ff00ffULL) << 8);
    u = ((u >> 16) & 0xffff0000ffffULL) | ((u & 0xffff0000ffffULL) << 16);
    u = ((u >> 32) & 0xffffffffULL) | ((u & 0xffffffffULL) << 32);
    result = static_cast<Long>(u);
    return NOERROR;
}

ECode CLong::ReverseBytes(
    /* [in] */ Long value,
    /* [out] */ Long& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    result = static_cast<Long>(((u & 0xffULL) << 56) | ((u & 0xff00ULL) << 40) | ((u & 0xff0000ULL) << 24) | ((u & 0xff000000ULL) << 8) | ((u >> 8) & 0xff000000ULL) | ((u >> 24) & 0xff0000ULL) | ((u >> 40) & 0xff00ULL) | ((u >> 56) & 0xffULL));
    return NOERROR;
}

ECode CLong::RotateLeft(
    /* [in] */ Long value,
    /* [in] */ Integer distance,
    /* [out] */ Long& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    Integer d = distance & 63;
    result = (d == 0) ? value
            : static_cast<Long>((u << d) | (u >> (64 - d)));
    return NOERROR;
}

ECode CLong::RotateRight(
    /* [in] */ Long value,
    /* [in] */ Integer distance,
    /* [out] */ Long& result)
{
    unsigned long long u = static_cast<unsigned long long>(value);
    Integer d = distance & 63;
    result = (d == 0) ? value
            : static_cast<Long>((u >> d) | (u << (64 - d)));
    return NOERROR;
}

ECode CLong::Signum(
    /* [in] */ Long value,
    /* [out] */ Integer& result)
{
    result = (value > 0) ? 1 : ((value < 0) ? -1 : 0);
    return NOERROR;
}

ECode CLong::Compare(
    /* [in] */ Long value,
    /* [in] */ Long anotherValue,
    /* [out] */ Integer& result)
{
    result = (value == anotherValue) ? 0 : (value < anotherValue ? -1 : 1);
    return NOERROR;
}

ECode CLong::Max(
    /* [in] */ Long value,
    /* [in] */ Long anotherValue,
    /* [out] */ Long& result)
{
    result = (value > anotherValue) ? value : anotherValue;
    return NOERROR;
}

ECode CLong::Min(
    /* [in] */ Long value,
    /* [in] */ Long anotherValue,
    /* [out] */ Long& result)
{
    result = (value < anotherValue) ? value : anotherValue;
    return NOERROR;
}

ECode CLong::Sum(
    /* [in] */ Long value,
    /* [in] */ Long anotherValue,
    /* [out] */ Long& result)
{
    result = value + anotherValue;
    return NOERROR;
}

ECode CLong::HashCode(
    /* [in] */ Long value,
    /* [out] */ Integer& result)
{
    result = static_cast<Integer>(value ^ (Long)(((unsigned long long)value) >> 32));
    return NOERROR;
}

ECode CLong::ToBinaryString(
    /* [in] */ Long value,
    /* [out] */ String& str)
{
    str = UnsignedStringOfALong(value, 2);
    return NOERROR;
}

ECode CLong::ToOctalString(
    /* [in] */ Long value,
    /* [out] */ String& str)
{
    str = UnsignedStringOfALong(value, 8);
    return NOERROR;
}

ECode CLong::ToHexString(
    /* [in] */ Long value,
    /* [out] */ String& str)
{
    str = UnsignedStringOfALong(value, 16);
    return NOERROR;
}

ECode CLong::ToUnsignedString(
    /* [in] */ Long value,
    /* [out] */ String& str)
{
    str = UnsignedStringOfALong(value, 10);
    return NOERROR;
}

ECode CLong::ToUnsignedString(
    /* [in] */ Long value,
    /* [in] */ Integer radix,
    /* [out] */ String& str)
{
    if ((radix < 2) || (radix > 36)) {
        return E_NUMBER_FORMAT_EXCEPTION;
    }
    str = UnsignedStringOfALong(value, radix);
    return NOERROR;
}

ECode CLong::Decode(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<ILong>& result)
{
    Integer radix;
    String number;
    FAIL_RETURN(StringUtils::RadixAndNumberOfTheText(str, radix, number));

    Long value;
    FAIL_RETURN(StringUtils::ParseLong(number, radix, value));
    return CLong::New(value, IID_ILong, (IInterface**)&result);
}

ECode CLong::ValueOf(
    /* [in] */ Long value,
    /* [out] */ AutoPtr<ILong>& result)
{
    return CLong::New(value, IID_ILong, (IInterface**)&result);
}

ECode CLong::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<ILong>& result)
{
    Long value;
    FAIL_RETURN(StringUtils::ParseLong(str, value));
    return CLong::New(value, IID_ILong, (IInterface**)&result);
}

ECode CLong::CompareUnsigned(
    /* [in] */ Long x,
    /* [in] */ Long y,
    /* [out] */ Integer& result)
{
    ULong left = static_cast<ULong>(x);
    ULong right = static_cast<ULong>(y);
    result = (left < right) ? -1 : ((left > right) ? 1 : 0);
    return NOERROR;
}

ECode CLong::DivideUnsigned(
    /* [in] */ Long dividend,
    /* [in] */ Long divisor,
    /* [out] */ Long& result)
{
    ULong bottom = static_cast<ULong>(divisor);
    if (0 == bottom) {
        // The code the rest of the library answers a division by nothing with.
        return E_ARITHMETIC_EXCEPTION;
    }
    result = static_cast<Long>(static_cast<ULong>(dividend) / bottom);
    return NOERROR;
}

ECode CLong::RemainderUnsigned(
    /* [in] */ Long dividend,
    /* [in] */ Long divisor,
    /* [out] */ Long& result)
{
    ULong bottom = static_cast<ULong>(divisor);
    if (0 == bottom) {
        // The code the rest of the library answers a division by nothing with.
        return E_ARITHMETIC_EXCEPTION;
    }
    result = static_cast<Long>(static_cast<ULong>(dividend) % bottom);
    return NOERROR;
}

ECode CLong::ParseUnsignedLong(
    /* [in] */ const String& str,
    /* [in] */ Integer radix,
    /* [out] */ Long& value)
{
    return StringUtils::ParseUnsignedLong(str, radix, value);
}

ECode CLong::ParseUnsignedLong(
    /* [in] */ const String& str,
    /* [out] */ Long& value)
{
    return StringUtils::ParseUnsignedLong(str, value);
}

ECode CLong::GetLong(
    /* [in] */ const String& nm,
    /* [out] */ AutoPtr<ILong>& result)
{
    result = nullptr;

    // As GetInteger of Integer does: a null name, a name that is not there and
    // a text that is not a number all answer nothing, none of them is refused.
    if (nm.IsNull()) {
        return NOERROR;
    }

    String text;
    if (FAILED(System::GetProperty(nm, text)) || text.IsNull()) {
        return NOERROR;
    }

    AutoPtr<ILong> decoded;
    if (FAILED(Decode(text, decoded)) || (nullptr == decoded.Get())) {
        return NOERROR;
    }

    result = decoded;
    return NOERROR;
}

ECode CLong::GetLong(
    /* [in] */ const String& nm,
    /* [in] */ Long value,
    /* [out] */ AutoPtr<ILong>& result)
{
    FAIL_RETURN(GetLong(nm, result));
    if (nullptr == result.Get()) {
        return CLong::New(value, IID_ILong, (IInterface**)&result);
    }
    return NOERROR;
}

}  // namespace core
}  // namespace como
