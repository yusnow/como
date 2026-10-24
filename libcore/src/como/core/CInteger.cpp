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

#include "como/core/CInteger.h"
#include "como/core/StringUtils.h"
#include "innerdef.h"
#include "como/core/System.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {


/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::IntegerStatic::Class;
using como::core::IntegerStatic::IID_Class;

COMO_INTERFACE_IMPL_5(CInteger, SyncObject, IInteger, INumber, ISerializable,
        IComparable, Class);

COMO_OBJECT_IMPL(CInteger);

/*
 * The number widened to a Long as though it had no sign, which is what
 * java.lang.Integer.toUnsignedLong answers: -1 therefore reads as 4294967295,
 * and every writing of it -- in radix two as much as in radix ten -- is the
 * writing of that number, not of the number with its sign.
 */
static Long AsThoughItHadNoSign(
    /* [in] */ Integer value)
{
    return static_cast<Long>(static_cast<unsigned int>(value));
}

ECode CInteger::Constructor(
    /* [in] */ Integer value)
{
    mValue = value;
    return NOERROR;
}

ECode CInteger::ByteValue(
    /* [out] */ Byte& value)
{
    value = static_cast<Byte>(mValue);
    return NOERROR;
}

ECode CInteger::ShortValue(
    /* [out] */ Short& value)
{
    value = static_cast<Short>(mValue);
    return NOERROR;
}

ECode CInteger::IntegerValue(
    /* [out] */ Integer& value)
{
    value = mValue;
    return NOERROR;
}

ECode CInteger::LongValue(
    /* [out] */ Long& value)
{
    value = static_cast<Long>(mValue);
    return NOERROR;
}

ECode CInteger::FloatValue(
    /* [out] */ Float& value)
{
    value = static_cast<Float>(mValue);
    return NOERROR;
}

ECode CInteger::DoubleValue(
    /* [out] */ Double& value)
{
    value = static_cast<Double>(mValue);
    return NOERROR;
}

ECode CInteger::GetValue(
    /* [out] */ Integer& value)
{
    value = mValue;
    return NOERROR;
}

ECode CInteger::CompareTo(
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

    IInteger* i = IInteger::Probe(other);
    if (nullptr == i) {
        result = -1;
        return NOERROR;
    }

    Integer iv;
    i->GetValue(iv);
    result = (mValue == iv ? 0 : (mValue > iv ? 1 : -1));
    return NOERROR;
}

ECode CInteger::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    IInteger* i = IInteger::Probe(other);
    if (nullptr == i) {
        result = false;
        return NOERROR;
    }

    Integer iv;
    i->GetValue(iv);
    result = mValue == iv;
    return NOERROR;
}

ECode CInteger::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = mValue;
    return NOERROR;
}

ECode CInteger::ToString(
    /* [out] */ String& str)
{
    str = String::Format("%d", mValue);
    return NOERROR;
}

/*-------------------------------------------------------------------------
 * como::core::IntegerStatic::Class -- static members of java.lang.Integer.
 * Nothing below reads a member: these are reached with no object of their
 * own behind them, and give the same answer when reflection hands one over.
 * Each defers to StringUtils where the work is already done there.
 *-------------------------------------------------------------------------*/
ECode CInteger::ParseInt(
    /* [in] */ const String& str,
    /* [in] */ Integer radix,
    /* [out] */ Integer& value)
{
    return StringUtils::ParseInteger(str, radix, value);
}

ECode CInteger::ParseInt(
    /* [in] */ const String& str,
    /* [out] */ Integer& value)
{
    return StringUtils::ParseInteger(str, value);
}

ECode CInteger::ToString(
    /* [in] */ Integer value,
    /* [in] */ Integer radix,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value, radix);
    return NOERROR;
}

ECode CInteger::ToString(
    /* [in] */ Integer value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CInteger::BitCount(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    result = 0;
    while (u != 0) {
        result++;
        u &= (u - 1);
    }
    return NOERROR;
}

ECode CInteger::HighestOneBit(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    u |= (u >> 1);
    u |= (u >> 2);
    u |= (u >> 4);
    u |= (u >> 8);
    u |= (u >> 16);
    result = static_cast<Integer>(u - (u >> 1));
    return NOERROR;
}

ECode CInteger::Signum(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    result = (value > 0) ? 1 : ((value < 0) ? -1 : 0);
    return NOERROR;
}

ECode CInteger::LowestOneBit(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    result = static_cast<Integer>(u & (0u - u));
    return NOERROR;
}

ECode CInteger::NumberOfLeadingZeros(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    Integer n = 32;
    while (u != 0) {
        u >>= 1;
        n--;
    }
    result = n;
    return NOERROR;
}

ECode CInteger::NumberOfTrailingZeros(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    if (u == 0) {
        result = 32;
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

ECode CInteger::Reverse(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    u = ((u >> 1) & 0x55555555ULL) | ((u & 0x55555555ULL) << 1);
    u = ((u >> 2) & 0x33333333ULL) | ((u & 0x33333333ULL) << 2);
    u = ((u >> 4) & 0xf0f0f0fULL) | ((u & 0xf0f0f0fULL) << 4);
    u = ((u >> 8) & 0xff00ffULL) | ((u & 0xff00ffULL) << 8);
    u = ((u >> 16) & 0xffffULL) | ((u & 0xffffULL) << 16);
    result = static_cast<Integer>(u);
    return NOERROR;
}

ECode CInteger::ReverseBytes(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    result = static_cast<Integer>(((u & 0xffULL) << 24) | ((u & 0xff00ULL) << 8) | ((u >> 8) & 0xff00ULL) | ((u >> 24) & 0xffULL));
    return NOERROR;
}

ECode CInteger::RotateLeft(
    /* [in] */ Integer value,
    /* [in] */ Integer distance,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    Integer d = distance & 31;
    result = (d == 0) ? value
            : static_cast<Integer>((u << d) | (u >> (32 - d)));
    return NOERROR;
}

ECode CInteger::RotateRight(
    /* [in] */ Integer value,
    /* [in] */ Integer distance,
    /* [out] */ Integer& result)
{
    unsigned int u = static_cast<unsigned int>(value);
    Integer d = distance & 31;
    result = (d == 0) ? value
            : static_cast<Integer>((u >> d) | (u << (32 - d)));
    return NOERROR;
}

ECode CInteger::Compare(
    /* [in] */ Integer value,
    /* [in] */ Integer anotherValue,
    /* [out] */ Integer& result)
{
    result = (value == anotherValue) ? 0 : (value < anotherValue ? -1 : 1);
    return NOERROR;
}

ECode CInteger::Max(
    /* [in] */ Integer value,
    /* [in] */ Integer anotherValue,
    /* [out] */ Integer& result)
{
    result = (value > anotherValue) ? value : anotherValue;
    return NOERROR;
}

ECode CInteger::Min(
    /* [in] */ Integer value,
    /* [in] */ Integer anotherValue,
    /* [out] */ Integer& result)
{
    result = (value < anotherValue) ? value : anotherValue;
    return NOERROR;
}

ECode CInteger::Sum(
    /* [in] */ Integer value,
    /* [in] */ Integer anotherValue,
    /* [out] */ Integer& result)
{
    result = value + anotherValue;
    return NOERROR;
}

ECode CInteger::HashCode(
    /* [in] */ Integer value,
    /* [out] */ Integer& result)
{
    result = value;
    return NOERROR;
}

ECode CInteger::ToBinaryString(
    /* [in] */ Integer value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(AsThoughItHadNoSign(value), 2);
    return NOERROR;
}

ECode CInteger::ToOctalString(
    /* [in] */ Integer value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(AsThoughItHadNoSign(value), 8);
    return NOERROR;
}

ECode CInteger::ToHexString(
    /* [in] */ Integer value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(AsThoughItHadNoSign(value), 16);
    return NOERROR;
}

ECode CInteger::ToUnsignedString(
    /* [in] */ Integer value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(AsThoughItHadNoSign(value));
    return NOERROR;
}

ECode CInteger::ToUnsignedString(
    /* [in] */ Integer value,
    /* [in] */ Integer radix,
    /* [out] */ String& str)
{
    if ((radix < 2) || (radix > 36)) {
        return E_NUMBER_FORMAT_EXCEPTION;
    }
    str = StringUtils::ToString(AsThoughItHadNoSign(value), radix);
    return NOERROR;
}

ECode CInteger::ToUnsignedLong(
    /* [in] */ Integer value,
    /* [out] */ Long& result)
{
    result = AsThoughItHadNoSign(value);
    return NOERROR;
}

ECode CInteger::Decode(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IInteger>& result)
{
    Integer radix;
    String number;
    FAIL_RETURN(StringUtils::RadixAndNumberOfTheText(str, radix, number));

    Integer value;
    FAIL_RETURN(StringUtils::ParseInteger(number, radix, value));
    return CInteger::New(value, IID_IInteger, (IInterface**)&result);
}

ECode CInteger::ValueOf(
    /* [in] */ Integer value,
    /* [out] */ AutoPtr<IInteger>& result)
{
    return CInteger::New(value, IID_IInteger, (IInterface**)&result);
}

ECode CInteger::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IInteger>& result)
{
    Integer value;
    FAIL_RETURN(StringUtils::ParseInteger(str, value));
    return CInteger::New(value, IID_IInteger, (IInterface**)&result);
}

ECode CInteger::CompareUnsigned(
    /* [in] */ Integer x,
    /* [in] */ Integer y,
    /* [out] */ Integer& result)
{
    UInteger left = static_cast<UInteger>(x);
    UInteger right = static_cast<UInteger>(y);
    result = (left < right) ? -1 : ((left > right) ? 1 : 0);
    return NOERROR;
}

ECode CInteger::DivideUnsigned(
    /* [in] */ Integer dividend,
    /* [in] */ Integer divisor,
    /* [out] */ Integer& result)
{
    UInteger bottom = static_cast<UInteger>(divisor);
    if (0 == bottom) {
        // java raises ArithmeticException("/ by zero"), and this is the code
        // the rest of the library answers a division by nothing with
        // (BigDecimal::Divide, BigInteger, CMath::FloorDiv).
        return E_ARITHMETIC_EXCEPTION;
    }
    result = static_cast<Integer>(static_cast<UInteger>(dividend) / bottom);
    return NOERROR;
}

ECode CInteger::RemainderUnsigned(
    /* [in] */ Integer dividend,
    /* [in] */ Integer divisor,
    /* [out] */ Integer& result)
{
    UInteger bottom = static_cast<UInteger>(divisor);
    if (0 == bottom) {
        return E_ARITHMETIC_EXCEPTION;
    }
    result = static_cast<Integer>(static_cast<UInteger>(dividend) % bottom);
    return NOERROR;
}

ECode CInteger::ParseUnsignedInt(
    /* [in] */ const String& str,
    /* [in] */ Integer radix,
    /* [out] */ Integer& value)
{
    return StringUtils::ParseUnsignedInteger(str, radix, value);
}

ECode CInteger::ParseUnsignedInt(
    /* [in] */ const String& str,
    /* [out] */ Integer& value)
{
    return StringUtils::ParseUnsignedInteger(str, value);
}

ECode CInteger::GetInteger(
    /* [in] */ const String& nm,
    /* [out] */ AutoPtr<IInteger>& result)
{
    result = nullptr;

    // java asks the property table with the name it was given, is refused for a
    // null one as much as for a name that is not there, and swallows both: the
    // answer is "nothing" either way.
    if (nm.IsNull()) {
        return NOERROR;
    }

    String text;
    if (FAILED(System::GetProperty(nm, text)) || text.IsNull()) {
        return NOERROR;
    }

    // What is written may be written the way a Java source writes a number -
    // java reads it with decode - and a text that is not such a number is
    // swallowed the same way, leaving the answer as "nothing".
    AutoPtr<IInteger> decoded;
    if (FAILED(Decode(text, decoded)) || (nullptr == decoded.Get())) {
        return NOERROR;
    }

    result = decoded;
    return NOERROR;
}

ECode CInteger::GetInteger(
    /* [in] */ const String& nm,
    /* [in] */ Integer value,
    /* [out] */ AutoPtr<IInteger>& result)
{
    FAIL_RETURN(GetInteger(nm, result));
    if (nullptr == result.Get()) {
        return CInteger::New(value, IID_IInteger, (IInterface**)&result);
    }
    return NOERROR;
}

}  // namespace core
}  // namespace como
