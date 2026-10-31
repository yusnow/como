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

#include "comoshbuf.h"
#include "comotypes.h"
#include "ucase.h"
#include "util/comolog.h"

#include <cctype>
#include <climits>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <vector>

namespace como {

char* EMPTY_STRING = nullptr;

extern void Init_EMPTY_STRING()
{
    SharedBuffer* buf = SharedBuffer::Alloc(1);
    if (nullptr != buf) {
        EMPTY_STRING = (char*)buf->GetData();
        EMPTY_STRING[0] = '\0';
    }
}

extern void Uninit_EMPTY_STRING()
{
    SharedBuffer::GetBufferFromData(EMPTY_STRING)->Release();
    EMPTY_STRING = nullptr;
}

static char* GetEmptyString()
{
    SharedBuffer::GetBufferFromData(EMPTY_STRING)->AddRef();
    return EMPTY_STRING;
}

static char* AllocFromUTF8(
    /* [in] */ const char* string, size_t byteSize)
{
    if (0 == byteSize) {
        return GetEmptyString();
    }
    if (byteSize >= INT_MAX) {
        Logger::E("String", "Invalid buffer size %zu", byteSize);
        return nullptr;
    }

    SharedBuffer* buf = SharedBuffer::Alloc(byteSize + 1);
    if (nullptr == buf) {
        Logger::E("String", "Malloc string which size is %zu failed.", byteSize);
        return nullptr;
    }

    char* str = static_cast<char*>(buf->GetData());
    memcpy(str, string, byteSize);
    str[byteSize] = '\0';
    return str;
}

/**
 * How many characters the given bytes hold, counting a NUL among them: it is
 * what keeps the length of a text that has one in it, which the walk of
 * GetLength stops short of.
 */
static Integer CountCharsOf(
    /* [in] */ const char* string,
    /* [in] */ Integer byteSize)
{
    Integer count = 0;
    const char* p = string;
    const char* end = string + byteSize;
    while (p < end) {
        Integer charSize = String::UTF8SequenceLength(*p);
        if ((charSize <= 0) || ((p + charSize) > end)) {
            break;
        }
        p += charSize;
        count += 1;
    }
    return count;
}

String String::FromBytes(
    /* [in] */ const char* bytes,
    /* [in] */ Integer byteSize)
{
    if ((nullptr == bytes) || (byteSize <= 0)) {
        return String("");
    }

    String taken;
    taken.mString = AllocFromUTF8(bytes, (size_t)byteSize);
    if (taken.mString != nullptr) {
        taken.SetCharCount(CountCharsOf(taken.mString, byteSize));
    }
    return taken;
}

String::String(
    /* [in] */ const char* string)
    : mString(nullptr)
    , mCharCount(0)
{
    if (string != nullptr) {
        mString = AllocFromUTF8(string, strlen(string));
    }
}

String::String(
    /* [in] */ const char* string,
    /* [in] */ Integer byteSize)
    : mString(nullptr)
    , mCharCount(0)
{
    if (string != nullptr) {
        /**
         * The bytes to take are handed over as a pointer and a count, and they
         * need not end with a null: callers do pass buffers that are exactly
         * byteSize bytes long. strlen() of such a buffer reads past its end,
         * so look for the null no further than byteSize.
         */
        if (byteSize >= 0) {
            const char* nul = static_cast<const char*>(memchr(string, '\0', byteSize));
            mString = AllocFromUTF8(string, (nullptr == nul) ? byteSize : nul - string);
        }
        else {
            mString = AllocFromUTF8(string, strlen(string));
        }
    }
}

String::String(
    /* [in] */ const std::string& string,
    /* [in] */ Integer byteSize)
    : mString(nullptr)
    , mCharCount(0)
{
    /**
     * The way in for a text that holds a U+0000: the one above takes a C
     * string, and a C string stops at the first NUL, so a caller holding
     * bytes of its own that happen to have one in them could not get them
     * in through it. Here the bytes are taken as they are - NULs included -
     * and the count of characters is kept with them, so that GetLength
     * answers for all of them.
     *
     * byteSize is how many bytes to take; a negative one, or one past the
     * end of the string, means every byte of it.
     */
    Integer size = (Integer)string.size();
    if ((byteSize >= 0) && (byteSize < size)) {
        size = byteSize;
    }

    if (size > 0) {
        mString = AllocFromUTF8(string.data(), size);
        if (mString != nullptr) {
            SetCharCount(CountCharsOf(mString, size));
        }
    }
}


String::String(
    /* [in] */ const String& other)
{
    /**
     * Both halves are read out of the right-hand side once, into locals, and
     * the count is taken on what was read: the right-hand side can be a
     * variable another thread is overwriting at this very moment, and a
     * second read of it takes the count up on one buffer while the pointer
     * of another is kept - which is that other buffer let go of while this
     * side still points at it.
     */
    char* incoming = other.mString;
    Integer incomingCount = other.mCharCount;
    mString = incoming;
    mCharCount = incomingCount;
    if (incoming != nullptr) {
        SharedBuffer::GetBufferFromData(incoming)->AddRef();
    }
}

String::String(
    /* [in] */ String&& other)
{
    mString = other.mString;
    mCharCount = other.mCharCount;
    other.mString = nullptr;
    other.mCharCount = 0;
}

String::String(
    /* [in] */ const Array<Char>& charArray,
    /* [in] */ Integer start)
    : mString(nullptr)
    , mCharCount(0)
{
    ECode ec = WriteCharArray(charArray, start, charArray.GetLength());
    if (FAILED(ec)) {
        Logger::E("String", "String failed: 0x%X", ec);
    }
}

String::String(
    /* [in] */ const Array<Char>& charArray,
    /* [in] */ Integer start,
    /* [in] */ Integer length)
    : mString(nullptr)
    , mCharCount(0)
{
    ECode ec = WriteCharArray(charArray, start, length);
    if (FAILED(ec)) {
        Logger::E("String", "String failed: 0x%X", ec);
    }
}

String::String(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer start,
    /* [in] */ Integer length)
    : mString(nullptr)
    , mCharCount(0)
{
    /**
     * start and length describe the range of bytes to take, and the range has
     * to lie within the array. Note that a range that reaches the end of the
     * array - `start + length == bytes.GetLength()` - is as valid as any: a
     * caller asking for every byte of the array used to be given an empty
     * String instead.
     */
    if ((start >= 0) && (length > 0) && (start + length <= bytes.GetLength())) {
        mString = AllocFromUTF8(reinterpret_cast<char*>(bytes.GetPayload()) + start, length);
    }
}

String::~String()
{
    if (mString != nullptr) {
        SharedBuffer::GetBufferFromData(mString)->Release();
        mString = nullptr;
        mCharCount = 0;
    }
}

Integer String::GetLength() const
{
    if (IsEmpty()) {
        return 0;
    }
    if (IsCounted()) {
        return GetCharCount();
    }

    Integer charCount = 0;
    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        byteSize = UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }
        p += byteSize;
        charCount++;
    }

    SetCharCount(charCount);
    return charCount;
}

Integer String::GetUTF16Length(
    /* [in] */ Integer start) const
{
    if (IsEmpty()) {
        return 0;
    }

    Integer utf16Count = 0, charCount = 0;
    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((byteSize == 0) || (p + byteSize > end)) {
            break;
        }

        p += byteSize;
        if (charCount >= start) {
            utf16Count++;
            if (unicode > 0xFFFF) {
                utf16Count++;   // this will be a surrogate pair in utf16
            }
        }
        charCount++;
    }
    return utf16Count;
}

Integer String::GetByteLength() const
{
    if (nullptr == mString) {
        return 0;
    }

    // The length is what says whether there is anything there: a text that
    // begins with a NUL is a text of one U+0000, not nothing.
    return (Integer)SharedBuffer::GetBufferFromData(mString)->GetSize() - 1;
}

Long String::GetHashCode() const
{
    // BKDR Hash Function
    /**
     * The hash is meant to wrap around, the way it does in Java, and wrapping
     * a signed integer is not defined in C++: compute it unsigned.
     */
    unsigned long long seed = 31; // 31 131 1313 13131 131313 etc..
    unsigned long long hash = 0;

    const char* string = mString;
    const char* end = (nullptr == string) ? nullptr : string + GetByteLength();
    while ((nullptr != string) && (string < end)) {
        hash = hash * seed + (unsigned long long)(*string);
        ++string;
    }
    return (Long)hash;
}

Char String::GetChar(
    /* [in] */ Integer index) const
{
    if (IsEmpty() || (index < 0)) {
        return INVALID_CHAR;
    }

    // One byte to a character, so the character asked for is the byte at that
    // offset. Without this the offset is walked to from the beginning, and a
    // loop that reads every character of a long string takes time quadratic
    // in its length: a hundred thousand digits is a minute and a half.
    if (IsAllAscii()) {
        if (index >= GetByteLength()) {
            return INVALID_CHAR;
        }
        return (Char)(Byte)mString[index];
    }

    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }
        if (index == 0) {
            return unicode;
        }
        p += byteSize;
        index -= 1;
    }

    return INVALID_CHAR;
}

Array<Char> String::GetChars(
    /* [in] */ Integer start) const
{
    Integer charCount = GetLength();
    if (start >= charCount) {
        return Array<Char>();
    }

    Array<Char> charArray(charCount - start);

    Integer byteSize, i = 0;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((byteSize == 0) || (p + byteSize > end)) {
            break;
        }
        if (i >= start) {
            charArray[i - start] = unicode;
        }
        p += byteSize;
        i++;
    }

    return charArray;
}

ECode String::GetChars(
    /* [in] */ Integer srcBegin,
    /* [in] */ Integer srcEnd,
    /* [out] */ Array<Char>& dst,
    /* [in] */ Integer dstBegin) const
{
    if ((srcBegin < 0) || (srcEnd > GetLength()) ||
                        (srcEnd < srcBegin) || dst.IsNull() || (dstBegin < 0) ||
                        dstBegin > dst.GetLength() ||
                        (srcEnd - srcBegin > dst.GetLength() - dstBegin)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer byteSize, i = 0;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }
        if ((i >= srcBegin) && (i < srcEnd)) {
            dst[dstBegin + i - srcBegin] = unicode;
            if (i == (srcEnd - 1)) {
                break;
            }
        }
        p += byteSize;
        i++;
    }
    return NOERROR;
}

Array<Short> String::GetUTF16Chars(
    /* [in] */ Integer start) const
{
    Integer utf16Count = GetUTF16Length(start);
    if (start >= utf16Count) {
        return Array<Short>();
    }

    Array<Short> utf16Array(utf16Count);

    Integer byteSize, count = 0, i = 0;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }

        if (count >= start) {
            if (unicode <= 0xFFFF) {
                utf16Array[i++] = unicode;
            }
            else {
                // Multiple UTF16 characters with surrogates
                unicode =  unicode - 0x10000;
                utf16Array[i++] = (Short)((unicode >> 10) + 0xD800U);
                utf16Array[i++] = (Short)((unicode & 0x3FF) + 0xDC00U);
            }
        }
        p += byteSize;
        count++;
    }

    return utf16Array;
}

ECode String::GetUTF16Chars(
    /* [in] */ Integer srcBegin,
    /* [in] */ Integer srcEnd,
    /* [out] */ Array<Short>& dst,
    /* [in] */ Integer dstBegin) const
{
    if ((srcBegin < 0) || (srcEnd > GetLength()) ||
                        (srcEnd < srcBegin) || dst.IsNull() || (dstBegin < 0) ||
                        (dstBegin > dst.GetLength()) ||
                        ((srcEnd - srcBegin) > (dst.GetLength() - dstBegin))) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // dstBegin is where in dst the characters are asked to go
    Integer byteSize, count = 0, i = dstBegin;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }

        if ((count >= srcBegin) && (count < srcEnd)) {
            if (unicode <= 0xFFFF) {
                dst[i++] = unicode;
            }
            else {
                // Multiple UTF16 characters with surrogates
                unicode =  unicode - 0x10000;
                dst[i++] = (Short)((unicode >> 10) + 0xD800U);
                dst[i++] = (Short)((unicode & 0x3FF) + 0xDC00U);
            }
            if (count == (srcEnd - 1)) {
                break;
            }
        }
        p += byteSize;
        count++;
    }
    return NOERROR;
}

Integer String::Compare(
    /* [in] */ const char* string) const
{
    if (mString == string) {
        return 0;
    }
    if (nullptr == mString) {
        return -1;
    }
    if (nullptr == string) {
        return 1;
    }
    /**
     * The comparison is over the bytes this text holds, and they may have a NUL
     * among them: strcmp would stop at the first one. The other side is a C
     * string, so its length is its strlen.
     */
    Integer mine = GetByteLength();
    Integer theirs = (Integer)strlen(string);
    Integer least = (mine < theirs) ? mine : theirs;
    if (least > 0) {
        Integer order = memcmp(mString, string, (size_t)least);
        if (order != 0) {
            return order;
        }
    }

    if (mine == theirs) {
        return 0;
    }
    return (mine < theirs) ? -1 : 1;
}

Integer String::CompareIgnoreCase(
    /* [in] */ const char* string) const
{
    if (mString == string) {
        return 0;
    }
    if (nullptr == mString) {
        return -1;
    }
    if (nullptr == string) {
        return 1;
    }
    // As above: the bytes are walked here rather than given to strcasecmp,
    // which stops at a NUL.
    Integer mine = GetByteLength();
    Integer theirs = (Integer)strlen(string);
    Integer least = (mine < theirs) ? mine : theirs;
    for (Integer i = 0;  i < least;  i++) {
        Integer a = tolower((unsigned char)mString[i]);
        Integer b = tolower((unsigned char)string[i]);
        if (a != b) {
            return a - b;
        }
    }

    if (mine == theirs) {
        return 0;
    }
    return (mine < theirs) ? -1 : 1;
}

Boolean String::RegionMatches(
    /* [in] */ Integer toffset,
    /* [in] */ const String& other,
    /* [in] */ Integer ooffset,
    /* [in] */ Integer len) const
{
    Integer to = toffset;
    Integer po = ooffset;
    if ((ooffset < 0) || (toffset < 0)
                                    || (toffset > GetLength() - len)
                                    || (ooffset > other.GetLength() - len)) {
        return false;
    }

    Integer tsize, osize;
    const char* tstr = mString + ToByteIndex(toffset);
    // the byte offset in `other` is one of its own, of this string it is not
    const char* ostr = other.mString + other.ToByteIndex(ooffset);
    while (len-- > 0) {
        Char tc = GetCharInternal(tstr, &tsize);
        Char oc = GetCharInternal(ostr, &osize);
        if (tsize != osize || tc != oc) {
            return false;
        }
        tstr += tsize;
        ostr += osize;
    }
    return true;
}

Boolean String::RegionMatchesIgnoreCase(
    /* [in] */ Integer toffset,
    /* [in] */ const String& other,
    /* [in] */ Integer ooffset,
    /* [in] */ Integer len) const
{
    Integer to = toffset;
    Integer po = ooffset;
    if ((ooffset < 0) || (toffset < 0)
                                    || (toffset > GetLength() - len)
                                    || (ooffset > other.GetLength() - len)) {
        return false;
    }
    Integer tsize, osize;
    const char* tstr = mString + ToByteIndex(toffset);
    // the byte offset in `other` is one of its own, of this string it is not
    const char* ostr = other.mString + other.ToByteIndex(ooffset);
    while (len-- > 0) {
        Char tc = GetCharInternal(tstr, &tsize);
        Char oc = GetCharInternal(ostr, &osize);
        if (tsize != osize || (u_toupper(tc) != u_toupper(oc) &&
                                            u_tolower(tc) != u_tolower(oc))) {
            return false;
        }
        tstr += tsize;
        ostr += osize;
    }
    return true;
}

String String::Substring(
    /* [in] */ Integer charStart,
    /* [in] */ Integer charEnd) const
{
    if (nullptr == mString) {
        return String();
    }
    if ((charStart < 0) || (charEnd < 0) ||
                          (charStart > charEnd) || (charStart >= GetLength())) {
        return String("");
    }

    Integer charCount = 0;
    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    const char* p1 = p;
    // Where the text ends if the end index is never reached, which is what
    // an end index past the last character means.
    const char* p2 = mString + GetByteLength();
    while (p < end) {
        byteSize = UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }

        if (charCount == charStart) {
            p1 = p;
        }
        // The end index is where the piece stops, and the character there
        // is not one of the ones that are taken: Substring(2, 4) is two
        // characters, not three. Stopping where a character starts is also
        // what keeps a character of more than one byte whole. An end index
        // past the last character is not a character that is there, and
        // asking for it stops the piece at the end of the text.
        if (charCount == charEnd) {
            p2 = p;
            break;
        }
        p += byteSize;
        charCount++;
    }

    return FromBytes(p1, (Integer)(p2 - p1));
}

Integer String::IndexOf(
    /* [in] */ Char c,
    /* [in] */ Integer fromCharIndex) const
{
    if (IsEmpty()) {
        return -1;
    }
    if (fromCharIndex < 0) {
        // java reads a place before the start as the start of the text.
        fromCharIndex = 0;
    }

    Integer byteSize, i = 0;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        Char unicode = GetCharInternal(p, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }

        if (i >= fromCharIndex) {
            if (c == unicode) {
                return i;
            }
        }
        p += byteSize;
        i++;
    }
    return -1;
}

Integer String::IndexOf(
    /* [in] */ const char* string,
    /* [in] */ Integer fromCharIndex) const
{
    return IndexOfInternal(
            string, (nullptr == string) ? 0 : (Integer)strlen(string),
            fromCharIndex);
}

Integer String::IndexOfInternal(
    /* [in] */ const char* string,
    /* [in] */ Integer needleSize,
    /* [in] */ Integer fromCharIndex) const
{
    if ((nullptr == string) || (needleSize < 0)) {
        return -1;
    }
    if (fromCharIndex < 0) {
        fromCharIndex = 0;
    }
    if (0 == needleSize) {
        /**
         * A needle of nothing is at every place, so java answers the place
         * asked for, or the end of the text when the place is past it:
         * "abcabc".indexOf("", 9) is 6, and "".indexOf("") is 0.
         */
        Integer length = GetLength();
        return (fromCharIndex < length) ? fromCharIndex : length;
    }
    if (IsEmpty()) {
        return -1;
    }

    /**
     * The text this one holds may have a NUL among its bytes, and strstr would
     * stop there: the needle is looked for by the bytes instead, and how many
     * bytes it is comes from the caller - a text of its own counts them, a C
     * string has its strlen. What is answered is the index of the character
     * the match starts at.
     */
    Integer i = 0;
    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();

    // first to the character fromCharIndex starts at
    while ((p < end) && (i < fromCharIndex)) {
        byteSize = UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return -1;
        }
        p += byteSize;
        i++;
    }

    for (const char* q = p;  (q + needleSize) <= end;  q++) {
        if (0 != memcmp(q, string, (size_t)needleSize)) {
            continue;
        }

        Integer index = i;
        const char* at = p;
        while (at < q) {
            byteSize = UTF8SequenceLength(*at);
            if ((0 == byteSize) || (at + byteSize > q)) {
                break;
            }
            at += byteSize;
            index++;
        }
        return index;
    }

    return -1;
}

Integer String::LastIndexOf(
    /* [in] */ Char c) const
{
    Integer byteSize = GetByteSize(c);
    char buf[5];
    WriteUTF8Bytes(buf, c, byteSize);
    buf[byteSize] = '\0';
    return LastIndexOf(buf);
}

Integer String::LastIndexOf(
    /* [in] */ Char c,
    /* [in] */ Integer fromCharIndex) const
{
    Integer byteSize = GetByteSize(c);
    char buf[5];
    WriteUTF8Bytes(buf, c, byteSize);
    buf[byteSize] = '\0';
    return LastIndexOf(buf, fromCharIndex);
}

Integer String::LastIndexOf(
    /* [in] */ const char* string) const
{
    if (string == nullptr) {
        return -1;
    }
    if (string[0] == '\0') {
        // The last place a needle of nothing is at is the end of the text.
        return GetLength();
    }

    Integer byteIndex = LastByteIndexOfInternal(
            string, (Integer)strlen(string), GetByteLength() - 1);
    return ToCharIndex(byteIndex);
}

Integer String::LastIndexOf(
    /* [in] */ const char* string,
    /* [in] */ Integer fromCharIndex) const
{
    return LastIndexOfInternal(
            string, (nullptr == string) ? 0 : (Integer)strlen(string),
            fromCharIndex);
}

Integer String::LastIndexOfInternal(
    /* [in] */ const char* string,
    /* [in] */ Integer needleSize,
    /* [in] */ Integer fromCharIndex) const
{
    if ((nullptr == string) || (needleSize < 0)) {
        return -1;
    }
    if (fromCharIndex < 0) {
        // There is nothing before the start of the text to search back from.
        return -1;
    }

    Integer charIndex = fromCharIndex;
    if (0 == needleSize) {
        /**
         * A needle of nothing is at the place asked for, or at the end of the
         * text when the place is past it: "abcabc".lastIndexOf("", 9) is 6.
         */
        Integer length = GetLength();
        return (charIndex < length) ? charIndex : length;
    }
    if (nullptr == mString) {
        return -1;
    }
    if (charIndex >= GetLength()) {
        // a search that starts past the end of the text starts at its end
        charIndex = GetLength() - 1;
    }

    Integer charByteSize;
    Integer fromByteIndex = ToByteIndex(charIndex, &charByteSize);
    if (fromByteIndex < 0) {
        return -1;
    }

    // The text is matched backwards from `fromByteIndex`: it is the greatest
    // index of the first byte of the text, so that the text found is the one
    // that starts at or before `fromCharIndex`.
    Integer byteIndex = LastByteIndexOfInternal(
                            string, needleSize, fromByteIndex);
    return ToCharIndex(byteIndex);
}

Boolean String::EndsWith(
    /* [in] */ const String& prefix) const
{
    Integer prefixLength = prefix.GetLength();
    if (0 == prefixLength) {
        // Every text ends with nothing at all.
        return true;
    }

    Integer fromCharIndex = GetLength() - prefixLength;
    if (fromCharIndex < 0) {
        // Longer than the text cannot be the end of it. What used to happen
        // is that the index before the start was compared with the -1 that
        // a search that finds nothing also gives, and the two agreed - so
        // a text was said to end with something longer than itself whenever
        // that something was one character longer.
        return false;
    }
    return IndexOf(prefix, fromCharIndex) == fromCharIndex;
}

String& String::operator=(
    /* [in] */ const String& other)
{
    /**
     * The same one read, and this is where it matters most: the count used
     * to be taken on one reading of the right-hand side and the pointer kept
     * from another, so a swap in between left this side pointing at a buffer
     * whose count nobody had raised. Both halves come from this one read.
     */
    char* incoming = other.mString;
    Integer incomingCount = other.mCharCount;

    if (mString == incoming) {
        return *this;
    }

    if (incoming != nullptr) {
        SharedBuffer::GetBufferFromData(incoming)->AddRef();
    }

    if (mString != nullptr) {
        SharedBuffer::GetBufferFromData(mString)->Release();
    }
    mString = incoming;
    mCharCount = incomingCount;
    return *this;
}

String& String::operator=(
    /* [in] */ String&& other)
{
    if (mString != nullptr) {
        SharedBuffer::GetBufferFromData(mString)->Release();
    }

    /** The same one read, for the same reason: see the copy assignment. */
    char* incoming = other.mString;
    Integer incomingCount = other.mCharCount;
    other.mString = nullptr;
    mString = incoming;
    mCharCount = incomingCount;
    return *this;
}

/*
 * Does `s` point into the buffer `owned` owns (whose bytes run for
 * `ownedByteLength`)?
 *
 * `str += str.string()` and `str = str.string()` hand us our own bytes as the
 * source. Both operators release or move that buffer before they read it, so
 * they have to be told the source is not somebody else's.
 */
static Boolean PointsIntoOwnBuffer(
    /* [in] */ const char* owned,
    /* [in] */ Integer ownedByteLength,
    /* [in] */ const char* s)
{
    if ((nullptr == owned) || (nullptr == s)) {
        return false;
    }

    uintptr_t begin = reinterpret_cast<uintptr_t>(owned);
    uintptr_t end = begin + static_cast<uintptr_t>(ownedByteLength);
    uintptr_t p = reinterpret_cast<uintptr_t>(s);

    return (p >= begin) && (p <= end);
}

String& String::operator=(
    /* [in] */ const char* string)
{
    if (PointsIntoOwnBuffer(mString, GetByteLength(), string)) {
        // `string` is our own bytes (`str = str.string()`). Copy them out
        // first: the Release() below would free the buffer we are about to
        // read.
        String value(string);
        return operator=(value);
    }

    if (mString != nullptr) {
        SharedBuffer::GetBufferFromData(mString)->Release();
    }

    if (string != nullptr) {
        mString = AllocFromUTF8(string, strlen(string));
    }
    else {
        mString = nullptr;
    }

    mCharCount = 0;
    return *this;
}

String& String::operator+=(
    /* [in] */ const String& other)
{
    if (other.IsEmpty()) {
        return *this;
    }

    // If the current String is nullptr, `+=` is equivalent to `=`
    if (nullptr == mString) {
        if (other.mString != nullptr) {
            SharedBuffer::GetBufferFromData(other.mString)->AddRef();
            mString = other.mString;
            mCharCount = other.mCharCount;
            return *this;
        }
    }

    Integer origByteSize = GetByteLength();
    /*
     * `other` may be *this (`str += str`). LockBuffer() below resizes the
     * buffer and may move it, so the number of bytes to append has to be asked
     * BEFORE that: asking afterwards answers the length of the buffer we just
     * grew, which is origByteSize + otherByteSize, and we would copy twice as
     * much as we own.
     */
    const Integer otherByteSize = other.GetByteLength();
    Integer newByteSize = origByteSize + otherByteSize;
    char* buf = LockBuffer(newByteSize);
    if (nullptr == buf) {
        return *this;
    }

    /*
     * other.string() is asked AFTER LockBuffer() on purpose: when `other` is
     * *this it now points at the (possibly moved) buffer, which is exactly the
     * bytes we mean to append.
     */
    memcpy(buf + origByteSize, other.string(), otherByteSize);
    buf[newByteSize] = '\0';
    UnlockBuffer(newByteSize);
    ClearCounted();
    return *this;
}

String& String::operator+=(
    /* [in] */ const char* string)
{
    if ((nullptr == string) || (string[0] == '\0')) {
        return *this;
    }

    // If the current String is nullptr, `+=` is equivalent to `=`
    if (nullptr == mString) {
        mString = AllocFromUTF8(string, strlen(string));
        mCharCount = 0;
        return *this;
    }

    if (PointsIntoOwnBuffer(mString, GetByteLength(), string)) {
        // LockBuffer() below may move or free the buffer `string` points into.
        String appendee(string);
        return operator+=(appendee);
    }

    Integer origByteSize = GetByteLength();
    Integer stringByteSize = strlen(string);
    Integer newByteSize = origByteSize + stringByteSize;
    char* buf = LockBuffer(newByteSize);
    if (nullptr == buf) {
        return *this;
    }

    memcpy(buf + origByteSize, string, stringByteSize);
    buf[newByteSize] = '\0';
    UnlockBuffer(newByteSize);
    ClearCounted();
    return *this;
}

/*
 * The code points whose case is not the mapping of one char to one char.
 *
 * java's String.toUpperCase is not Character.toUpperCase over the chars of the
 * text: a hundred or so code points answer something else, most of them two or
 * three chars ("\u00df" answers "SS"), one of them answers fewer, and one of
 * them - the Greek capital sigma - answers differently depending on the word it
 * stands in. The rows below are the ones where java's answer for a text of that
 * one code point differs from the simple mapping; they come from
 * test/libcore/probes/core/string/SC145.java, which asks every code point and
 * prints only the ones that differ.
 *
 * A side that is nullptr is the side where the simple mapping is the answer.
 */
struct ASpecialCasing {
    Char mCodePoint;
    const char* mUpper;     // the UTF-8 bytes of java's upper case
    const char* mLower;     // the UTF-8 bytes of java's lower case
};

static const ASpecialCasing THE_SPECIAL_CASING[] = {
    { 0x00DF, "\x53\x53"                  , nullptr },
    { 0x0130, nullptr                     , "\x69\xcc\x87" },
    { 0x0149, "\xca\xbc\x4e"              , nullptr },
    { 0x01F0, "\x4a\xcc\x8c"              , nullptr },
    { 0x0390, "\xce\x99\xcc\x88\xcc\x81"  , nullptr },
    { 0x03B0, "\xce\xa5\xcc\x88\xcc\x81"  , nullptr },
    { 0x0587, "\xd4\xb5\xd5\x92"          , nullptr },
    { 0x1E96, "\x48\xcc\xb1"              , nullptr },
    { 0x1E97, "\x54\xcc\x88"              , nullptr },
    { 0x1E98, "\x57\xcc\x8a"              , nullptr },
    { 0x1E99, "\x59\xcc\x8a"              , nullptr },
    { 0x1E9A, "\x41\xca\xbe"              , nullptr },
    { 0x1F50, "\xce\xa5\xcc\x93"          , nullptr },
    { 0x1F52, "\xce\xa5\xcc\x93\xcc\x80"  , nullptr },
    { 0x1F54, "\xce\xa5\xcc\x93\xcc\x81"  , nullptr },
    { 0x1F56, "\xce\xa5\xcc\x93\xcd\x82"  , nullptr },
    { 0x1F80, "\xe1\xbc\x88\xce\x99"      , nullptr },
    { 0x1F81, "\xe1\xbc\x89\xce\x99"      , nullptr },
    { 0x1F82, "\xe1\xbc\x8a\xce\x99"      , nullptr },
    { 0x1F83, "\xe1\xbc\x8b\xce\x99"      , nullptr },
    { 0x1F84, "\xe1\xbc\x8c\xce\x99"      , nullptr },
    { 0x1F85, "\xe1\xbc\x8d\xce\x99"      , nullptr },
    { 0x1F86, "\xe1\xbc\x8e\xce\x99"      , nullptr },
    { 0x1F87, "\xe1\xbc\x8f\xce\x99"      , nullptr },
    { 0x1F88, "\xe1\xbc\x88\xce\x99"      , nullptr },
    { 0x1F89, "\xe1\xbc\x89\xce\x99"      , nullptr },
    { 0x1F8A, "\xe1\xbc\x8a\xce\x99"      , nullptr },
    { 0x1F8B, "\xe1\xbc\x8b\xce\x99"      , nullptr },
    { 0x1F8C, "\xe1\xbc\x8c\xce\x99"      , nullptr },
    { 0x1F8D, "\xe1\xbc\x8d\xce\x99"      , nullptr },
    { 0x1F8E, "\xe1\xbc\x8e\xce\x99"      , nullptr },
    { 0x1F8F, "\xe1\xbc\x8f\xce\x99"      , nullptr },
    { 0x1F90, "\xe1\xbc\xa8\xce\x99"      , nullptr },
    { 0x1F91, "\xe1\xbc\xa9\xce\x99"      , nullptr },
    { 0x1F92, "\xe1\xbc\xaa\xce\x99"      , nullptr },
    { 0x1F93, "\xe1\xbc\xab\xce\x99"      , nullptr },
    { 0x1F94, "\xe1\xbc\xac\xce\x99"      , nullptr },
    { 0x1F95, "\xe1\xbc\xad\xce\x99"      , nullptr },
    { 0x1F96, "\xe1\xbc\xae\xce\x99"      , nullptr },
    { 0x1F97, "\xe1\xbc\xaf\xce\x99"      , nullptr },
    { 0x1F98, "\xe1\xbc\xa8\xce\x99"      , nullptr },
    { 0x1F99, "\xe1\xbc\xa9\xce\x99"      , nullptr },
    { 0x1F9A, "\xe1\xbc\xaa\xce\x99"      , nullptr },
    { 0x1F9B, "\xe1\xbc\xab\xce\x99"      , nullptr },
    { 0x1F9C, "\xe1\xbc\xac\xce\x99"      , nullptr },
    { 0x1F9D, "\xe1\xbc\xad\xce\x99"      , nullptr },
    { 0x1F9E, "\xe1\xbc\xae\xce\x99"      , nullptr },
    { 0x1F9F, "\xe1\xbc\xaf\xce\x99"      , nullptr },
    { 0x1FA0, "\xe1\xbd\xa8\xce\x99"      , nullptr },
    { 0x1FA1, "\xe1\xbd\xa9\xce\x99"      , nullptr },
    { 0x1FA2, "\xe1\xbd\xaa\xce\x99"      , nullptr },
    { 0x1FA3, "\xe1\xbd\xab\xce\x99"      , nullptr },
    { 0x1FA4, "\xe1\xbd\xac\xce\x99"      , nullptr },
    { 0x1FA5, "\xe1\xbd\xad\xce\x99"      , nullptr },
    { 0x1FA6, "\xe1\xbd\xae\xce\x99"      , nullptr },
    { 0x1FA7, "\xe1\xbd\xaf\xce\x99"      , nullptr },
    { 0x1FA8, "\xe1\xbd\xa8\xce\x99"      , nullptr },
    { 0x1FA9, "\xe1\xbd\xa9\xce\x99"      , nullptr },
    { 0x1FAA, "\xe1\xbd\xaa\xce\x99"      , nullptr },
    { 0x1FAB, "\xe1\xbd\xab\xce\x99"      , nullptr },
    { 0x1FAC, "\xe1\xbd\xac\xce\x99"      , nullptr },
    { 0x1FAD, "\xe1\xbd\xad\xce\x99"      , nullptr },
    { 0x1FAE, "\xe1\xbd\xae\xce\x99"      , nullptr },
    { 0x1FAF, "\xe1\xbd\xaf\xce\x99"      , nullptr },
    { 0x1FB2, "\xe1\xbe\xba\xce\x99"      , nullptr },
    { 0x1FB3, "\xce\x91\xce\x99"          , nullptr },
    { 0x1FB4, "\xce\x86\xce\x99"          , nullptr },
    { 0x1FB6, "\xce\x91\xcd\x82"          , nullptr },
    { 0x1FB7, "\xce\x91\xcd\x82\xce\x99"  , nullptr },
    { 0x1FBC, "\xce\x91\xce\x99"          , nullptr },
    { 0x1FC2, "\xe1\xbf\x8a\xce\x99"      , nullptr },
    { 0x1FC3, "\xce\x97\xce\x99"          , nullptr },
    { 0x1FC4, "\xce\x89\xce\x99"          , nullptr },
    { 0x1FC6, "\xce\x97\xcd\x82"          , nullptr },
    { 0x1FC7, "\xce\x97\xcd\x82\xce\x99"  , nullptr },
    { 0x1FCC, "\xce\x97\xce\x99"          , nullptr },
    { 0x1FD2, "\xce\x99\xcc\x88\xcc\x80"  , nullptr },
    { 0x1FD3, "\xce\x99\xcc\x88\xcc\x81"  , nullptr },
    { 0x1FD6, "\xce\x99\xcd\x82"          , nullptr },
    { 0x1FD7, "\xce\x99\xcc\x88\xcd\x82"  , nullptr },
    { 0x1FE2, "\xce\xa5\xcc\x88\xcc\x80"  , nullptr },
    { 0x1FE3, "\xce\xa5\xcc\x88\xcc\x81"  , nullptr },
    { 0x1FE4, "\xce\xa1\xcc\x93"          , nullptr },
    { 0x1FE6, "\xce\xa5\xcd\x82"          , nullptr },
    { 0x1FE7, "\xce\xa5\xcc\x88\xcd\x82"  , nullptr },
    { 0x1FF2, "\xe1\xbf\xba\xce\x99"      , nullptr },
    { 0x1FF3, "\xce\xa9\xce\x99"          , nullptr },
    { 0x1FF4, "\xce\x8f\xce\x99"          , nullptr },
    { 0x1FF6, "\xce\xa9\xcd\x82"          , nullptr },
    { 0x1FF7, "\xce\xa9\xcd\x82\xce\x99"  , nullptr },
    { 0x1FFC, "\xce\xa9\xce\x99"          , nullptr },
    { 0xFB00, "\x46\x46"                  , nullptr },
    { 0xFB01, "\x46\x49"                  , nullptr },
    { 0xFB02, "\x46\x4c"                  , nullptr },
    { 0xFB03, "\x46\x46\x49"              , nullptr },
    { 0xFB04, "\x46\x46\x4c"              , nullptr },
    { 0xFB05, "\x53\x54"                  , nullptr },
    { 0xFB06, "\x53\x54"                  , nullptr },
    { 0xFB13, "\xd5\x84\xd5\x86"          , nullptr },
    { 0xFB14, "\xd5\x84\xd4\xb5"          , nullptr },
    { 0xFB15, "\xd5\x84\xd4\xbb"          , nullptr },
    { 0xFB16, "\xd5\x8e\xd5\x86"          , nullptr },
    { 0xFB17, "\xd5\x84\xd4\xbd"          , nullptr },
};

#define HOW_MANY_SPECIAL_CASING \
    ((Integer)(sizeof(THE_SPECIAL_CASING) / sizeof(THE_SPECIAL_CASING[0])))

/** The row for a code point, or nullptr when its case is the simple mapping. */
static const ASpecialCasing* FindSpecialCasing(
    /* [in] */ Char c)
{
    Integer low = 0;
    Integer high = HOW_MANY_SPECIAL_CASING - 1;
    while (low <= high) {
        Integer mid = (low + high) / 2;
        if (THE_SPECIAL_CASING[mid].mCodePoint == c) {
            return &THE_SPECIAL_CASING[mid];
        }
        if (THE_SPECIAL_CASING[mid].mCodePoint < c) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }
    return nullptr;
}

/**
 * Whether a char is one whose case takes part in the case of the word: the
 * chars a final sigma is decided by.
 */
static Boolean IsCased(
    /* [in] */ Char c)
{
    return (u_tolower(c) != c) || (u_toupper(c) != c);
}

/**
 * Whether a char is one a word is looked through when its case is decided: a
 * combining mark, an apostrophe and the like (the case-ignorable chars of the
 * Unicode data). The list here is the part of them a word is likely to hold;
 * the whole of the derived property is not carried by this side.
 */
static Boolean IsCaseIgnorable(
    /* [in] */ Char c)
{
    if ((c == 0x0027) || (c == 0x2019) || (c == 0x00B7) || (c == 0x00AD) ||
            (c == 0x05F4) || (c == 0x2027) || (c == 0x003A)) {
        return true;
    }
    // the combining diacritical marks
    return (c >= 0x0300) && (c <= 0x036F);
}

/**
 * Whether the Greek capital sigma at this place is the final form: there is a
 * cased char before it (looking through the ignorable ones) and none after it,
 * which is SpecialCasing's Final_Sigma rule.
 */
static Boolean IsFinalSigma(
    /* [in] */ const Array<Char>& chars,
    /* [in] */ Integer index)
{
    Integer i = index - 1;
    while ((i >= 0) && IsCaseIgnorable(chars[i])) {
        i--;
    }
    if ((i < 0) || !IsCased(chars[i])) {
        return false;
    }

    i = index + 1;
    while ((i < chars.GetLength()) && IsCaseIgnorable(chars[i])) {
        i++;
    }
    return (i >= chars.GetLength()) || !IsCased(chars[i]);
}

/** One char of the answer, appended to a text that is being built. */
/**
 * One char of the answer, appended to a text that is being built.
 *
 * The bytes are handed over with their count, not as a C string: a char
 * whose code is nothing is one byte of nothing, and a C string of one
 * byte of nothing is no bytes at all - which is how a text holding a NUL
 * lost it.
 */
String String::ToLowerCase() const
{
    // Nothing to make lower in a string that is not there.
    if (IsEmpty()) {
        return *this;
    }

    // The answer is put together in one buffer and made into a String once:
    // appending one char at a time makes a String per char, which on a long
    // text costs more than everything else in this function put together (a
    // 720000 char text took two minutes under a sanitizer).
    Array<Char> chars = GetChars();
    std::vector<Char> out;
    out.reserve((size_t)chars.GetLength());
    Boolean changed = false;
    for (Integer i = 0;  i < chars.GetLength();  i++) {
        Char c = chars[i];
        Char mapped = u_tolower(c);

        const ASpecialCasing* special = FindSpecialCasing(c);
        if ((nullptr != special) && (nullptr != special->mLower)) {
            // A case that is not one char to one char: the answer is the text
            // the table holds, not a mapped char.
            String text(special->mLower);
            Array<Char> held = text.GetChars();
            for (Integer k = 0;  k < held.GetLength();  k++) {
                out.push_back(held[k]);
            }
            changed = true;
            continue;
        }

        if (c == 0x03A3) {
            // The capital sigma is a final form at the end of a word.
            mapped = IsFinalSigma(chars, i) ? (Char)0x03C2 : (Char)0x03C3;
        }

        if (mapped != c) {
            changed = true;
        }
        out.push_back(mapped);
    }
    if (!changed) {
        return *this;
    }
    Array<Char> result((Integer)out.size());
    for (size_t i = 0;  i < out.size();  i++) {
        result[(Integer)i] = out[i];
    }
    return String(result);
}

String String::ToUpperCase() const
{
    // The same for making it upper: nothing in nothing, and the answer put
    // together in one buffer rather than one String per char.
    if (IsEmpty()) {
        return *this;
    }

    Array<Char> chars = GetChars();
    std::vector<Char> out;
    out.reserve((size_t)chars.GetLength());
    Boolean changed = false;
    for (Integer i = 0;  i < chars.GetLength();  i++) {
        Char c = chars[i];

        const ASpecialCasing* special = FindSpecialCasing(c);
        if ((nullptr != special) && (nullptr != special->mUpper)) {
            String text(special->mUpper);
            Array<Char> held = text.GetChars();
            for (Integer k = 0;  k < held.GetLength();  k++) {
                out.push_back(held[k]);
            }
            changed = true;
            continue;
        }

        Char mapped = u_toupper(c);
        if (mapped != c) {
            changed = true;
        }
        out.push_back(mapped);
    }
    if (!changed) {
        return *this;
    }
    Array<Char> result((Integer)out.size());
    for (size_t i = 0;  i < out.size();  i++) {
        result[(Integer)i] = out[i];
    }
    return String(result);
}

String String::Replace(
    /* [in] */ Char oldChar,
    /* [in] */ Char newChar) const
{
    if (oldChar == newChar) {
        return *this;
    }

    String newStr(nullptr);

    Boolean found = false;
    Array<Char> charArray = GetChars();
    for (Integer i = 0;  i < charArray.GetLength();  i++) {
        if (charArray[i] == oldChar) {
            charArray[i] = newChar;
            found = true;
        }
    }
    if (found) {
        newStr = String(charArray);
    }
    return newStr.IsNull() ? *this : newStr;
}

String String::Replace(
    /* [in] */ const char* target,
    /* [in] */ const char* replacement) const
{
    return ReplaceInternal(
            target, (nullptr == target) ? 0 : (Integer)strlen(target),
            replacement,
            (nullptr == replacement) ? 0 : (Integer)strlen(replacement));
}

String String::ReplaceInternal(
    /* [in] */ const char* target,
    /* [in] */ Integer targetSize,
    /* [in] */ const char* replacement,
    /* [in] */ Integer replacementSize) const
{
    if ((nullptr == target) || (nullptr == replacement)) {
        return *this;
    }

    if (0 == targetSize) {
        /**
         * A target of nothing stands between every two chars and at both ends,
         * which is what java answers: "abc".replace("", "-") is "-a-b-c-", and
         * "".replace("", "-") is "-". The walk below cannot answer that - it
         * looks for a target among the bytes - so it is written out here.
         *
         * The bytes are walked by char: a byte is the start of one unless it
         * is a continuation byte, so a replacement never lands inside a char.
         */
        String matched(nullptr);
        if (FAILED(matched.AppendBytes(replacement, replacementSize))) {
            return *this;
        }

        Integer byteLength = GetByteLength();
        for (Integer i = 0;  i < byteLength;  ) {
            Integer start = i;
            i++;
            while ((i < byteLength) && ((mString[i] & 0xC0) == 0x80)) {
                i++;    // the rest of this char
            }
            if (FAILED(matched.AppendBytes(mString + start, i - start)) ||
                    FAILED(matched.AppendBytes(replacement, replacementSize))) {
                return *this;
            }
        }
        return matched;
    }

    if (IsEmpty()) {
        return *this;
    }

    /**
     * The text this one holds may have a NUL among its bytes, and strstr would
     * stop there: the target is looked for by the bytes instead, and the walk
     * runs to the byte length rather than to a NUL. How many bytes the target
     * is comes from the caller - a text of its own counts them, a C string has
     * its strlen.
     */
    Integer sourceSize = GetByteLength();
    Integer step = targetSize;
    const char* end = mString + sourceSize;

    const char* index = nullptr;
    for (const char* q = mString;  (q + step) <= end;  q++) {
        if (0 == memcmp(q, target, (size_t)step)) {
            index = q;
            break;
        }
    }
    if (nullptr == index) {
        return *this;
    }

    String newStr(nullptr);
    const char* p = mString;
    while (index != nullptr) {
        ECode ec = newStr.AppendBytes(p, (Integer)(index - p));
        if (FAILED(ec)) {
            return *this;
        }

        ec = newStr.AppendBytes(replacement, replacementSize);
        if (FAILED(ec)) {
            return *this;
        }

        p = index + step;
        index = nullptr;
        for (const char* q = p;  (q + step) <= end;  q++) {
            if (0 == memcmp(q, target, (size_t)step)) {
                index = q;
                break;
            }
        }
    }

    if (p < end) {
        newStr.AppendBytes(p, (Integer)(end - p));
    }

    return newStr;
}

/**
 * The characters java's trim() takes away: every one up to and including ' '
 * (U+0020), which is what String.trim() is defined as. isspace() is not that
 * set - it leaves out the NUL and the bytes 0x01..0x08, and it has the U+000B
 * the odd library may not - so the walk asks the byte itself. No UTF-8
 * sequence begins with a byte that low, so a walk over bytes stops only at
 * places a character begins: trimming cannot cut one in half.
 */
static inline Boolean IsTrimmedAway(
    /* [in] */ char c)
{
    return ((unsigned char)c) <= 0x20;
}

String String::Trim() const
{
    if (nullptr == mString) {
        return String(nullptr);
    }

    Integer byteSize = GetByteLength();

    const char* limit = mString + byteSize;
    const char* start = mString;
    while ((start < limit) && IsTrimmedAway(*start)) {
        ++start;
    }
    // Nothing left of it is not a string that is not there: it is a string
    // with nothing in it. A caller that takes it and prints it, or asks how
    // long it is, gets an answer either way.
    if (start - mString >= byteSize) {
        return String("");
    }

    const char* end = mString + byteSize - 1;
    while ((end >= mString) && IsTrimmedAway(*end)) {
        --end;
    }
    if (end < mString) {
        return String("");
    }
    return FromBytes(start, (Integer)(end - start + 1));
}

String String::TrimStart() const
{
    if (nullptr == mString) {
        return String(nullptr);
    }

    Integer byteSize = GetByteLength();

    const char* limit = mString + byteSize;
    const char* start = mString;
    while ((start < limit) && IsTrimmedAway(*start)) {
        ++start;
    }

    if ((start - mString) >= byteSize) {
        return String("");
    }

    return FromBytes(start, (Integer)(byteSize - (start - mString)));
}

String String::TrimEnd() const
{
    if (nullptr == mString) {
        return String(nullptr);
    }

    Integer byteSize = GetByteLength();

    /**
     * The byte before the first one is not part of this string. Stepping to
     * the last byte of a string that has none lands there, and what is read
     * from it is what decides how far the walk below goes - so a string with
     * nothing in it is answered here, as one with nothing in it.
     */
    if (0 == byteSize) {
        return String("");
    }

    const char* end = mString + byteSize - 1;
    while ((end >= mString) && IsTrimmedAway(*end)) {
        --end;
    }

    if (end < mString) {
        return String("");
    }

    return FromBytes(mString, (Integer)(end - mString + 1));
}

Integer String::ToByteIndex(
    /* [in] */ Integer charIndex,
    /* [in] */ Integer* charByteSize) const
{
    if ((charIndex < 0) || (charIndex >= GetLength())) {
        return -1;
    }

    Integer charCount = 0;
    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        byteSize = UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            break;
        }
        if (charCount == charIndex) {
            if (charByteSize != nullptr) {
                *charByteSize = byteSize;
            }
            return p - mString;
        }
        p += byteSize;
        charCount++;
    }

    return -1;
}

Integer String::ToCharIndex(
    /* [in] */ Integer byteIndex,
    /* [in] */ Integer* charByteSize) const
{
    if ((byteIndex < 0) || (byteIndex >= GetByteLength())) {
        return -1;
    }

    Integer charIndex = 0;
    Integer byteSize;
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        byteSize = UTF8SequenceLength(*p);
        if ((0 == byteSize) || ((p + byteSize) > end)) {
            break;
        }
        if ((byteIndex >= p - mString) && (byteIndex < (p - mString + byteSize))) {
            if (charByteSize != nullptr) {
                *charByteSize = byteSize;
            }
            return charIndex;
        }
        p += byteSize;
        charIndex++;
    }

    return -1;
}

String String::Format(
    /* [in] */ const char* format ...)
{
    // There is nothing to format with a format that is not there, and
    // asking vsnprintf to read one takes the process with it.
    if (nullptr == format) {
        return String("");
    }

    va_list args, args1;

    va_start(args, format);
    va_copy(args1, args);

    int len = vsnprintf(nullptr, 0, format, args);
    va_end(args);

    String str("");
    char* buf = str.LockBuffer(len);
    if (nullptr == buf) {
        Logger::E("String", "Lock %d bytes buffer failed", len);
        return str;
    }
    vsnprintf(buf, len + 1, format, args1);
    str.UnlockBuffer(len);
    va_end(args1);

    return str;
}

String String::ValueOf(
    /* [in] */ Char c)
{
    Integer byteSize = GetByteSize(c);
    char buf[5];
    WriteUTF8Bytes(buf, c, byteSize);
    buf[byteSize] = '\0';
    /**
     * The bytes are handed over with their count: a char whose code is nothing
     * is one byte of nothing, and the constructor that takes a C string stops
     * at that byte - so valueOf('\\u0000') answered an empty text instead of a
     * text of one char.
     */
    return FromBytes(buf, byteSize);
}

String String::ValueOf(
    /* [in] */ const Array<Char>& charArray)
{
    return String(charArray);
}

String String::ValueOf(
    /* [in] */ const Array<Char>& charArray,
    /* [in] */ Integer start,
    /* [in] */ Integer length)
{
    return String(charArray, start, length);
}

Integer String::UTF8SequenceLengthNonASCII(
    /* [in] */ char b0)
{
    if ((b0 & 0xC0) != 0xC0) {
        return 0;
    }
    if ((b0 & 0xE0) == 0xC0) {
        return 2;
    }
    if ((b0 & 0xF0) == 0xE0) {
        return 3;
    }
    if ((b0 & 0xF8) == 0xF0){
        return 4;
    }
    return 0;
}

Integer String::GetByteSize(
    /* [in] */ Char c)
{
    if ((c > MAX_CODE_POINT) ||
                        (MIN_HIGH_SURROGATE <= c && c <= MAX_LOW_SURROGATE)) {
        return 0;
    }

    Integer byteSize = 4;

    // Figure out how many bytes the result will require.
    if (c < 0x00000080) {
        byteSize = 1;
    }
    else if (c < 0x00000800) {
        byteSize = 2;
    }
    else if (c < 0x00010000) {
        byteSize = 3;
    }

    return byteSize;
}

ECode String::WriteCharArray(
    /* [in] */ const Array<Char>& charArray,
    /* [in] */ Integer start,
    /* [in] */ Integer length)
{
    if ((start < 0) || (start > charArray.GetLength()) || (length < 0)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    length = (start + length) <= charArray.GetLength() ?
                                        length : (charArray.GetLength() - start);

    Integer totalByteSize = 0;
    for (Integer i = start;  i < start + length;  i++) {
        totalByteSize += GetByteSize(charArray[i]);
    }

    char* buf = LockBuffer(totalByteSize);
    if (nullptr == buf) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    for (Integer i = start;  i < start + length;  i++) {
        Integer byteSize = GetByteSize(charArray[i]);
        WriteUTF8Bytes(buf, charArray[i], byteSize);
        buf += byteSize;
    }
    UnlockBuffer(totalByteSize);
    mString[totalByteSize] = '\0';

    return NOERROR;
}

ECode String::AppendBytes(
    /* [in] */ const char* string,
    /* [in] */ Integer byteSize)
{
    Integer oldSize = GetByteLength();
    Integer newByteSize = oldSize + byteSize;
    char* buf = LockBuffer(newByteSize);
    if (nullptr == buf) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    memcpy(buf + oldSize, string, byteSize);
    UnlockBuffer(newByteSize);
    buf[newByteSize] = '\0';
    /* The bytes are not the ones the count was taken on any more: the count is
       asked for again the next time it is wanted, as the two operators that
       append do. */
    ClearCounted();

    return NOERROR;
}

Integer String::LastByteIndexOfInternal(
    /* [in] */ const char* string,
    /* [in] */ Integer targetLength,
    /* [in] */ Integer fromByteIndex) const
{
    if ((string == nullptr) || (targetLength <= 0) || (nullptr == mString)) {
        return -1;
    }

    Integer fromIndex = fromByteIndex;
    Integer sourceLength = GetByteLength();
    Integer rightIndex = sourceLength - targetLength;
    if (fromIndex > rightIndex) {
        fromIndex = rightIndex;
    }

    Integer strLastIndex = targetLength - 1;
    char strLastChar = string[strLastIndex];
    Integer min = targetLength - 1;
    Integer i = min + fromIndex;

startSearchForLastChar:
    while (true) {
        while ((i >= min) && (mString[i] != strLastChar)) {
            i--;
        }
        if (i < min) {
            return -1;
        }
        Integer j = i - 1;
        Integer start = j - (targetLength - 1);
        Integer k = strLastIndex - 1;

        while (j > start) {
            if (mString[j--] != string[k--]) {
                i--;
                goto startSearchForLastChar;
            }
        }
        return start + 1;
    }
}

char* String::LockBuffer(
    /* [in] */ Integer byteSize)
{
    if (byteSize < 0) {
        return nullptr;
    }

    SharedBuffer* buf;
    if (mString != nullptr) {
        SharedBuffer* sb = SharedBuffer::GetBufferFromData(mString);
        if ((byteSize < sb->GetCapacity()) && sb->OnlyOwner()) {
            // This is our private buffer and it has enough spare capacity,
            // so hand out a writable pointer without copying.
            sb->SetSize(byteSize + 1);
            return mString;
        }

        // The buffer either lacks the required capacity or is shared with
        // other Strings (refs > 1). In the latter case we must NOT hand out
        // a writable pointer to the shared buffer: the caller will write
        // through it and silently corrupt every other owner. EditResize()
        // performs copy-on-write when refs > 1 and always returns a private,
        // writable buffer.
        buf = sb->EditResize(byteSize + 1);
    }
    else {
        buf = SharedBuffer::Alloc(byteSize + 1);
    }
    if (nullptr == buf) {
        return nullptr;
    }

    mString = (char*)buf->GetData();
    return mString;
}

ECode String::UnlockBuffer(
    /* [in] */ Integer byteSize)
{
    if (byteSize < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (byteSize != GetByteLength()) {
        SharedBuffer* buf;
        if (mString != nullptr) {
            buf = SharedBuffer::GetBufferFromData(mString)->EditResize(
                                                                  byteSize + 1);
        }
        else {
            buf = SharedBuffer::Alloc(byteSize + 1);
        }
        if (nullptr == buf) {
            Logger::E("String", "Unlock %d bytes buffer failed", byteSize);
            return E_OUT_OF_MEMORY_ERROR;
        }

        mString = (char*)buf->GetData();
        mString[byteSize] = '\0';
    }

    return NOERROR;
}

void String::SetCharCount(
    /* [in] */ Integer charCount) const
{
    mCharCount = (COUNTED_COUNT_MASK & charCount);
    mCharCount |= COUNTED;
}

Integer String::GetCharCount() const
{
    return (COUNTED_COUNT_MASK & mCharCount);
}

Boolean String::IsCounted() const
{
    return (mCharCount & COUNTED) != 0;
}

void String::ClearCounted()
{
    mCharCount = 0;
}

Boolean String::IsAllAscii() const
{
    if ((mCharCount & ALL_ASCII) != 0) {
        return true;
    }

    // Whether every character of this one is a single byte is worth knowing
    // once and remembering: with it, the character at an offset is the byte
    // at that offset, and without it every GetChar has to walk the string
    // from the beginning, which makes a loop over a long string quadratic.
    const char* p = mString;
    const char* end = mString + GetByteLength();
    while (p < end) {
        if (!IsASCII(*p)) {
            return false;
        }
        p++;
    }

    mCharCount |= ALL_ASCII;
    return true;
}

Char String::GetCharInternal(
    /* [in] */ const char* cur,
    /* [in] */ Integer* byteSize)
{
    if (IsASCII(*cur)) {
        *byteSize = 1;
        return *cur;
    }

    const char* start = cur;
    const char first_char = *cur++;
    Char result = first_char;
    Char mask, to_ignore_mask;
    Integer num_to_read = 0;
    // A legal UTF-8 sequence is at most 4 bytes long: stopping at 4 keeps the
    // shift below in range even for a lead byte such as 0xFF.
    for (num_to_read = 1, mask = 0x40, to_ignore_mask = 0xFFFFFF80U;
         (first_char & mask) && (num_to_read < 4);
         num_to_read++, to_ignore_mask |= mask, mask >>= 1) {
        // A sequence that runs into the terminating NUL is not a whole
        // character: the bytes it asks for are not there. Stop at it and
        // say how much of the sequence there really was, or the read goes
        // past the end of the buffer that holds the text.
        if ('\0' == *cur) {
            *byteSize = cur - start;
            return result;
        }
        // 0x3F == 00111111
        result = (result << 6) + (*cur++ & 0x3F);
    }
    to_ignore_mask |= mask;
    result &= ~(to_ignore_mask << (6 * (num_to_read - 1)));
    *byteSize = num_to_read;
    return result;
}

static const Char kByteMask               = 0x000000BFU;
static const Char kByteMark               = 0x00000080U;

// Mask used to set appropriate bits in first byte of UTF-8 sequence,
// indexed by number of bytes in the sequence.
// 0xxxxxxx
// -> (00-7f) 7bit. Bit mask for the first byte is 0x00000000
// 110yyyyx 10xxxxxx
// -> (c0-df)(80-bf) 11bit. Bit mask is 0x000000C0
// 1110yyyy 10yxxxxx 10xxxxxx
// -> (e0-ef)(80-bf)(80-bf) 16bit. Bit mask is 0x000000E0
// 11110yyy 10yyxxxx 10xxxxxx 10xxxxxx
// -> (f0-f7)(80-bf)(80-bf)(80-bf) 21bit. Bit mask is 0x000000F0
static const Char kFirstByteMark[] = {
    0x00000000U, 0x00000000U, 0x000000C0U, 0x000000E0U, 0x000000F0U
};

void String::WriteUTF8Bytes(
    /* [in] */ char* dst,
    /* [in] */ Char c,
    /* [in] */ Integer bytes)
{
    dst += bytes;
    switch (bytes) {
        /* note: everything falls through. */
        case 4:
            *--dst = (Byte)((c | kByteMark) & kByteMask);
            c >>= 6;
        case 3:
            *--dst = (Byte)((c | kByteMark) & kByteMask);
            c >>= 6;
        case 2:
            *--dst = (Byte)((c | kByteMark) & kByteMask);
            c >>= 6;
        case 1:
            *--dst = (Byte)(c | kFirstByteMark[bytes]);
    }
}

ECode String::Reserve(
        /* [in] */ size_t newCapacity)
{
    if ((nullptr == mString) || (0 == newCapacity)) {
        return NOERROR;
    }

    SharedBuffer *sb = SharedBuffer::GetBufferFromData(mString);
    size_t size_ = sb->GetSize();
    sb = sb->Reserve(newCapacity);
    if (nullptr == sb) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    mString = (char*)(sb->GetData());
    if (size_ != sb->GetSize()) {
        ClearCounted();
    }

    return NOERROR;
}

ECode String::BorrowIntoEmpty(
    /* [in] */ char *data,
    /* [in] */ Integer length)
{
    if ((nullptr != mString) || (0 != mCharCount)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if ((length <= 0) || (length >= INT_MAX)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mString = (char *)data;
    mCharCount = length;

    return NOERROR;
}

ECode String::ReturnToEmpty()
{
    mString = nullptr;
    mCharCount = 0;

    return NOERROR;
}

size_t String::GetCapacity() const
{
    if (nullptr == mString) {
        return 0;
    }

    return SharedBuffer::GetBufferFromData(mString)->GetCapacity();
}

} // namespace como
