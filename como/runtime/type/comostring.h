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

#ifndef __COMO_STRING_H__
#define __COMO_STRING_H__

#include "comodef.h"

#include <string>
#include <cctype>
#include <cstring>

namespace como {

template<typename T> class Array;

/**
 * @brief Thread-unsafe String class
 *
 * This class provides a dynamically sized string similar to std::string,
 * but it is **NOT thread-safe**. Any concurrent access (read/write)
 * to the same String instance from multiple threads must be externally
 * synchronized by the user (e.g., using mutexes) to avoid undefined behavior.
 *
 * Key properties:
 *  - Dynamically allocated, owns its own memory.
 *  - Supports copy/move construction and assignment.
 *  - Provides typical string operations (append, insert, erase, substr, etc.).
 *  - Compatible with std::string_view for read-only views.
 *
 * @note Unlike std::string, this class makes **no guarantees** about
 *       atomicity or internal thread safety.
 *
 * Example usage:
 * @code
 * String s("Hello");
 * s.append(" World");
 * std::cout << s.c_str() << std::endl;
 *
 * // Unsafe:
 * // std::thread t1([&] { s.append("A"); });
 * // std::thread t2([&] { s.append("B"); });
 * // t1 and t2 must be synchronized externally
 * @endcode
 *
 * @note When a String is used as an input parameter of a COMO interface
 *       method, it is declared as ` [in] const String& value `:
 * @code
 * ECode Foo(
 *     [in] const String& value);
 * @endcode
 *       Inside the implementation, only **const** member functions can be
 *       invoked on such a parameter, e.g.:
 * @code
 * Integer length = value.GetLength();
 * @endcode
 *       This `const` qualifier does not merely mean "the parameter must not
 *       be modified". It is a declaration in the API type system: the member
 *       function is callable on a const String.
 */
class COM_PUBLIC String
{
public:
    inline String();

    String(
        /* [in] */ const char* string);

    String(
        /* [in] */ const char* string,
        /* [in] */ Integer byteSize);

    /**
     * The same as the one above, but for a text that may hold a U+0000: the
     * bytes are taken as they are rather than up to the first NUL.
     */
    String(
        /* [in] */ const std::string& string,
        /* [in] */ Integer byteSize);

    /**
     * A text of exactly the given bytes, the NULs among them too: what a
     * builder hands over, and what the methods of this class build a text of a
     * part of another one out of. The constructor that takes a C string cannot
     * do it, because a C string stops at its first NUL.
     */
    static String FromBytes(
        /* [in] */ const char* bytes,
        /* [in] */ Integer byteSize);

    String(
        /* [in] */ const String& other);

    String(
        /* [in] */ String&& other);

    String(
        /* [in] */ const Array<Char>& charArray,
        /* [in] */ Integer start = 0);

    String(
        /* [in] */ const Array<Char>& charArray,
        /* [in] */ Integer start,
        /* [in] */ Integer length);

    String(
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer start,
        /* [in] */ Integer length);

    ~String();

    inline Boolean IsNull() const;

    inline Boolean IsEmpty() const;

    Integer GetLength() const;

    Integer GetUTF16Length(
        /* [in] */ Integer start = 0) const;

    Integer GetByteLength() const;

    Long GetHashCode() const;

    inline const char* string() const;

    inline operator const char*() const;

    Char GetChar(
        /* [in] */ Integer index) const;

    Array<Char> GetChars(
        /* [in] */ Integer start = 0) const;

    ECode GetChars(
        /* [in] */ Integer srcBegin,
        /* [in] */ Integer srcEnd,
        /* [out] */ Array<Char>& dst,
        /* [in] */ Integer dstBegin) const;

    Array<Short> GetUTF16Chars(
        /* [in] */ Integer start = 0) const;

    ECode GetUTF16Chars(
        /* [in] */ Integer srcBegin,
        /* [in] */ Integer srcEnd,
        /* [out] */ Array<Short>& dst,
        /* [in] */ Integer dstBegin) const;

    inline Integer Compare(
        /* [in] */ const String& other) const;

    Integer Compare(
        /* [in] */ const char* string) const;

    Integer CompareIgnoreCase(
        /* [in] */ const char* string) const;

    inline Integer CompareIgnoreCase(
        /* [in] */ const String& other) const;

    inline Boolean Equals(
        /* [in] */ const String& other) const;

    inline Boolean Equals(
        /* [in] */ const char* string) const;

    inline Boolean EqualsIgnoreCase(
        /* [in] */ const String& other) const;

    inline Boolean EqualsIgnoreCase(
        /* [in] */ const char* string) const;

    Boolean RegionMatches(
        /* [in] */ Integer toffset,
        /* [in] */ const String& other,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer len) const;

    inline Boolean RegionMatches(
        /* [in] */ Integer toffset,
        /* [in] */ const char* string,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer len) const;

    Boolean RegionMatchesIgnoreCase(
        /* [in] */ Integer toffset,
        /* [in] */ const String& other,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer len) const;

    inline Boolean RegionMatchesIgnoreCase(
        /* [in] */ Integer toffset,
        /* [in] */ const char* other,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer len) const;

    inline String Substring(
        /* [in] */ Integer charStart) const;

    /**
     * Returns the substring from 'start' (inclusive) to 'end' (exclusive).
     */
    String Substring(
        /* [in] */ Integer charStart,
        /* [in] */ Integer charEnd) const;

    inline Boolean Contains(
        /* [in] */ const String& other) const;

    inline Boolean Contains(
        /* [in] */ const char* string) const;

    Integer IndexOf(
        /* [in] */ Char c,
        /* [in] */ Integer fromCharIndex = 0) const;

    inline Integer IndexOf(
        /* [in] */ const String& other,
        /* [in] */ Integer fromCharIndex = 0) const;

    Integer IndexOf(
        /* [in] */ const char* string,
        /* [in] */ Integer fromCharIndex = 0) const;

    Integer LastIndexOf(
        /* [in] */ Char c) const;

    Integer LastIndexOf(
        /* [in] */ Char c,
        /* [in] */ Integer fromCharIndex) const;

    inline Integer LastIndexOf(
        /* [in] */ const String& other) const;

    inline Integer LastIndexOf(
        /* [in] */ const String& other,
        /* [in] */ Integer fromCharIndex) const;

    Integer LastIndexOf(
        /* [in] */ const char* string) const;

    Integer LastIndexOf(
        /* [in] */ const char* string,
        /* [in] */ Integer fromCharIndex) const;

    inline Boolean StartsWith(
        /* [in] */ const String& prefix) const;

    inline Boolean StartsWith(
        /* [in] */ const String& prefix,
        /* [in] */ Integer fromCharIndex) const;

    inline Boolean StartsWith(
        /* [in] */ const char* prefix) const;

    inline Boolean StartsWith(
        /* [in] */ const char* prefix,
        /* [in] */ Integer fromCharIndex) const;

    Boolean EndsWith(
        /* [in] */ const String& prefix) const;

    inline Boolean EndsWith(
        /* [in] */ const char* prefix) const;

    String& operator=(
        /* [in] */ const String& other);

    String& operator=(
        /* [in] */ String&& other);

    String& operator=(
        /* [in] */ const char* string);

    String& operator+=(
        /* [in] */ const String& other);

    String& operator+=(
        /* [in] */ const char* string);

    String ToLowerCase() const;

    String ToUpperCase() const;

    String Replace(
        /* [in] */ Char oldChar,
        /* [in] */ Char newChar) const;

    inline String Replace(
        /* [in] */ const String& target,
        /* [in] */ const String& replacement) const;

    String Replace(
        /* [in] */ const char* target,
        /* [in] */ const char* replacement) const;

    String Trim() const;

    String TrimStart() const;

    String TrimEnd() const;

    Integer ToByteIndex(
        /* [in] */ Integer charIndex,
        /* [in] */ Integer* charByteSize = nullptr) const;

    Integer ToCharIndex(
        /* [in] */ Integer byteIndex,
        /* [in] */ Integer* charByteSize = nullptr) const;

    static String Format(
        /* [in] */ const char* format ...);

    static String ValueOf(
        /* [in] */ Char c);

    static String ValueOf(
        /* [in] */ const Array<Char>& charArray);

    static String ValueOf(
        /* [in] */ const Array<Char>& charArray,
        /* [in] */ Integer start,
        /* [in] */ Integer length);

    inline static Boolean IsASCII(
        /* [in] */ char c);

    static Integer UTF8SequenceLengthNonASCII(
        /* [in] */ char b0);

    inline static Integer UTF8SequenceLength(
        /* [in] */ char b0);

    static Integer GetByteSize(
        /* [in] */ Char c);

    static void WriteUTF8Bytes(
        /* [in] */ char* dst,
        /* [in] */ Char c,
        /* [in] */ Integer bytes);

    /**
     * Request a change in capacity
     * Requests that the string capacity be adapted to a planned change in size
     * to a length of up to n characters.
     * If n is greater than the current string capacity, the function causes the
     * container to increase its capacity to n characters (or greater).
     * In all other cases, it is taken as a non-binding request to shrink the
     * string capacity: the container implementation is free to optimize otherwise
     * and leave the string with a capacity greater than n.
     * This function has no effect on the string length and cannot alter its content.
     */
    ECode Reserve(
        /* [in] */ size_t newCapacity);

    /**
     * Borrow an externally-owned character buffer into this empty String
     *
     * Makes this String reference the caller-provided buffer
     * [data, data + length) **without copying it and without taking ownership**.
     * The caller must guarantee that the buffer stays valid and unmodified for
     * the entire borrowed period, and this String must not be mutated while it
     * is in the borrowed state.
     *
     * This is the only entry into the borrowed state. It requires this String
     * to be empty (owning no buffer); otherwise the operation fails with
     * E_ILLEGAL_ARGUMENT_EXCEPTION and the String is left unchanged.
     *
     * State transition: Empty -> Borrowed
     *
     * @param[in] data   Pointer to the external buffer to borrow.
     * @param[in] length Number of bytes to borrow from the buffer.
     * @return NOERROR on success, or E_ILLEGAL_ARGUMENT_EXCEPTION if this String
     *         is not empty.
     * @see ReturnToEmpty
     */
    ECode BorrowIntoEmpty(
        /* [in] */ char* data,
        /* [in] */ Integer length);

    /**
     * Return the borrowed buffer and restore this String to the empty state
     *
     * Ends the borrowed relationship established by BorrowIntoEmpty() and resets
     * this String to the empty state. No memory is freed here: the borrowed
     * buffer is never owned by this String, so ownership always remains with
     * the caller.
     *
     * State transition: Borrowed -> Empty
     *
     * @return NOERROR on success.
     * @see BorrowIntoEmpty
     */
    ECode ReturnToEmpty();

    size_t GetCapacity() const;
private:
    ECode WriteCharArray(
        /* [in] */ const Array<Char>& charArray,
        /* [in] */ Integer start,
        /* [in] */ Integer length);

    ECode AppendBytes(
        /* [in] */ const char* string,
        /* [in] */ Integer byteSize);

    Integer IndexOfInternal(
        /* [in] */ const char* string,
        /* [in] */ Integer needleSize,
        /* [in] */ Integer fromCharIndex) const;

    Integer LastIndexOfInternal(
        /* [in] */ const char* string,
        /* [in] */ Integer needleSize,
        /* [in] */ Integer fromCharIndex) const;

    Integer LastByteIndexOfInternal(
        /* [in] */ const char* string,
        /* [in] */ Integer targetLength,
        /* [in] */ Integer fromByteIndex) const;

    String ReplaceInternal(
        /* [in] */ const char* target,
        /* [in] */ Integer targetSize,
        /* [in] */ const char* replacement,
        /* [in] */ Integer replacementSize) const;

    char* LockBuffer(
        /* [in] */ Integer byteSize);

    ECode UnlockBuffer(
        /* [in] */ Integer byteSize);

    void SetCharCount(
        /* [in] */ Integer charCount) const;

    Integer GetCharCount() const;

    Boolean IsCounted() const;

    void ClearCounted();

    /**
     * Whether every character of this one is a single byte of the kind that
     * fits in ASCII. The answer is kept in mCharCount once it is known, the
     * way the count of characters is.
     */
    Boolean IsAllAscii() const;

    static Char GetCharInternal(
        /* [in] */ const char* cur,
        /* [in] */ Integer* byteSize);

public:
    static constexpr Char INVALID_CHAR = 0x110000;

private:
    /**
     * mCharCount holds the number of characters and two things known about
     * them: COUNTED, that the number is there at all, and ALL_ASCII, that
     * every character is one byte. Both are cleared together by
     * ClearCounted, which is what a change to the string calls.
     */
    static constexpr Integer COUNTED = 1 << 31;
    static constexpr Integer ALL_ASCII = 1 << 30;
    static constexpr Integer COUNTED_COUNT_MASK = 0x3FFFFFFF;

    static constexpr Integer MIN_CODE_POINT = 0x000000;
    static constexpr Integer MAX_CODE_POINT = 0x10FFFF;
    static constexpr Integer MIN_HIGH_SURROGATE = 0xD800;
    static constexpr Integer MAX_HIGH_SURROGATE = 0xDBFF;
    static constexpr Integer MIN_LOW_SURROGATE = 0xDC00;
    static constexpr Integer MAX_LOW_SURROGATE = 0xDFFF;

    char* mString;
    mutable Integer mCharCount;
};

String::String()
    : mString(nullptr)
    , mCharCount(0)
{}

Boolean String::IsNull() const
{
    return mString == nullptr;
}

Boolean String::IsEmpty() const
{
    // A text that begins with a NUL is a text of one U+0000, not nothing: the
    // length is what says whether there is anything there. Looking at the first
    // byte alone is still the quick way to answer no.
    return (nullptr == mString) ||
            (('\0' == mString[0]) && (0 == GetByteLength()));
}

const char* String::string() const
{
    return mString;
}

String::operator const char*() const
{
    return mString;
}

Integer String::Compare(
    /* [in] */ const String& other) const
{
    /**
     * Both sides are read as the bytes they hold: either may have a NUL among
     * them, and reading the other one as a C string would stop at its first.
     */
    if (mString == other.mString) {
        return 0;
    }
    if (nullptr == mString) {
        return -1;
    }
    if (nullptr == other.mString) {
        return 1;
    }

    Integer mine = GetByteLength();
    Integer theirs = other.GetByteLength();
    Integer least = (mine < theirs) ? mine : theirs;
    if (least > 0) {
        Integer order = memcmp(mString, other.mString, (size_t)least);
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
    /* [in] */ const String& other) const
{
    // As above, over the bytes of both.
    if (mString == other.mString) {
        return 0;
    }
    if (nullptr == mString) {
        return -1;
    }
    if (nullptr == other.mString) {
        return 1;
    }

    Integer mine = GetByteLength();
    Integer theirs = other.GetByteLength();
    Integer least = (mine < theirs) ? mine : theirs;
    for (Integer i = 0; i < least; i++) {
        Integer a = tolower((unsigned char)mString[i]);
        Integer b = tolower((unsigned char)other.mString[i]);
        if (a != b) {
            return a - b;
        }
    }

    if (mine == theirs) {
        return 0;
    }
    return (mine < theirs) ? -1 : 1;
}

Boolean String::Equals(
    /* [in] */ const String& other) const
{
    /**
     * The bytes of both are compared, not their C strings: either may hold a
     * NUL among them, and the text a String holds is its bytes rather than
     * what is up to the first NUL of them.
     */
    if (mString == other.mString) {
        return true;
    }
    if ((nullptr == mString) || (nullptr == other.mString)) {
        return false;
    }

    Integer size = GetByteLength();
    return (size == other.GetByteLength())
            && (0 == memcmp(mString, other.mString, (size_t)size));
}

Boolean String::Equals(
    /* [in] */ const char* string) const
{
    return Compare(string) == 0;
}

Boolean String::EqualsIgnoreCase(
    /* [in] */ const String& other) const
{
    // As above: over the bytes of both, either of which may hold a NUL.
    if (mString == other.mString) {
        return true;
    }
    if ((nullptr == mString) || (nullptr == other.mString)) {
        return false;
    }

    Integer size = GetByteLength();
    if (size != other.GetByteLength()) {
        return false;
    }

    for (Integer i = 0; i < size; i++) {
        if (tolower((unsigned char)mString[i])
                != tolower((unsigned char)other.mString[i])) {
            return false;
        }
    }
    return true;
}

Boolean String::EqualsIgnoreCase(
    /* [in] */ const char* string) const
{
    return CompareIgnoreCase(string) == 0;
}

Boolean String::RegionMatches(
    /* [in] */ Integer toffset,
    /* [in] */ const char* string,
    /* [in] */ Integer ooffset,
    /* [in] */ Integer len) const
{
    return RegionMatches(toffset, String(string), ooffset, len);
}

Boolean String::RegionMatchesIgnoreCase(
    /* [in] */ Integer toffset,
    /* [in] */ const char* other,
    /* [in] */ Integer ooffset,
    /* [in] */ Integer len) const
{
    return RegionMatchesIgnoreCase(toffset, String(other), ooffset, len);
}

String String::Substring(
    /* [in] */ Integer charStart) const
{
    return Substring(charStart, GetLength());
}

Boolean String::Contains(
    /* [in] */ const String& other) const
{
    return IndexOf(other) != -1;
}

Boolean String::Contains(
    /* [in] */ const char* string) const
{
    return IndexOf(string) != -1;
}

Integer String::IndexOf(
    /* [in] */ const String& other,
    /* [in] */ Integer fromCharIndex) const
{
    return IndexOfInternal(
            other.mString,
            (nullptr == other.mString) ? 0 : other.GetByteLength(),
            fromCharIndex);
}

Integer String::LastIndexOf(
    /* [in] */ const String& other) const
{
    /**
     * The place is the end of the text, not one before it: a needle of
     * nothing is at the end of the text in java (lastIndexOf("") of "abc" is
     * 3), and for a needle of something the search clamps the place back to
     * the last one a match could start at.
     */
    return LastIndexOfInternal(
            other.mString,
            (nullptr == other.mString) ? 0 : other.GetByteLength(),
            GetLength());
}

Integer String::LastIndexOf(
    /* [in] */ const String& other,
    /* [in] */ Integer fromCharIndex) const
{
    return LastIndexOfInternal(
            other.mString,
            (nullptr == other.mString) ? 0 : other.GetByteLength(),
            fromCharIndex);
}

Boolean String::StartsWith(
    /* [in] */ const String& prefix) const
{
    return StartsWith(prefix, 0);
}

/**
 * java's startsWith(prefix, toffset): the text starts with prefix at that
 * place, which is nothing at all when the place is before the start or past
 * the end. A prefix of nothing is a prefix of every text, at every place from
 * the start to the end of it - inclusive of the end, where the search of a
 * needle of nothing also answers.
 */
Boolean String::StartsWith(
    /* [in] */ const String& prefix,
    /* [in] */ Integer fromCharIndex) const
{
    if (fromCharIndex < 0) {
        return false;
    }
    Integer prefixLength = prefix.GetLength();
    if (fromCharIndex > GetLength() - prefixLength) {
        return false;
    }
    return IndexOf(prefix, fromCharIndex) == fromCharIndex;
}

Boolean String::StartsWith(
    /* [in] */ const char* prefix) const
{
    return StartsWith(String(prefix), 0);
}

Boolean String::StartsWith(
    /* [in] */ const char* prefix,
    /* [in] */ Integer fromCharIndex) const
{
    return StartsWith(String(prefix), fromCharIndex);
}

Boolean String::EndsWith(
    /* [in] */ const char* prefix) const
{
    return EndsWith(String(prefix));
}

String String::Replace(
    /* [in] */ const String& target,
    /* [in] */ const String& replacement) const
{
    return ReplaceInternal(
            target.mString,
            (nullptr == target.mString) ? 0 : target.GetByteLength(),
            replacement.mString,
            (nullptr == replacement.mString) ? 0 : replacement.GetByteLength());
}

Boolean String::IsASCII(
    /* [in] */ char c)
{
    return (c & 0x80) == 0;
}

Integer String::UTF8SequenceLength(
    /* [in] */ char b0)
{
    return IsASCII(b0) ? 1 : UTF8SequenceLengthNonASCII(b0);
}

inline String operator+(
    /* [in] */ const String& string1,
    /* [in] */ const String& string2)
{
    String ret = string1;
    return ret += string2;
}

inline String operator+(
    /* [in] */ const String& string1,
    /* [in] */ const char* string2)
{
    String ret = string1;
    return ret += string2;
}

inline String operator+(
    /* [in] */ const String& string1,
    /* [in] */ Char c)
{
    return String::Format("%s%c", string1.string(), c);
}

} // namespace como

#endif //__COMO_STRING_H__
