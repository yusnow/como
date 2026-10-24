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

#ifndef COMO_CORE_CLONG_H_
#define COMO_CORE_CLONG_H_

#include "como.core.ILong.h"
#include "como.core.LongStatic.Class.h"
#include "como.core.INumber.h"
#include "como.core.IComparable.h"
#include "como.io.ISerializable.h"
#include "_como_core_CLong.h"
#include "como/core/SyncObject.h"

using como::io::ISerializable;

namespace como {
namespace core {

Coclass(CLong), public SyncObject, public ILong, public INumber, public ISerializable,
    public IComparable, public LongStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();
    ECode ParseLong(
        /* [in] */ const String& str,
        /* [in] */ Integer radix,
        /* [out] */ Long& value) override;

    ECode ParseLong(
        /* [in] */ const String& str,
        /* [out] */ Long& value) override;

    ECode ToString(
        /* [in] */ Long value,
        /* [in] */ Integer radix,
        /* [out] */ String& str) override;

    ECode ToString(
        /* [in] */ Long value,
        /* [out] */ String& str) override;

    ECode BitCount(
        /* [in] */ Long value,
        /* [out] */ Integer& result) override;

    ECode HighestOneBit(
        /* [in] */ Long value,
        /* [out] */ Long& result) override;

    ECode LowestOneBit(
        /* [in] */ Long value,
        /* [out] */ Long& result) override;

    ECode NumberOfLeadingZeros(
        /* [in] */ Long value,
        /* [out] */ Integer& result) override;

    ECode NumberOfTrailingZeros(
        /* [in] */ Long value,
        /* [out] */ Integer& result) override;

    ECode Reverse(
        /* [in] */ Long value,
        /* [out] */ Long& result) override;

    ECode ReverseBytes(
        /* [in] */ Long value,
        /* [out] */ Long& result) override;

    ECode RotateLeft(
        /* [in] */ Long value,
        /* [in] */ Integer distance,
        /* [out] */ Long& result) override;

    ECode RotateRight(
        /* [in] */ Long value,
        /* [in] */ Integer distance,
        /* [out] */ Long& result) override;

    ECode Signum(
        /* [in] */ Long value,
        /* [out] */ Integer& result) override;

    ECode Compare(
        /* [in] */ Long value,
        /* [in] */ Long anotherValue,
        /* [out] */ Integer& result) override;

    ECode Max(
        /* [in] */ Long value,
        /* [in] */ Long anotherValue,
        /* [out] */ Long& result) override;

    ECode Min(
        /* [in] */ Long value,
        /* [in] */ Long anotherValue,
        /* [out] */ Long& result) override;

    ECode Sum(
        /* [in] */ Long value,
        /* [in] */ Long anotherValue,
        /* [out] */ Long& result) override;

    ECode HashCode(
        /* [in] */ Long value,
        /* [out] */ Integer& result) override;

    ECode ToBinaryString(
        /* [in] */ Long value,
        /* [out] */ String& str) override;

    ECode ToOctalString(
        /* [in] */ Long value,
        /* [out] */ String& str) override;

    ECode ToHexString(
        /* [in] */ Long value,
        /* [out] */ String& str) override;

    ECode ToUnsignedString(
        /* [in] */ Long value,
        /* [out] */ String& str) override;

    ECode ToUnsignedString(
        /* [in] */ Long value,
        /* [in] */ Integer radix,
        /* [out] */ String& str) override;

    ECode Decode(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<ILong>& result) override;

    ECode ValueOf(
        /* [in] */ Long value,
        /* [out] */ AutoPtr<ILong>& result) override;

    ECode ValueOf(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<ILong>& result) override;

    ECode CompareUnsigned(
        /* [in] */ Long x,
        /* [in] */ Long y,
        /* [out] */ Integer& result) override;

    ECode DivideUnsigned(
        /* [in] */ Long dividend,
        /* [in] */ Long divisor,
        /* [out] */ Long& result) override;

    ECode RemainderUnsigned(
        /* [in] */ Long dividend,
        /* [in] */ Long divisor,
        /* [out] */ Long& result) override;

    ECode ParseUnsignedLong(
        /* [in] */ const String& str,
        /* [in] */ Integer radix,
        /* [out] */ Long& value) override;

    ECode ParseUnsignedLong(
        /* [in] */ const String& str,
        /* [out] */ Long& value) override;

    ECode GetLong(
        /* [in] */ const String& nm,
        /* [out] */ AutoPtr<ILong>& result) override;

    ECode GetLong(
        /* [in] */ const String& nm,
        /* [in] */ Long value,
        /* [out] */ AutoPtr<ILong>& result) override;


    ECode Constructor(
        /* [in] */ Long value);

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
        /* [out] */ Long& value) override;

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
    Long mValue;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CLONG_H_
