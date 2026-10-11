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

#ifndef COMO_CORE_CBOOLEAN_H_
#define COMO_CORE_CBOOLEAN_H_

#include "como/core/SyncObject.h"
#include "como.core.IBoolean.h"
#include "como.core.BooleanStatic.Class.h"
#include "como.core.IComparable.h"
#include "como.io.ISerializable.h"
#include "_como_core_CBoolean.h"

using como::io::ISerializable;

namespace como {
namespace core {

Coclass(CBoolean), public SyncObject, public IBoolean, public IComparable, public ISerializable,
    public BooleanStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Boolean value);

    ECode ParseBoolean(
        /* [in] */ const String& str,
        /* [out] */ Boolean& value) override;

    ECode ToString(
        /* [in] */ Boolean value,
        /* [out] */ String& str) override;

    ECode Compare(
        /* [in] */ Boolean value,
        /* [in] */ Boolean anotherValue,
        /* [out] */ Integer& result) override;

    ECode HashCode(
        /* [in] */ Boolean value,
        /* [out] */ Integer& result) override;

    ECode LogicalAnd(
        /* [in] */ Boolean value,
        /* [in] */ Boolean anotherValue,
        /* [out] */ Boolean& result) override;

    ECode LogicalOr(
        /* [in] */ Boolean value,
        /* [in] */ Boolean anotherValue,
        /* [out] */ Boolean& result) override;

    ECode LogicalXor(
        /* [in] */ Boolean value,
        /* [in] */ Boolean anotherValue,
        /* [out] */ Boolean& result) override;

    ECode ValueOf(
        /* [in] */ Boolean value,
        /* [out] */ AutoPtr<IBoolean>& result) override;

    ECode ValueOf(
        /* [in] */ const String& str,
        /* [out] */ AutoPtr<IBoolean>& result) override;

    ECode GetValue(
        /* [out] */ Boolean& value) override;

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
    Boolean mValue;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CBOOLEAN_H_
