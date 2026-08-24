//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#ifndef __COMO_UTIL_CSTDSTRING_H__
#define __COMO_UTIL_CSTDSTRING_H__

#include "como/core/SyncObject.h"
#include "como.util.IStdString.h"
#include "_como_util_CStdString.h"
#include <comostring.h>
#include <string>

using como::core::SyncObject;

namespace como {
namespace util {

Coclass(CStdString)
    , public SyncObject
    , public IStdString
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const String& str);

    ECode GetStdString(
        /* [out] */ HANDLE& stdstr) override;

    ECode SetStdString(
        /* [in] */ HANDLE stdstr) override;

    ECode Append(
        /* [in] */ HANDLE stdstr) override;

    ECode SetString(
        /* [in] */ const String& str) override;

    ECode Append(
        /* [in] */ const String& str) override;

    ECode GetLength(
        /* [out] */ Integer& length) override;

    ECode GetCharAt(
        /* [in] */ Integer index,
        /* [out] */ Char& c) override;

    ECode GetCharCodeAt(
        /* [in] */ Integer index,
        /* [out] */ Integer& code) override;

    ECode IndexOf(
        /* [in] */ const String& str,
        /* [out] */ Integer& index) override;

    ECode LastIndexOf(
        /* [in] */ const String& str,
        /* [out] */ Integer& index) override;

    ECode StartsWith(
        /* [in] */ const String& prefix,
        /* [out] */ Boolean& result) override;

    ECode EndsWith(
        /* [in] */ const String& suffix,
        /* [out] */ Boolean& result) override;

    ECode Contains(
        /* [in] */ const String& str,
        /* [out] */ Boolean& result) override;

    ECode Substring(
        /* [in] */ Integer start,
        /* [in] */ Integer end,
        /* [out] */ String& str) override;

    ECode ToLowerCase(
        /* [out] */ String& str) override;

    ECode ToUpperCase(
        /* [out] */ String& str) override;

    ECode Trim(
        /* [out] */ String& str) override;

    ECode TrimStart(
        /* [out] */ String& str) override;

    ECode TrimEnd(
        /* [out] */ String& str) override;

    ECode Repeat(
        /* [in] */ Integer count,
        /* [out] */ String& str) override;

    ECode Replace(
        /* [in] */ const String& target,
        /* [in] */ const String& replacement,
        /* [out] */ String& str) override;

    ECode PadStart(
        /* [in] */ Integer targetLength,
        /* [in] */ const String& padString,
        /* [out] */ String& str) override;

    ECode PadEnd(
        /* [in] */ Integer targetLength,
        /* [in] */ const String& padString,
        /* [out] */ String& str) override;

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override;

    ECode ToString(
        /* [out] */ String& str) override;

private:
    std::string mString;
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_CSTDSTRING_H__
