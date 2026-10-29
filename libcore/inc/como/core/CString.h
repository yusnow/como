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

#ifndef COMO_CORE_CSTRING_H_
#define COMO_CORE_CSTRING_H_

#include "como/core/SyncObject.h"
#include "como.core.ICharSequence.h"
#include "como.core.IComparable.h"
#include "como.core.IString.h"
#include "como.core.StringStatic.Class.h"
#include "como.io.ISerializable.h"
#include "_como_core_CString.h"
#include <comostring.h>

using como::io::ISerializable;

namespace como {
namespace core {

Coclass(CString), public SyncObject, public ICharSequence, public IComparable, public ISerializable,
    public IString, public StringStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const String& str);

    ECode Constructor(
        /* [in] */ const Array<Char>& chars);

    ECode Constructor(
        /* [in] */ const Array<Char>& chars,
        /* [in] */ Integer start,
        /* [in] */ Integer length);

    ECode GetLength(
        /* [out] */ Integer& number) override;

    ECode GetCharAt(
        /* [in] */ Integer index,
        /* [out] */ Char& c) override;

    ECode SubSequence(
        /* [in] */ Integer start,
        /* [in] */ Integer end,
        /* [out] */ AutoPtr<ICharSequence>& subcsq) override;

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    ECode ToString(
        /* [out] */ String& str) override;

    ECode IndexOf(
        /* [in] */ Char c,
        /* [in] */ Integer fromCharIndex,
        /* [out] */ Integer& result) override;

    ECode IndexOf(
        /* [in] */ const String& substr,
        /* [in] */ Integer fromCharIndex,
        /* [out] */ Integer& result) override;

    ECode LastIndexOf(
        /* [in] */ Char c,
        /* [in] */ Integer fromCharIndex,
        /* [out] */ Integer& result) override;

    ECode LastIndexOf(
        /* [in] */ const String& substr,
        /* [in] */ Integer fromCharIndex,
        /* [out] */ Integer& result) override;

    ECode StartsWith(
        /* [in] */ const String& prefix,
        /* [in] */ Integer fromCharIndex,
        /* [out] */ Boolean& result) override;

    ECode EndsWith(
        /* [in] */ const String& suffix,
        /* [out] */ Boolean& result) override;

    ECode Contains(
        /* [in] */ const String& substr,
        /* [out] */ Boolean& result) override;

    ECode IsEmpty(
        /* [out] */ Boolean& result) override;

    ECode Trim(
        /* [out] */ String& result) override;

    ECode ToLowerCase(
        /* [out] */ String& result) override;

    ECode ToUpperCase(
        /* [out] */ String& result) override;

    ECode Replace(
        /* [in] */ Char oldChar,
        /* [in] */ Char newChar,
        /* [out] */ String& result) override;

    ECode Replace(
        /* [in] */ const String& target,
        /* [in] */ const String& replacement,
        /* [out] */ String& result) override;

    ECode Substring(
        /* [in] */ Integer beginIndex,
        /* [out] */ String& result) override;

    ECode Substring(
        /* [in] */ Integer beginIndex,
        /* [in] */ Integer endIndex,
        /* [out] */ String& result) override;

    ECode EqualsIgnoreCase(
        /* [in] */ const String& other,
        /* [out] */ Boolean& result) override;

    ECode CompareIgnoreCase(
        /* [in] */ const String& other,
        /* [out] */ Integer& result) override;

    ECode RegionMatches(
        /* [in] */ Integer toffset,
        /* [in] */ const String& other,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer length,
        /* [out] */ Boolean& result) override;

    ECode RegionMatchesIgnoreCase(
        /* [in] */ Integer toffset,
        /* [in] */ const String& other,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer length,
        /* [out] */ Boolean& result) override;

    ECode ToCharArray(
        /* [out] */ Array<Char>& chars) override;

    ECode ValueOf(
        /* [in] */ Boolean b,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ Char c,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ const Array<Char>& data,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ const Array<Char>& data,
        /* [in] */ Integer offset,
        /* [in] */ Integer count,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ Double d,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ Float f,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ Integer i,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ Long l,
        /* [out] */ String& str) override;

    ECode ValueOf(
        /* [in] */ IInterface* obj,
        /* [out] */ String& str) override;

    ECode CopyValueOf(
        /* [in] */ const Array<Char>& data,
        /* [out] */ String& str) override;

    ECode CopyValueOf(
        /* [in] */ const Array<Char>& data,
        /* [in] */ Integer offset,
        /* [in] */ Integer count,
        /* [out] */ String& str) override;

private:
    String mString;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CSTRING_H_
