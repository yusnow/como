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

#ifndef COMO_CORE_CFLOAT_H_
#define COMO_CORE_CFLOAT_H_

#include "como.core.IFloat.h"
#include "como.core.FloatStatic.Class.h"
#include "como.core.INumber.h"
#include "como.core.IComparable.h"
#include "como.io.ISerializable.h"
#include "_como_core_CFloat.h"
#include "como/core/SyncObject.h"

using como::io::ISerializable;

namespace como {
namespace core {

Coclass(CFloat), public SyncObject, public IFloat, public INumber, public ISerializable,
    public IComparable, public FloatStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Float value);

    ECode ParseFloat(
        /* [in] */ const String& str,
        /* [out] */ Float& value) override;

    ECode ToString(
        /* [in] */ Float value,
        /* [out] */ String& str) override;

    ECode ToHexString(
        /* [in] */ Float value,
        /* [out] */ String& str) override;

    ECode IsNaN(
        /* [in] */ Float value,
        /* [out] */ Boolean& result) override;

    ECode IsInfinite(
        /* [in] */ Float value,
        /* [out] */ Boolean& result) override;

    ECode IsFinite(
        /* [in] */ Float value,
        /* [out] */ Boolean& result) override;

    ECode Max(
        /* [in] */ Float value,
        /* [in] */ Float anotherValue,
        /* [out] */ Float& result) override;

    ECode Min(
        /* [in] */ Float value,
        /* [in] */ Float anotherValue,
        /* [out] */ Float& result) override;

    ECode Sum(
        /* [in] */ Float value,
        /* [in] */ Float anotherValue,
        /* [out] */ Float& result) override;

    ECode Compare(
        /* [in] */ Float value,
        /* [in] */ Float anotherValue,
        /* [out] */ Integer& result) override;

    ECode HashCode(
        /* [in] */ Float value,
        /* [out] */ Integer& result) override;

    ECode FloatToIntBits(
        /* [in] */ Float value,
        /* [out] */ Integer& bits) override;

    ECode FloatToRawIntBits(
        /* [in] */ Float value,
        /* [out] */ Integer& bits) override;

    ECode IntBitsToFloat(
        /* [in] */ Integer bits,
        /* [out] */ Float& value) override;

    ECode ValueOf(
        /* [in] */ Float value,
        /* [out] */ AutoPtr<IFloat>& result) override;

    ECode ValueOf(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<IFloat>& result) override;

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
        /* [out] */ Float& value) override;

    ECode IsInfinite(
        /* [out] */ Boolean& infinite) override;

    ECode IsNaN(
        /* [out] */ Boolean& nan) override;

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
    Float mValue;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CFLOAT_H_
