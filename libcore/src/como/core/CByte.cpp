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

#include "como/core/CByte.h"
#include "como/core/StringUtils.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {


/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::ByteStatic::Class;
using como::core::ByteStatic::IID_Class;

COMO_INTERFACE_IMPL_5(CByte, SyncObject, IByte, INumber, ISerializable,
        IComparable, Class);

COMO_OBJECT_IMPL(CByte);

ECode CByte::Constructor(
    /* [in] */ Byte value)
{
    mValue = value;
    return NOERROR;
}

ECode CByte::ByteValue(
    /* [out] */ Byte& value)
{
    value = mValue;
    return NOERROR;
}

ECode CByte::ShortValue(
    /* [out] */ Short& value)
{
    value = static_cast<Short>(mValue);
    return NOERROR;
}

ECode CByte::IntegerValue(
    /* [out] */ Integer& value)
{
    value = static_cast<Integer>(mValue);
    return NOERROR;
}

ECode CByte::LongValue(
    /* [out] */ Long& value)
{
    value = static_cast<Long>(mValue);
    return NOERROR;
}

ECode CByte::FloatValue(
    /* [out] */ Float& value)
{
    value = static_cast<Float>(mValue);
    return NOERROR;
}

ECode CByte::DoubleValue(
    /* [out] */ Double& value)
{
    value = static_cast<Double>(mValue);
    return NOERROR;
}

ECode CByte::GetValue(
    /* [out] */ Byte& value)
{
    value = mValue;
    return NOERROR;
}

ECode CByte::CompareTo(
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

    IByte* b = IByte::Probe(other);
    if (nullptr == b) {
        result = -1;
        return NOERROR;
    }

    Byte ov;
    b->GetValue(ov);
    result = mValue == ov ? 0 : (mValue > ov ? 1 : -1);
    return NOERROR;
}

ECode CByte::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    IByte* b = IByte::Probe(other);
    if (nullptr == b) {
        result = false;
        return NOERROR;
    }

    Byte ov;
    b->GetValue(ov);
    result = mValue == ov;
    return NOERROR;
}

ECode CByte::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = static_cast<Integer>(mValue);
    return NOERROR;
}

ECode CByte::ToString(
    /* [out] */ String& str)
{
    str = String::Format("%d", mValue);
    return NOERROR;
}

ECode CByte::ParseByte(
    /* [in] */ const String& str,
    /* [in] */ Integer radix,
    /* [out] */ Byte& value)
{
    return StringUtils::ParseByte(str, radix, value);
}

ECode CByte::ParseByte(
    /* [in] */ const String& str,
    /* [out] */ Byte& value)
{
    return StringUtils::ParseByte(str, value);
}

ECode CByte::ToString(
    /* [in] */ Byte value,
    /* [in] */ Integer radix,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(static_cast<Integer>(value), radix);
    return NOERROR;
}

ECode CByte::ToString(
    /* [in] */ Byte value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CByte::ToUnsignedInt(
    /* [in] */ Byte value,
    /* [out] */ Integer& result)
{
    result = static_cast<Integer>(static_cast<Integer>(value) & 0xff);
    return NOERROR;
}

ECode CByte::ToUnsignedLong(
    /* [in] */ Byte value,
    /* [out] */ Long& result)
{
    result = static_cast<Long>(static_cast<Integer>(value) & 0xff);
    return NOERROR;
}

ECode CByte::Compare(
    /* [in] */ Byte value,
    /* [in] */ Byte anotherValue,
    /* [out] */ Integer& result)
{
    /**
     * Java answers the difference itself here, as Short.compare and
     * Character.compare do, and not the -1, 0, 1 of Integer.compare.
     */
    result = (Integer)value - (Integer)anotherValue;
    return NOERROR;
}

ECode CByte::HashCode(
    /* [in] */ Byte value,
    /* [out] */ Integer& result)
{
    result = static_cast<Integer>(value);
    return NOERROR;
}

ECode CByte::ToHexString(
    /* [in] */ Byte value,
    /* [out] */ String& str)
{
    str = StringUtils::ToHexString(static_cast<Integer>(value) & 0xff, false, 2);
    return NOERROR;
}

ECode CByte::Decode(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IByte>& result)
{
    Integer radix;
    String number;
    FAIL_RETURN(StringUtils::RadixAndNumberOfTheText(str, radix, number));

    Byte value;
    FAIL_RETURN(StringUtils::ParseByte(number, radix, value));
    return CByte::New(value, IID_IByte, (IInterface**)&result);
}

ECode CByte::ValueOf(
    /* [in] */ Byte value,
    /* [out] */ AutoPtr<IByte>& result)
{
    return CByte::New(value, IID_IByte, (IInterface**)&result);
}

ECode CByte::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IByte>& result)
{
    Byte value;
    FAIL_RETURN(StringUtils::ParseByte(str, value));
    return CByte::New(value, IID_IByte, (IInterface**)&result);
}

}  // namespace core
}  // namespace como
