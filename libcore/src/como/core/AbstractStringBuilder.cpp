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

#include "como/core/AbstractStringBuilder.h"
#include "como/core/CString.h"
#include "como/core/StringUtils.h"
#include "como.core.ILong.h"
#include <comolog.h>

namespace como {
namespace core {

COMO_INTERFACE_IMPL_2(AbstractStringBuilder, SyncObject, IAppendable, ICharSequence);

AbstractStringBuilder::~AbstractStringBuilder()
{
    if (nullptr != mValue) {
        free(mValue);
    }
}

ECode AbstractStringBuilder::Constructor(
    /* [in] */ Integer capacity)
{
    mValue = (char*)malloc(capacity);
    if (nullptr == mValue) {
        Logger::E("AbstractStringBuilder", "Malloc mValue failed.");
        return E_OUT_OF_MEMORY_ERROR;
    }
    mCapacity = capacity;
    return NOERROR;
}

ECode AbstractStringBuilder::GetLength(
    /* [out] */ Integer& number)
{
    number = mCount;
    return NOERROR;
}

ECode AbstractStringBuilder::GetCapacity(
    /* [out] */ Integer& capacity)
{
    capacity = mCapacity;
    return NOERROR;
}

ECode AbstractStringBuilder::EnsureCapacity(
    /* [in] */ Integer minimumCapacity)
{
    if (minimumCapacity > 0) {
        FAIL_RETURN(EnsureCapacityInternal(minimumCapacity));
    }
    return NOERROR;
}

ECode AbstractStringBuilder::EnsureCapacityInternal(
    /* [in] */ Integer minimumCapacity)
{
    if (minimumCapacity - mCapacity > 0) {
        char* oldValue = mValue;
        Integer newCapacity = NewCapacity(minimumCapacity);
        if (newCapacity < minimumCapacity) {
            // NewCapacity() answers no more than an array can hold, which
            // for a minimum capacity over that is less than was asked for:
            // a buffer of that size would be written past its end.
            Logger::E("AbstractStringBuilder", "Out of memory.");
            return E_OUT_OF_MEMORY_ERROR;
        }
        mValue = (char*)malloc(newCapacity);
        if (nullptr == mValue) {
            Logger::E("AbstractStringBuilder", "Malloc mValue failed.");
            return E_OUT_OF_MEMORY_ERROR;
        }
        memcpy(mValue, oldValue, mCapacity);
        mCapacity = newCapacity;
        free(oldValue);
    }
    return NOERROR;
}

Integer AbstractStringBuilder::NewCapacity(
    /* [in] */ Integer minCapacity)
{
    // mCapacity << 1 overflows for a capacity over half of what an Integer
    // holds, and an overflowed Integer is a negative one: what asks for
    // more room then looks like it needs less. The growth is worked out in
    // Long and is then clamped to what an array can hold.
    Long newCapacity = ((Long)mCapacity << 1) + 2;
    if (newCapacity - minCapacity < 0) {
        newCapacity = minCapacity;
    }
    if (newCapacity > MAX_ARRAY_SIZE) {
        newCapacity = MAX_ARRAY_SIZE;
    }
    return (Integer)newCapacity;
}

ECode AbstractStringBuilder::TrimToSize()
{
    if (mByteCount < mCapacity) {
        char* oldValue = mValue;
        mValue = (char*)malloc(mByteCount);
        if (nullptr == mValue) {
            Logger::E("AbstractStringBuilder", "Malloc mValue failed.");
            return E_OUT_OF_MEMORY_ERROR;
        }
        memcpy(mValue, oldValue, mByteCount);
        mCapacity = mByteCount;
        free(oldValue);
    }
    return NOERROR;
}

ECode AbstractStringBuilder::SetLength(
    /* [in] */ Integer newLength)
{
    if (newLength < 0) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    /**
     * The bytes a new length asks for, worked out in a Long and then
     * compared with what an array can hold.
     *
     * Worked out in an Integer instead, mByteCount + (newLength - mCount)
     * overflows before anything larger is ever made: a buffer holding one
     * three-byte character asked for a length near the top of what an
     * Integer holds asks for three bytes plus two billion characters, and
     * what comes out of that addition is negative. EnsureCapacityInternal
     * asks whether a negative request is more than the buffer has, says
     * no, makes no room, and answers that it is done - and the memset
     * below then writes past the end of the buffer. Measured before this:
     * "WRITE of size 2147483646" from SetLength.
     */
    Long wantedBytes = (Long)mByteCount + ((Long)newLength - (Long)mCount);
    if (wantedBytes > MAX_ARRAY_SIZE) {
        Logger::E("AbstractStringBuilder", "SetLength %d: no room for such"
                                           " a length", newLength);
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(EnsureCapacityInternal((Integer)wantedBytes));

    if (mCount < newLength) {
        memset(mValue + mByteCount, 0, newLength - mCount);
        mByteCount += newLength - mCount;
    }
    else if (newLength < mCount) {
        // Shorten: mByteCount has to be cut back to the byte offset of the
        // character which is now one past the last one, or what is appended
        // later would end up behind the characters thrown away.
        Integer byteSize, i = 0;
        const char* p = mValue;
        const char* end = mValue + mByteCount;
        while (i < newLength && p < end && *p) {
            byteSize = String::UTF8SequenceLength(*p);
            if ((0 == byteSize) || (p + byteSize > end)) {
                break;
            }
            p += byteSize;
            i++;
        }
        mByteCount = p - mValue;
    }

    mCount = newLength;
    return NOERROR;
}

ECode AbstractStringBuilder::GetCharAt(
    /* [in] */ Integer index,
    /* [out] */ Char& c)
{
    if (index < 0 || index >= mCount) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    /**
     * The walk goes over every byte there is and stops nowhere else: a
     * builder asked for a length past the text put in has NUL characters
     * standing where nothing was (see SetLength), and a NUL is a character
     * like any other to be answered for - stopping at one left nobody
     * answerable for it, which is worse than answering: the walk ended
     * without writing `c`, and this still said that it had done what was
     * asked of it. GetCharInternal reads a NUL as the one-byte character it
     * is, so asking for one of those now answers U'\0'.
     */
    Integer byteSize;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while (p < end) {
        Char unicode = GetCharInternal(p, end, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            c = String::INVALID_CHAR;
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == index) {
            c = unicode;
            break;
        }
        p += byteSize;
        index -= 1;
    }
    return NOERROR;
}

Char AbstractStringBuilder::GetCharInternal(
    /* [in] */ const char* cur,
    /* [in] */ const char* end,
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
    for (num_to_read = 1, mask = 0x40, to_ignore_mask = 0xFFFFFF80;
         (first_char & mask) && (num_to_read < 4);
         num_to_read++, to_ignore_mask |= mask, mask >>= 1) {
        // A sequence that runs into the end of the bytes, or into a NUL,
        // is not a whole character: the bytes it asks for are not there.
        // Stop at it and say how much of the sequence there really was.
        if ((cur >= end) || ('\0' == *cur)) {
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

ECode AbstractStringBuilder::GetChars(
    /* [in] */ Integer srcStart,
    /* [in] */ Integer srcEnd,
    /* [out] */ Array<Char>& dst,
    /* [in] */ Integer dstStart)
{
    if ((srcStart < 0) || (srcEnd < 0) || (srcEnd > mCount)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (srcStart > srcEnd) {
        Logger::E("AbstractStringBuilder", "start > end.");
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    /**
     * As in GetCharAt: every byte in the range is walked, and a NUL
     * standing in one of the places asked for is handed over as the
     * character it is rather than being taken for the end of the text -
     * a range holding one used to be answered for with nothing written
     * into `dst` at all, and this still said it had been done.
     */
    Integer byteSize, i = 0;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while (p < end) {
        Char unicode = GetCharInternal(p, end, &byteSize);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if ((i >= srcStart) && (i <= srcEnd - 1)) {
            dst[dstStart + i - srcStart] = unicode;
            if (i == srcEnd - 1) {
                break;
            }
        }
        p += byteSize;
        i++;
    }
    return NOERROR;
}

ECode AbstractStringBuilder::SetCharAt(
    /* [in] */ Integer index,
    /* [in] */ Char ch)
{
    if (index < 0 || index >= mCount) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer chByteSize = String::GetByteSize(ch);
    Integer byteSize;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while ((p < end) && *p) {
        byteSize = String::UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == index) {
            if (chByteSize > byteSize) {
                ptrdiff_t offset = p - mValue;
                FAIL_RETURN(EnsureCapacityInternal(mByteCount + chByteSize - byteSize));
                p = mValue + offset;
            } else if (chByteSize < byteSize) {
                memmove(const_cast<char*>(p) + chByteSize, p + byteSize,
                        mByteCount - (p - mValue + byteSize));
            }
            String::WriteUTF8Bytes(const_cast<char*>(p), ch, chByteSize);
            break;
        }
        p += byteSize;
        index -= 1;
    }

    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ const String& str)
{
    if (str.IsNull()) {
        return AppendNull();
    }
    Integer len = str.GetByteLength();
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + len));
    memcpy(mValue + mByteCount, str.string(), len);
    mCount += str.GetLength();
    mByteCount += len;
    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ IStringBuffer* sb)
{
    if (nullptr == sb) {
        return AppendNull();
    }
    String str;
    sb->ToString(str);
    return Append(str);
}

ECode AbstractStringBuilder::Append(
    /* [in] */ ICharSequence* s)
{
    if (nullptr == s) {
        return AppendNull();
    }

    Integer len;
    s->GetLength(len);
    return Append(s, 0, len);
}

ECode AbstractStringBuilder::AppendNull()
{
    Integer c = mByteCount;
    FAIL_RETURN(EnsureCapacityInternal(c + 4));
    mValue[c++] = 'n';
    mValue[c++] = 'u';
    mValue[c++] = 'l';
    mValue[c++] = 'l';
    mByteCount = c;
    mCount += 4;
    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ ICharSequence* s,
    /* [in] */ Integer start,
    /* [in] */ Integer end)
{
    if (nullptr == s) {
        return AppendNull();
    }
    Integer len;
    s->GetLength(len);
    if ((start < 0) || (start > end) || (end > len)) {
        Logger::E("AbstractStringBuilder", "start %d, end %d, length %d", start, end, len);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    String str;
    s->ToString(str);
    String substr = str.Substring(start, end);
    return Append(substr);
}

ECode AbstractStringBuilder::Append(
    /* [in] */ const Array<Char>& str)
{
    Integer len = str.GetLength();
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + len * 4));
    for (Integer i = 0;  i < len;  i++) {
        Append(str[i]);
    }
    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ const Array<Char>& str,
    /* [in] */ Integer offset,
    /* [in] */ Integer len)
{
    if ((offset < 0) || (offset >= str.GetLength()) || (len < 0) || (offset + len > str.GetLength())) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + len * 4));
    for (Integer i = offset;  i < offset + len;  i++) {
        Append(str[i]);
    }
    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ Boolean b)
{
    if (b) {
        FAIL_RETURN(EnsureCapacityInternal(mByteCount + 4));
        mValue[mByteCount++] = 't';
        mValue[mByteCount++] = 'r';
        mValue[mByteCount++] = 'u';
        mValue[mByteCount++] = 'e';
        mCount += 4;
    } else {
        FAIL_RETURN(EnsureCapacityInternal(mByteCount + 5));
        mValue[mByteCount++] = 'f';
        mValue[mByteCount++] = 'a';
        mValue[mByteCount++] = 'l';
        mValue[mByteCount++] = 's';
        mValue[mByteCount++] = 'e';
        mCount += 5;
    }
    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ Char c)
{
    Integer byteSize = String::GetByteSize(c);
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + byteSize));
    String::WriteUTF8Bytes(mValue + mByteCount, c, byteSize);
    mCount++;
    mByteCount += byteSize;
    return NOERROR;
}

ECode AbstractStringBuilder::Append(
    /* [in] */ Integer i)
{
    if (i == IInteger::MIN_VALUE) {
        return Append(String("-2147483648"));
    }
    return Append(String::Format("%d", i));
}

ECode AbstractStringBuilder::Append(
    /* [in] */ Long l)
{
    if (l == ILong::MIN_VALUE) {
        return Append(String("-9223372036854775808"));
    }
    return Append(String::Format("%lld", l));
}

ECode AbstractStringBuilder::Append(
    /* [in] */ Float f)
{
    /**
     * A float is written out the way java/lang/Float.java writes it out, and
     * not the way "%f" does: what goes into a builder is what `"" + f` gives,
     * so 1.0F is "1.0" and never "1.000000", and what is not a number is
     * "NaN" and "Infinity" and not "nan" and "inf".
     */
    return Append(StringUtils::ToString(f));
}

ECode AbstractStringBuilder::Append(
    /* [in] */ Double d)
{
    return Append(StringUtils::ToString(d));
}

ECode AbstractStringBuilder::Delete(
    /* [in] */ Integer start,
    /* [in] */ Integer end)
{
    if (start < 0) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (end > mCount) {
        end = mCount;
    }
    if (start > end) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer len = end - start;
    if (len > 0) {
        Integer byteSize, i = 0;
        char* charStart = nullptr;
        char* charEnd = nullptr;
        const char* p = mValue;
        const char* pend = mValue + mByteCount;
        while ((p < pend) && *p) {
            Char unicode = GetCharInternal(p, pend, &byteSize);
            if ((0 == byteSize) || (p + byteSize > pend)) {
                return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
            }
            if (i == start) {
                charStart = const_cast<char*>(p);
            }
            if (i == end - 1) {
                // One past the last character thrown away, not the start of it
                charEnd = const_cast<char*>(p) + byteSize;
                break;
            }
            p += byteSize;
            i++;
        }

        /**
         * What the walk went looking for, and whether it found it. The two
         * ends are only ever set where the characters they stand at are, and
         * a builder whose count says it holds more than there is text for -
         * one that was told to be ten long when three characters had been
         * put into it, say - has no character at the place it was asked to
         * start or to stop at. What is asked of that is an answer, and not
         * a move of a size worked out from two places that were never
         * found.
         */
        if ((nullptr == charStart) || (nullptr == charEnd)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }

        memmove(charStart, charEnd, mByteCount - (charEnd - mValue));
        mCount -= len;
        mByteCount -= charEnd - charStart;
    }
    return NOERROR;
}

ECode AbstractStringBuilder::DeleteCharAt(
    /* [in] */ Integer index)
{
    if (index < 0 || index > mCount) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer byteSize;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while ((p < end) && *p) {
        byteSize = String::UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == index) {
            memmove(const_cast<char*>(p), p + byteSize, mByteCount - (p + byteSize - mValue));
            mCount--;
            mByteCount -= byteSize;
            break;
        }
        p += byteSize;
        index -= 1;
    }
    return NOERROR;
}

ECode AbstractStringBuilder::Replace(
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [in] */ const String& str)
{
    if ((start < 0) || (start > mCount) || (start > end)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    if (end > mCount) {
        end = mCount;
    }

    Integer byteSize, i = 0, byteStart = 0, byteEnd = mByteCount;
    const char* p = mValue;
    const char* pend = mValue + mByteCount;
    while ((p < pend) && *p) {
        Char unicode = GetCharInternal(p, pend, &byteSize);
        if ((0 == byteSize) || (p + byteSize > pend)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (i == start) {
            byteStart = p - mValue;
        }
        if (i == end - 1) {
            // One past the last character replaced, not the start of it
            byteEnd = p - mValue + byteSize;
            break;
        }
        p += byteSize;
        i++;
    }
    if (start == mCount) {
        byteStart = mByteCount;
    }

    Integer len = str.GetByteLength();
    Integer newByteCount = mByteCount + len - (byteEnd - byteStart);
    FAIL_RETURN(EnsureCapacityInternal(newByteCount));

    memmove(mValue + byteStart + len, mValue + byteEnd, mByteCount - byteEnd);
    memcpy(mValue + byteStart, str.string(), len);
    mCount = mCount + str.GetLength() - (end - start);
    mByteCount = newByteCount;
    return NOERROR;
}

ECode AbstractStringBuilder::Substring(
    /* [in] */ Integer start,
    /* [out] */ String& str)
{
    return Substring(start, mCount, str);
}

ECode AbstractStringBuilder::SubSequence(
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [out] */ AutoPtr<ICharSequence>& subcsq)
{
    String str;
    Substring(start, end, str);
    subcsq = nullptr;
    return CString::New(str, IID_ICharSequence, (IInterface**)&subcsq);
}

ECode AbstractStringBuilder::Substring(
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [out] */ String& str)
{
    if ((start < 0) || (end > mCount) || (start > end)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer byteSize, i = 0, byteStart = 0, byteEnd = 0;
    Boolean foundEnd = false;
    const char* p = mValue;
    const char* pend = mValue + mByteCount;
    while ((p < pend) && *p) {
        Char unicode = GetCharInternal(p, pend, &byteSize);
        if ((0 == byteSize) || (p + byteSize > pend)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (i == start) {
            byteStart = p - mValue;
        }
        if (i == end - 1) {
            // One past the last character taken, not the start of it
            byteEnd = p - mValue + byteSize;
            foundEnd = true;
            break;
        }
        p += byteSize;
        i++;
    }

    /**
     * As with Delete: what the walk went looking for, and whether it found
     * it. A builder whose count says it holds more than there is text for has
     * no character at the place it was asked to stop at, and the length of
     * what was asked for is then a distance from a place it walked to to one
     * it did not - a length of less than nothing, which is what turned a
     * count into a measuring of the whole buffer.
     */
    if ((end > start) && ! foundEnd) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    str = String(mValue + byteStart, byteEnd - byteStart);
    return NOERROR;
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer index,
    /* [in] */ const Array<Char>& str,
    /* [in] */ Integer offset,
    /* [in] */ Integer len)
{
    if ((index < 0) || (index > mCount)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if ((offset < 0) || (len < 0) || (offset > str.GetLength() - len)) {
        Logger::E("AbstractStringBuilder", "offset %d, len %d, str.length %d", offset, len,
                  str.GetLength());
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer totalByteSize = 0;
    for (Integer i = 0;  i < len;  i++) {
        /**
         * The size of every character put in, and not the size of the last
         * one: room is made for all of them, and what is written past the
         * room that was made is written past the end of the block.
         */
        totalByteSize += String::GetByteSize(str[offset + i]);
    }
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + totalByteSize));

    Integer byteSize;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while ((p < end) && *p) {
        byteSize = String::UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == index) {
            break;
        }
        p += byteSize;
        index -= 1;
    }

    memmove(const_cast<char*>(p) + totalByteSize, p, mByteCount - (p - mValue));
    for (Integer i = 0;  i < len;  i++) {
        Char c = str[offset + i];
        byteSize = String::GetByteSize(c);
        String::WriteUTF8Bytes(const_cast<char*>(p), c, byteSize);
        p += byteSize;
    }
    mCount += len;
    mByteCount += totalByteSize;
    return NOERROR;
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ IInterface* obj)
{
    return Insert(offset, Object::ToString(obj));
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ const String& str)
{
    if ((offset < 0) || (offset > mCount)) {
        return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    String string = str;
    if (string.IsNull()) {
        string = "null";
    }
    Integer len = string.GetByteLength();
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + len));

    Integer byteSize;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while ((p < end) && *p) {
        byteSize = String::UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == offset) {
            break;
        }
        p += byteSize;
        offset -= 1;
    }

    memmove(const_cast<char*>(p) + len, p, mByteCount - (p - mValue));
    memcpy(const_cast<char*>(p), string.string(), len);
    mCount += str.GetLength();
    mByteCount += len;
    return NOERROR;
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ const Array<Char>& str)
{
    return Insert(offset, str, 0, str.GetLength());
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer dstOffset,
    /* [in] */ ICharSequence* s)
{
    String str("null");
    if (nullptr != s) {
        s->ToString(str);
    }
    return Insert(dstOffset, str);
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer dstOffset,
    /* [in] */ ICharSequence* s,
    /* [in] */ Integer start,
    /* [in] */ Integer end)
{
    if (dstOffset < 0 || dstOffset > mCount) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    String str("null");
    if (nullptr != s) {
        s->ToString(str);
    }
    if ((start < 0) || (end < 0) || (start > end) || (end > str.GetLength())) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    return Insert(dstOffset, str.Substring(start, end));
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ Boolean b)
{
    return Insert(offset, b ? String("true") : String("false"));
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ Char c)
{
    Integer totalByteSize = String::GetByteSize(c);
    FAIL_RETURN(EnsureCapacityInternal(mByteCount + totalByteSize));

    Integer byteSize;
    const char* p = mValue;
    const char* end = mValue + mByteCount;
    while ((p < end) && *p) {
        byteSize = String::UTF8SequenceLength(*p);
        if ((0 == byteSize) || (p + byteSize > end)) {
            return E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == offset) {
            break;
        }
        p += byteSize;
        offset -= 1;
    }

    memmove(const_cast<char*>(p) + totalByteSize, p, mByteCount - (p - mValue));
    String::WriteUTF8Bytes(const_cast<char*>(p), c, totalByteSize);
    mCount += 1;
    mByteCount += totalByteSize;
    return NOERROR;
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ Integer i)
{
    return Insert(offset, String::Format("%d", i));
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ Long l)
{
    return Insert(offset, String::Format("%lld", l));
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ Float f)
{
    return Insert(offset, StringUtils::ToString(f));
}

ECode AbstractStringBuilder::Insert(
    /* [in] */ Integer offset,
    /* [in] */ Double d)
{
    return Insert(offset, StringUtils::ToString(d));
}

ECode AbstractStringBuilder::IndexOf(
    /* [in] */ const String& str,
    /* [out] */ Integer& idx)
{
    return IndexOf(str, 0, idx);
}

ECode AbstractStringBuilder::IndexOf(
    /* [in] */ const String& str,
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& idx)
{
    idx = -1;
    /**
     * mValue holds mByteCount bytes and is not null-terminated, so strstr()
     * cannot be asked to search it: it reads past the end of the buffer
     * looking for the null. Same as LastIndexOf() below, search a String
     * made of those bytes instead.
     */
    idx = String(mValue, mByteCount).IndexOf(str, fromIndex);
    return NOERROR;
}

ECode AbstractStringBuilder::LastIndexOf(
    /* [in] */ const String& str,
    /* [out] */ Integer& idx)
{
    return LastIndexOf(str, mCount, idx);
}

ECode AbstractStringBuilder::LastIndexOf(
    /* [in] */ const String& str,
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& idx)
{
    idx = String(mValue, mByteCount).LastIndexOf(str, fromIndex);
    return NOERROR;
}

ECode AbstractStringBuilder::Reverse()
{
    if (mByteCount > 0) {
        char* tmpStr = (char*)malloc(mByteCount + 1);
        if (nullptr == tmpStr) {
            Logger::E("AbstractStringBuilder", "Out of memory.");
            return E_OUT_OF_MEMORY_ERROR;
        }
        memcpy(tmpStr, mValue, mByteCount);
        // This copy is a block of bytes and not a string: nothing puts a
        // NUL at its end, and the loop below looks for one. Put it there,
        // or the look reads one byte past the end of the block.
        tmpStr[mByteCount] = '\0';

        Integer byteSize;
        const char* p = tmpStr;
        const char* end = tmpStr + mByteCount;
        const char* t = mValue + mByteCount;
        while ((p < end) && *p) {
            byteSize = String::UTF8SequenceLength(*p);
            // A sequence that is cut off by the end of the text, or that
            // is not a sequence at all, is carried over a byte at a time
            // rather than left where it is: leaving it would leave a hole
            // in the middle of what comes back.
            if ((byteSize == 0) || (p + byteSize > end)) {
                byteSize = 1;
            }
            t -= byteSize;
            memcpy(const_cast<char*>(t), p, byteSize);
            p += byteSize;
        }
        free(tmpStr);
    }
    return NOERROR;
}

}  // namespace core
}  // namespace como
