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

#include "como/core/CShort.h"
#include "como/core/StringUtils.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {


/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::ShortStatic::Class;
using como::core::ShortStatic::IID_Class;

COMO_INTERFACE_IMPL_5(CShort, SyncObject, IShort, INumber, ISerializable,
        IComparable, Class);

COMO_OBJECT_IMPL(CShort);

ECode CShort::Constructor(
    /* [in] */ Short value)
{
    mValue = value;
    return NOERROR;
}

ECode CShort::ByteValue(
    /* [out] */ Byte& value)
{
    value = static_cast<Byte>(mValue);
    return NOERROR;
}

ECode CShort::ShortValue(
    /* [out] */ Short& value)
{
    value = mValue;
    return NOERROR;
}

ECode CShort::IntegerValue(
    /* [out] */ Integer& value)
{
    value = static_cast<Integer>(mValue);
    return NOERROR;
}

ECode CShort::LongValue(
    /* [out] */ Long& value)
{
    value = static_cast<Long>(mValue);
    return NOERROR;
}

ECode CShort::FloatValue(
    /* [out] */ Float& value)
{
    value = static_cast<Float>(mValue);
    return NOERROR;
}

ECode CShort::DoubleValue(
    /* [out] */ Double& value)
{
    value = static_cast<Double>(mValue);
    return NOERROR;
}

ECode CShort::GetValue(
    /* [out] */ Short& value)
{
    value = mValue;
    return NOERROR;
}

ECode CShort::CompareTo(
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

    IShort* s = IShort::Probe(other);
    if (nullptr == s) {
        result = -1;
        return NOERROR;
    }

    Short sv;
    s->GetValue(sv);
    result = (mValue == sv ? 0 : (mValue > sv ? 1 : -1));
    return NOERROR;
}

ECode CShort::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    IShort* s = IShort::Probe(other);
    if (nullptr == s) {
        result = false;
        return NOERROR;
    }

    Short sv;
    s->GetValue(sv);
    result = mValue == sv;
    return NOERROR;
}

ECode CShort::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = static_cast<Integer>(mValue);
    return NOERROR;
}

ECode CShort::ToString(
    /* [out] */ String& str)
{
    str = String::Format("%d", mValue);
    return NOERROR;
}

ECode CShort::ParseShort(
    /* [in] */ const String& str,
    /* [in] */ Integer radix,
    /* [out] */ Short& value)
{
    return StringUtils::ParseShort(str, radix, value);
}

ECode CShort::ParseShort(
    /* [in] */ const String& str,
    /* [out] */ Short& value)
{
    return StringUtils::ParseShort(str, value);
}

ECode CShort::ToString(
    /* [in] */ Short value,
    /* [in] */ Integer radix,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(static_cast<Integer>(value), radix);
    return NOERROR;
}

ECode CShort::ToString(
    /* [in] */ Short value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CShort::ReverseBytes(
    /* [in] */ Short value,
    /* [out] */ Short& result)
{
    unsigned short u = static_cast<unsigned short>(value);
    result = static_cast<Short>(((u & 0xffULL) << 8) | ((u >> 8) & 0xffULL));
    return NOERROR;
}

ECode CShort::ToUnsignedInt(
    /* [in] */ Short value,
    /* [out] */ Integer& result)
{
    result = static_cast<Integer>(static_cast<Integer>(value) & 0xffff);
    return NOERROR;
}

ECode CShort::ToUnsignedLong(
    /* [in] */ Short value,
    /* [out] */ Long& result)
{
    result = static_cast<Long>(static_cast<Integer>(value) & 0xffff);
    return NOERROR;
}

ECode CShort::Compare(
    /* [in] */ Short value,
    /* [in] */ Short anotherValue,
    /* [out] */ Integer& result)
{
    /**
     * Java answers the difference itself here, not the -1, 0, 1 that
     * Integer.compare and Long.compare answer: Short.compare, Byte.compare
     * and Character.compare are all "x - y". A caller that reads the
     * answer as a distance rather than as a sign can tell the two apart,
     * so it is the difference that is answered.
     */
    result = (Integer)value - (Integer)anotherValue;
    return NOERROR;
}

ECode CShort::HashCode(
    /* [in] */ Short value,
    /* [out] */ Integer& result)
{
    result = static_cast<Integer>(value);
    return NOERROR;
}

ECode CShort::Decode(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IShort>& result)
{
    Integer radix;
    String number;
    FAIL_RETURN(StringUtils::RadixAndNumberOfTheText(str, radix, number));

    Short value;
    FAIL_RETURN(StringUtils::ParseShort(number, radix, value));
    return CShort::New(value, IID_IShort, (IInterface**)&result);
}

ECode CShort::ValueOf(
    /* [in] */ Short value,
    /* [out] */ AutoPtr<IShort>& result)
{
    return CShort::New(value, IID_IShort, (IInterface**)&result);
}

ECode CShort::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IShort>& result)
{
    Short value;
    FAIL_RETURN(StringUtils::ParseShort(str, value));
    return CShort::New(value, IID_IShort, (IInterface**)&result);
}

}  // namespace core
}  // namespace como
