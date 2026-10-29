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

#include "como/core/CString.h"

using como::io::IID_ISerializable;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_4(CString, SyncObject, ICharSequence, IComparable, ISerializable, IString);
COMO_OBJECT_IMPL(CString);

ECode CString::Constructor(
    /* [in] */ const String& str)
{
    mString = str;
    return NOERROR;
}

ECode CString::GetLength(
    /* [out] */ Integer& number)
{
    number = mString.GetLength();
    return NOERROR;
}

ECode CString::GetCharAt(
    /* [in] */ Integer index,
    /* [out] */ Char& c)
{
    if (index < 0 || index >= mString.GetLength()) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    c = mString.GetChar(index);
    return NOERROR;
}

ECode CString::SubSequence(
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [out] */ AutoPtr<ICharSequence>& subcsq)
{
    // An empty subsequence, start == end, is legal and yields an empty
    // sequence; only start > end is out of bounds.
    if (start < 0 || start > end || end > mString.GetLength()) {
        subcsq = nullptr;
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    String subStr = mString.Substring(start, end);
    subcsq = nullptr;
    return CString::New(subStr, IID_ICharSequence, (IInterface**)&subcsq);
}

ECode CString::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    // Nothing is not something to compare with: java's String.compareTo
    // answers a NullPointerException there, and so does this library.
    if (nullptr == other) {
        return E_NULL_POINTER_EXCEPTION;
    }

    ICharSequence* o = ICharSequence::Probe(other);
    if (nullptr == o) {
        result = -1;
        return NOERROR;
    }

    String str;
    o->ToString(str);
    result = mString.Compare(str);
    return NOERROR;
}

ECode CString::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    ICharSequence* o = ICharSequence::Probe(obj);
    if (nullptr == o) {
        result = false;
        return NOERROR;
    }

    String str;
    o->ToString(str);
    result = mString.Equals(str);
    return NOERROR;
}

ECode CString::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = mString.GetHashCode();
    return NOERROR;
}

ECode CString::ToString(
    /* [out] */ String& str)
{
    str = mString;
    return NOERROR;
}

ECode CString::IndexOf(
    /* [in] */ Char c,
    /* [in] */ Integer fromCharIndex,
    /* [out] */ Integer& result)
{
    result = mString.IndexOf(c, fromCharIndex);
    return NOERROR;
}

ECode CString::IndexOf(
    /* [in] */ const String& substr,
    /* [in] */ Integer fromCharIndex,
    /* [out] */ Integer& result)
{
    result = mString.IndexOf(substr, fromCharIndex);
    return NOERROR;
}

ECode CString::LastIndexOf(
    /* [in] */ Char c,
    /* [in] */ Integer fromCharIndex,
    /* [out] */ Integer& result)
{
    result = mString.LastIndexOf(c, fromCharIndex);
    return NOERROR;
}

ECode CString::LastIndexOf(
    /* [in] */ const String& substr,
    /* [in] */ Integer fromCharIndex,
    /* [out] */ Integer& result)
{
    result = mString.LastIndexOf(substr, fromCharIndex);
    return NOERROR;
}

ECode CString::StartsWith(
    /* [in] */ const String& prefix,
    /* [in] */ Integer fromCharIndex,
    /* [out] */ Boolean& result)
{
    result = mString.StartsWith(prefix, fromCharIndex);
    return NOERROR;
}

ECode CString::EndsWith(
    /* [in] */ const String& suffix,
    /* [out] */ Boolean& result)
{
    result = mString.EndsWith(suffix);
    return NOERROR;
}

ECode CString::Contains(
    /* [in] */ const String& substr,
    /* [out] */ Boolean& result)
{
    result = mString.Contains(substr);
    return NOERROR;
}

ECode CString::IsEmpty(
    /* [out] */ Boolean& result)
{
    result = mString.IsEmpty();
    return NOERROR;
}

ECode CString::Trim(
    /* [out] */ String& result)
{
    result = mString.Trim();
    return NOERROR;
}

ECode CString::ToLowerCase(
    /* [out] */ String& result)
{
    result = mString.ToLowerCase();
    return NOERROR;
}

ECode CString::ToUpperCase(
    /* [out] */ String& result)
{
    result = mString.ToUpperCase();
    return NOERROR;
}

ECode CString::Replace(
    /* [in] */ Char oldChar,
    /* [in] */ Char newChar,
    /* [out] */ String& result)
{
    result = mString.Replace(oldChar, newChar);
    return NOERROR;
}

ECode CString::Replace(
    /* [in] */ const String& target,
    /* [in] */ const String& replacement,
    /* [out] */ String& result)
{
    result = mString.Replace(target, replacement);
    return NOERROR;
}

/**
 * java's substring answers nothing for a place outside the text, and this is
 * the java-facing side: the checking is done here rather than in the String
 * value the C++ side uses, which clamps instead - see the note in
 * docs/ai/known-issues.md.
 */
ECode CString::Substring(
    /* [in] */ Integer beginIndex,
    /* [out] */ String& result)
{
    Integer length = mString.GetLength();
    if ((beginIndex < 0) || (beginIndex > length)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    result = mString.Substring(beginIndex);
    return NOERROR;
}

ECode CString::Substring(
    /* [in] */ Integer beginIndex,
    /* [in] */ Integer endIndex,
    /* [out] */ String& result)
{
    Integer length = mString.GetLength();
    if ((beginIndex < 0) || (beginIndex > endIndex) || (endIndex > length)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    result = mString.Substring(beginIndex, endIndex);
    return NOERROR;
}

ECode CString::EqualsIgnoreCase(
    /* [in] */ const String& other,
    /* [out] */ Boolean& result)
{
    result = mString.EqualsIgnoreCase(other);
    return NOERROR;
}

ECode CString::CompareIgnoreCase(
    /* [in] */ const String& other,
    /* [out] */ Integer& result)
{
    result = mString.CompareIgnoreCase(other);
    return NOERROR;
}

ECode CString::RegionMatches(
    /* [in] */ Integer toffset,
    /* [in] */ const String& other,
    /* [in] */ Integer ooffset,
    /* [in] */ Integer length,
    /* [out] */ Boolean& result)
{
    result = mString.RegionMatches(toffset, other, ooffset, length);
    return NOERROR;
}

ECode CString::RegionMatchesIgnoreCase(
    /* [in] */ Integer toffset,
    /* [in] */ const String& other,
    /* [in] */ Integer ooffset,
    /* [in] */ Integer length,
    /* [out] */ Boolean& result)
{
    result = mString.RegionMatchesIgnoreCase(toffset, other, ooffset, length);
    return NOERROR;
}

}  // namespace core
}  // namespace como
