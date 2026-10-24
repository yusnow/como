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

#include "como/core/CBoolean.h"
#include "como/core/StringUtils.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {

/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::BooleanStatic::Class;
using como::core::BooleanStatic::IID_Class;

COMO_INTERFACE_IMPL_4(CBoolean, SyncObject, IBoolean, IComparable, ISerializable,
        Class);

COMO_OBJECT_IMPL(CBoolean);

ECode CBoolean::Constructor(
    /* [in] */ Boolean value)
{
    mValue = value;
    return NOERROR;
}

ECode CBoolean::ParseBoolean(
    /* [in] */ const String& str,
    /* [out] */ Boolean& value)
{
    value = str.EqualsIgnoreCase("true");
    return NOERROR;
}

ECode CBoolean::ToString(
    /* [in] */ Boolean value,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(value);
    return NOERROR;
}

ECode CBoolean::Compare(
    /* [in] */ Boolean value,
    /* [in] */ Boolean anotherValue,
    /* [out] */ Integer& result)
{
    result = (value == anotherValue) ? 0 : (value ? 1 : -1);
    return NOERROR;
}

ECode CBoolean::HashCode(
    /* [in] */ Boolean value,
    /* [out] */ Integer& result)
{
    result = value ? 1231 : 1237;
    return NOERROR;
}

ECode CBoolean::LogicalAnd(
    /* [in] */ Boolean value,
    /* [in] */ Boolean anotherValue,
    /* [out] */ Boolean& result)
{
    result = value && anotherValue;
    return NOERROR;
}

ECode CBoolean::LogicalOr(
    /* [in] */ Boolean value,
    /* [in] */ Boolean anotherValue,
    /* [out] */ Boolean& result)
{
    result = value || anotherValue;
    return NOERROR;
}

ECode CBoolean::LogicalXor(
    /* [in] */ Boolean value,
    /* [in] */ Boolean anotherValue,
    /* [out] */ Boolean& result)
{
    result = value != anotherValue;
    return NOERROR;
}

ECode CBoolean::ValueOf(
    /* [in] */ Boolean value,
    /* [out] */ AutoPtr<IBoolean>& result)
{
    return CBoolean::New(value, IID_IBoolean, (IInterface**)&result);
}

ECode CBoolean::ValueOf(
    /* [in] */ const String& str,
    /* [out] */ AutoPtr<IBoolean>& result)
{
    return CBoolean::New(str.EqualsIgnoreCase("true"), IID_IBoolean,
                                                    (IInterface**)&result);
}

ECode CBoolean::GetValue(
    /* [out] */ Boolean& value)
{
    value = mValue;
    return NOERROR;
}

ECode CBoolean::CompareTo(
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

    IBoolean* bo = IBoolean::Probe(other);
    if (nullptr == bo) {
        result = -1;
        return NOERROR;
    }
    Boolean ov;
    bo->GetValue(ov);
    result = mValue == ov ? 0 : mValue ? 1 : -1;
    return NOERROR;
}

ECode CBoolean::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    IBoolean* bo = IBoolean::Probe(other);
    if (nullptr == bo) {
        result = false;
        return NOERROR;
    }
    Boolean ov;
    bo->GetValue(ov);
    result = mValue == ov;
    return NOERROR;
}

ECode CBoolean::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = mValue ? 1231 : 1237;
    return NOERROR;
}

ECode CBoolean::ToString(
    /* [out] */ String& str)
{
    str = mValue ? "true" : "false";
    return NOERROR;
}

}  // namespace core
}  // namespace como
