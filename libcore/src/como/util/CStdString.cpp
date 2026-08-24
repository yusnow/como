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

#include "como/util/CStdString.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(CStdString, SyncObject, IStdString);
COMO_OBJECT_IMPL(CStdString);

ECode CStdString::Constructor(
    /* [in] */ const String& str)
{
    mString = str.string();
    return NOERROR;
}

ECode CStdString::GetStdString(
    /* [out] */ HANDLE& stdstr)
{
    stdstr = reinterpret_cast<HANDLE>(&mString);
    return NOERROR;
}

ECode CStdString::SetStdString(
    /* [in] */ HANDLE stdstr)
{
    if (0 == stdstr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mString = *reinterpret_cast<std::string*>(stdstr);
    return NOERROR;
}

ECode CStdString::Append(
    /* [in] */ HANDLE stdstr)
{
    if (0 == stdstr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mString.append(*reinterpret_cast<std::string*>(stdstr));
    return NOERROR;
}

ECode CStdString::GetLength(
    /* [out] */ Integer& length)
{
    length = mString.length();
    return NOERROR;
}

ECode CStdString::GetCharAt(
    /* [in] */ Integer index,
    /* [out] */ Char& c)
{
    if ((index < 0) || (index >= static_cast<Integer>(mString.length()))) {
        return como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    c = mString[index];
    return NOERROR;
}

ECode CStdString::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    IStdString* otherStr = IStdString::Probe(other);
    if (nullptr == otherStr) {
        result = -1;
        return NOERROR;
    }

    HANDLE otherStdStr;
    ECode ec = otherStr->GetStdString(otherStdStr);
    if (FAILED(ec)) {
        result = -1;
        return ec;
    }
    if (0 == otherStdStr) {
        result = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    result = mString.compare(*reinterpret_cast<std::string*>(otherStdStr));
    return NOERROR;
}

ECode CStdString::ToString(
    /* [out] */ String& str)
{
    str = mString.c_str();
    return NOERROR;
}

} // namespace util
} // namespace como
