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

#ifndef COMO_CORE_CINTEGER_H_
#define COMO_CORE_CINTEGER_H_

#include "como.core.IInteger.h"
#include "como.core.IntegerStatic.Class.h"
#include "como.core.INumber.h"
#include "como.core.IComparable.h"
#include "como.io.ISerializable.h"
#include "_como_core_CInteger.h"
#include "como/core/SyncObject.h"

using como::io::ISerializable;

namespace como {
namespace core {

Coclass(CInteger), public SyncObject, public IInteger, public INumber, public ISerializable,
    public IComparable, public IntegerStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Integer value);

    /*------------------------------------------------------------------
     * como::core::IntegerStatic::Class -- what java.lang.Integer answers
     * without having an object. Nothing below touches this.
     */
    ECode ParseInt(
        /* [in] */ const String& str,
        /* [in] */ Integer radix,
        /* [out] */ Integer& value) override;

    ECode ParseInt(
        /* [in] */ const String& str,
        /* [out] */ Integer& value) override;

    ECode ToString(
        /* [in] */ Integer value,
        /* [in] */ Integer radix,
        /* [out] */ String& str) override;

    ECode ToString(
        /* [in] */ Integer value,
        /* [out] */ String& str) override;

    ECode BitCount(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode HighestOneBit(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode Signum(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;
    ECode LowestOneBit(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode NumberOfLeadingZeros(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode NumberOfTrailingZeros(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode Reverse(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode ReverseBytes(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode RotateLeft(
        /* [in] */ Integer value,
        /* [in] */ Integer distance,
        /* [out] */ Integer& result) override;

    ECode RotateRight(
        /* [in] */ Integer value,
        /* [in] */ Integer distance,
        /* [out] */ Integer& result) override;

    ECode Compare(
        /* [in] */ Integer value,
        /* [in] */ Integer anotherValue,
        /* [out] */ Integer& result) override;

    ECode Max(
        /* [in] */ Integer value,
        /* [in] */ Integer anotherValue,
        /* [out] */ Integer& result) override;

    ECode Min(
        /* [in] */ Integer value,
        /* [in] */ Integer anotherValue,
        /* [out] */ Integer& result) override;

    ECode Sum(
        /* [in] */ Integer value,
        /* [in] */ Integer anotherValue,
        /* [out] */ Integer& result) override;

    ECode HashCode(
        /* [in] */ Integer value,
        /* [out] */ Integer& result) override;

    ECode ToBinaryString(
        /* [in] */ Integer value,
        /* [out] */ String& str) override;

    ECode ToOctalString(
        /* [in] */ Integer value,
        /* [out] */ String& str) override;

    ECode ToHexString(
        /* [in] */ Integer value,
        /* [out] */ String& str) override;

    ECode ToUnsignedString(
        /* [in] */ Integer value,
        /* [out] */ String& str) override;

    ECode ToUnsignedString(
        /* [in] */ Integer value,
        /* [in] */ Integer radix,
        /* [out] */ String& str) override;

    ECode ToUnsignedLong(
        /* [in] */ Integer value,
        /* [out] */ Long& result) override;

    ECode Decode(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<IInteger>& result) override;

    ECode ValueOf(
        /* [in] */ Integer value,
        /* [out] */ AutoPtr<IInteger>& result) override;

    ECode ValueOf(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<IInteger>& result) override;

    ECode CompareUnsigned(
        /* [in] */ Integer x,
        /* [in] */ Integer y,
        /* [out] */ Integer& result) override;

    ECode DivideUnsigned(
        /* [in] */ Integer dividend,
        /* [in] */ Integer divisor,
        /* [out] */ Integer& result) override;

    ECode RemainderUnsigned(
        /* [in] */ Integer dividend,
        /* [in] */ Integer divisor,
        /* [out] */ Integer& result) override;

    ECode ParseUnsignedInt(
        /* [in] */ const String& str,
        /* [in] */ Integer radix,
        /* [out] */ Integer& value) override;

    ECode ParseUnsignedInt(
        /* [in] */ const String& str,
        /* [out] */ Integer& value) override;

    ECode GetInteger(
        /* [in] */ const String& nm,
        /* [out] */ AutoPtr<IInteger>& result) override;

    ECode GetInteger(
        /* [in] */ const String& nm,
        /* [in] */ Integer value,
        /* [out] */ AutoPtr<IInteger>& result) override;

    ECode ByteValue(
        /* [out] */ Byte& value) override;

    ECode ShortValue(
        /* [out] */ Short& value) override;

    ECode IntegerValue(
        /* [out] */ Integer& value) override;

    ECode LongValue(
        /* [out] */ Long& value) override;

    ECode FloatValue(
        /* [out] */ Float& value) override;

    ECode DoubleValue(
        /* [out] */ Double& value) override;

    ECode GetValue(
        /* [out] */ Integer& value) override;

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override;

    ECode Equals(
        /* [in] */ IInterface* other,
        /* [out] */ Boolean& result) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    ECode ToString(
        /* [out] */ String& str) override;

private:
    Integer mValue;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CINTEGER_H_
