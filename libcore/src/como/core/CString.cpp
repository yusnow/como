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
#include "como/core/StringUtils.h"

using como::core::StringStatic::Class;
using como::core::StringStatic::IID_Class;
using como::io::IID_ISerializable;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_5(CString, SyncObject, ICharSequence, IComparable, ISerializable, IString,
                      Class);
COMO_OBJECT_IMPL(CString);

/**
 * The UTF-16 code units of a text, which is what java's String is a sequence
 * of: a char outside the basic plane is two units there and one code point
 * here, and java's length, compareTo and hashCode are all about units.
 *
 * This is the side where those three answers have to be java's, so the units
 * are worked out here rather than asked of the String value, which counts
 * code points (see docs/ai/known-issues.md).
 */
static Array<Char> CodeUnitsOf(
    /* [in] */ const String& text)
{
    Array<Char> chars = text.GetChars();
    Integer units = 0;
    for (Integer i = 0;  i < chars.GetLength();  i++) {
        units += (chars[i] > 0xFFFF) ? 2 : 1;
    }
    if (units <= 0) {
        return Array<Char>(0);
    }

    Array<Char> out(units);

    if (out.IsNull()) {
        return out;
    }
    Integer k = 0;
    for (Integer i = 0;  i < chars.GetLength();  i++) {
        unsigned int c = (unsigned int)chars[i];
        if (c > 0xFFFF) {
            c -= 0x10000;
            out[k++] = (Char)(0xD800 + (c >> 10));
            out[k++] = (Char)(0xDC00 + (c & 0x3FF));
        }
        else {
            out[k++] = chars[i];
        }
    }
    return out;
}


ECode CString::Constructor(
    /* [in] */ const String& str)
{
    mString = str;
    return NOERROR;
}

ECode CString::Constructor(
    /* [in] */ const Array<Char>& chars)
{
    mString = String(chars);
    return NOERROR;
}

ECode CString::Constructor(
    /* [in] */ const Array<Char>& chars,
    /* [in] */ Integer start,
    /* [in] */ Integer length)
{
    // java's String(char[], int, int) is not forgiving about the range.
    if ((start < 0) || (length < 0) || (start > (chars.GetLength() - length))) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mString = String(chars, start, length);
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

    /**
     * java's compareTo is over the UTF-16 code units: the difference of the
     * first two units that differ, and the difference of the counts when one
     * is a beginning of the other. An answer that is only the sign is what
     * this used to be, over the bytes - which is the same order for text in
     * UTF-8 and a different number.
     */
    Array<Char> mine = CodeUnitsOf(mString);
    Array<Char> theirs = CodeUnitsOf(str);
    Integer least = (mine.GetLength() < theirs.GetLength())
                            ? mine.GetLength() : theirs.GetLength();
    for (Integer i = 0;  i < least;  i++) {
        if (mine[i] != theirs[i]) {
            result = (Integer)mine[i] - (Integer)theirs[i];
            return NOERROR;
        }
    }

    result = mine.GetLength() - theirs.GetLength();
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

/**
 * java's String.hashCode: h = 31 * h + unit over the UTF-16 code units, in 32
 * bits that wrap around, answering a Long that holds that int's value. The
 * arithmetic is done unsigned because a signed product that overflows is not
 * a thing the language defines, and java's answer is the one it wraps to.
 */
ECode CString::GetHashCode(
    /* [out] */ Long& hash)
{
    Array<Char> units = CodeUnitsOf(mString);

    unsigned int h = 0;
    for (Integer i = 0;  i < units.GetLength();  i++) {
        h = 31u * h + (unsigned int)units[i];
    }

    hash = (Long)(int)h;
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

ECode CString::ToCharArray(
    /* [out] */ Array<Char>& chars)
{
    chars = mString.GetChars();
    return NOERROR;
}

/*
 * The static members of java.lang.String: the ones that answer a text out of
 * something that is not a text. None of them looks at this - the coclass is
 * only where they are declared - and each of them answers java's text.
 */

ECode CString::ValueOf(
    /* [in] */ Boolean b,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(b);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ Char c,
    /* [out] */ String& str)
{
    str = String::ValueOf(c);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ const Array<Char>& data,
    /* [out] */ String& str)
{
    str = String::ValueOf(data);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ const Array<Char>& data,
    /* [in] */ Integer offset,
    /* [in] */ Integer count,
    /* [out] */ String& str)
{
    // java's valueOf(char[], int, int) checks the range before it copies.
    if ((offset < 0) || (count < 0) || (offset > (data.GetLength() - count))) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    str = String::ValueOf(data, offset, count);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ Double d,
    /* [out] */ String& str)
{
    // The text java's Double.toString writes: 1.0, 0.9, 1.0E10, Infinity, NaN.
    str = StringUtils::ToString(d);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ Float f,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(f);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ Integer i,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(i);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ Long l,
    /* [out] */ String& str)
{
    str = StringUtils::ToString(l);
    return NOERROR;
}

ECode CString::ValueOf(
    /* [in] */ IInterface* obj,
    /* [out] */ String& str)
{
    // java answers "null" for a place holding nothing, and what the object's
    // own ToString says for anything else; what it refuses is refused here as
    // well, rather than being swallowed into a text of nothing (B246). What
    // is not an object of the runtime at all still goes the old way, for it
    // has nothing to say.
    if (nullptr == obj) {
        str = "null";
        return NOERROR;
    }
    AutoPtr<IObject> asObject = IObject::Probe(obj);
    if (nullptr == asObject.Get()) {
        str = Object::ToString(obj);
        return NOERROR;
    }
    FAIL_RETURN(asObject->ToString(str));
    return NOERROR;
}

ECode CString::CopyValueOf(
    /* [in] */ const Array<Char>& data,
    /* [out] */ String& str)
{
    str = String::ValueOf(data);
    return NOERROR;
}

ECode CString::CopyValueOf(
    /* [in] */ const Array<Char>& data,
    /* [in] */ Integer offset,
    /* [in] */ Integer count,
    /* [out] */ String& str)
{
    return ValueOf(data, offset, count, str);
}

}  // namespace core
}  // namespace como
