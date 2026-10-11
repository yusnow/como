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

#ifndef COMO_CORE_CSHORT_H_
#define COMO_CORE_CSHORT_H_

#include "como.core.IShort.h"
#include "como.core.ShortStatic.Class.h"
#include "como.core.INumber.h"
#include "como.core.IComparable.h"
#include "como.io.ISerializable.h"
#include "_como_core_CShort.h"
#include "como/core/SyncObject.h"

using como::io::ISerializable;

namespace como {
namespace core {

Coclass(CShort), public SyncObject, public IShort, public INumber, public ISerializable,
    public IComparable, public ShortStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();
    ECode ParseShort(
        /* [in] */ const String& str,
        /* [in] */ Integer radix,
        /* [out] */ Short& value) override;

    ECode ParseShort(
        /* [in] */ const String& str,
        /* [out] */ Short& value) override;

    ECode ToString(
        /* [in] */ Short value,
        /* [in] */ Integer radix,
        /* [out] */ String& str) override;

    ECode ToString(
        /* [in] */ Short value,
        /* [out] */ String& str) override;

    ECode ReverseBytes(
        /* [in] */ Short value,
        /* [out] */ Short& result) override;

    ECode ToUnsignedInt(
        /* [in] */ Short value,
        /* [out] */ Integer& result) override;

    ECode ToUnsignedLong(
        /* [in] */ Short value,
        /* [out] */ Long& result) override;

    ECode Compare(
        /* [in] */ Short value,
        /* [in] */ Short anotherValue,
        /* [out] */ Integer& result) override;

    ECode HashCode(
        /* [in] */ Short value,
        /* [out] */ Integer& result) override;

    ECode Decode(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<IShort>& result) override;

    ECode ValueOf(
        /* [in] */ Short value,
        /* [out] */ AutoPtr<IShort>& result) override;

    ECode ValueOf(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<IShort>& result) override;

    ECode Constructor(
        /* [in] */ Short value);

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
        /* [out] */ Short& value) override;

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
    Short mValue;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CSHORT_H_
