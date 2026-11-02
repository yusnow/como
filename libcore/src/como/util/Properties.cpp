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

#include "como/core/AutoLock.h"
#include "como/core/Character.h"
#include "como/core/CoreUtils.h"
#include "como/core/CStringBuffer.h"
#include "como/io/CBufferedWriter.h"
#include "como/io/COutputStreamWriter.h"
#include "como/util/CDate.h"
#include "como/util/CHashSet.h"
#include "como/util/CHashtable.h"
#include "como/util/Properties.h"
#include "como/util/XMLUtils.h"
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.core.IString.h"
#include "como.core.IStringBuffer.h"
#include "como.io.IWriter.h"
#include "como.util.ICollection.h"
#include "como.util.ISet.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::Character;
using como::core::CoreUtils;
using como::core::CStringBuffer;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::ICharSequence;
using como::core::IID_IStringBuffer;
using como::core::IInteger;
using como::core::IString;
using como::core::IStringBuffer;
using como::io::CBufferedWriter;
using como::io::COutputStreamWriter;
using como::io::IBufferedWriter;
using como::io::IID_IBufferedWriter;
using como::io::IID_IOutputStreamWriter;
using como::io::IOutputStreamWriter;
using como::io::IWriter;
using como::util::CHashSet;
using como::util::ICollection;
using como::util::IID_ISet;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(Properties, Hashtable, IProperties);

ECode Properties::Constructor()
{
    return Constructor(nullptr);
}

ECode Properties::Constructor(
    /* [in] */ IProperties* defaults)
{
    FAIL_RETURN(Hashtable::Constructor());
    mDefaults = defaults;
    return NOERROR;
}

ECode Properties::CloneImpl(
    /* [in] */ IProperties* newObj)
{
    if (nullptr == newObj) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    IHashtable* asTable = IHashtable::Probe(newObj);
    if (nullptr == asTable) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    FAIL_RETURN(Hashtable::CloneImpl(asTable));

    ((Properties*)newObj)->mDefaults = mDefaults;
    return NOERROR;
}

ECode Properties::SetProperty(
    /* [in] */ const String& key,
    /* [in] */ const String& value,
    /* [out] */ String* prevValue)
{
    /**
     * A table of settings holds a name and what it is set to, and neither of
     * the two may be missing: java's Hashtable is asked for a pair whose value
     * is nothing and answers with a NullPointerException, and a name that is
     * nothing is a name nobody can ask for again. Taking either in would put
     * in a pair that is not there to be written out or answered.
     */
    if (key.IsNull() || value.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IInterface> old;
    FAIL_RETURN(
        Put(CoreUtils::Box(key), CoreUtils::Box(value), nullptr == prevValue ? nullptr : &old));
    if (nullptr != prevValue) {
        *prevValue = CoreUtils::Unbox(ICharSequence::Probe(old));
    }
    return NOERROR;
}

ECode Properties::Load(
    /* [in] */ IReader* reader)
{
    if (nullptr == reader) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    LineReader* reader_ = new LineReader(reader);
    if (nullptr == reader_)
        return E_OUT_OF_MEMORY_ERROR;

    return Load0(reader_);
}

ECode Properties::Load(
    /* [in] */ IInputStream* instream)
{
    if (nullptr == instream) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    LineReader* reader_ = new LineReader(instream);
    if (nullptr == reader_)
        return E_OUT_OF_MEMORY_ERROR;

    return Load0(reader_);
}

ECode Properties::Load0(
    /* [in] */ AutoPtr<LineReader> lr)
{
    Array<Char> convtBuf(1024);
    Integer limit;
    Integer keyLen;
    Integer valueStart;
    Char c;
    Boolean hasSep;
    Boolean precedingBackslash;

    FAIL_RETURN(lr->ReadLine(&limit));
    while (limit >= 0) {
        c = 0;
        keyLen = 0;
        valueStart = limit;
        hasSep = false;

        precedingBackslash = false;
        while (keyLen < limit) {
            c = lr->mLineBuf[keyLen];
            // need check if escaped.
            if ((c == U'=' || c == U':') && !precedingBackslash) {
                valueStart = keyLen + 1;
                hasSep = true;
                break;
            } else if (Character::IsWhitespace(c) && !precedingBackslash) {
                valueStart = keyLen + 1;
                break;
            }
            if (c == U'\\') {
                precedingBackslash = !precedingBackslash;
            } else {
                precedingBackslash = false;
            }
            keyLen++;
        }
        while (valueStart < limit) {
            c = lr->mLineBuf[valueStart];
            if (!Character::IsWhitespace(c)) {
                if (!hasSep && (c == U'=' || c == U':')) {
                    hasSep = true;
                } else {
                    break;
                }
            }
            valueStart++;
        }
        String key, value;
        FAIL_RETURN(LoadConvert(lr->mLineBuf, 0, keyLen, convtBuf, &key));
        FAIL_RETURN(LoadConvert(lr->mLineBuf, valueStart, limit - valueStart, convtBuf, &value));
        Put(CoreUtils::Box(key), CoreUtils::Box(value));

        FAIL_RETURN(lr->ReadLine(&limit));
    }
    return NOERROR;
}

ECode Properties::LoadConvert(
    /* [in] */ const Array<Char>& in,
    /* [in] */ Integer off,
    /* [in] */ Integer len,
    /* [in] */ Array<Char>& convtBuf,
    /* [out] */ String* str)
{
    if (off < 0 || len < 0 || off > in.GetLength() || len > in.GetLength() - off) {
        Logger::E("Properties", "An offset of %d and a length of %d are outside of a line of %d characters", off, len, in.GetLength());
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (convtBuf.GetLength() < len) {
        // A length over half of what an Integer holds doubles into a
        // negative one, so the product is worked out in Long.
        Long newLen = (Long)len * 2;
        if (newLen > IInteger::MAX_VALUE) {
            newLen = IInteger::MAX_VALUE;
        }
        convtBuf = Array<Char>((Integer)newLen);
        if (convtBuf.IsNull())
            return E_OUT_OF_MEMORY_ERROR;
    }
    Char aChar;
    Array<Char>& out = convtBuf;
    Integer outLen = 0;
    Integer end = off + len;

    while (off < end) {
        aChar = in[off++];
        if (aChar == U'\\') {
            // From here on the characters an escape stands for may be
            // missing from the line, so every read is checked against
            // the end of it before it is made.
            if (off >= end) {
                Logger::E("Properties", "An escape at the end of the line.");
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            aChar = in[off++];
            if (aChar == U'u') {
                // Read the xxxx: four characters that have to be there.
                if (end - off < 4) {
                    Logger::E("Properties", "Malformed \\uxxxx encoding.");
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
                }
                Integer value = 0;
                for (Integer i = 0; i < 4; i++) {
                    aChar = in[off++];
                    switch (aChar) {
                        case U'0':
                        case U'1':
                        case U'2':
                        case U'3':
                        case U'4':
                        case U'5':
                        case U'6':
                        case U'7':
                        case U'8':
                        case U'9':
                            value = (value << 4) + aChar - U'0';
                            break;
                        case U'a':
                        case U'b':
                        case U'c':
                        case U'd':
                        case U'e':
                        case U'f':
                            value = (value << 4) + 10 + aChar - U'a';
                            break;
                        case U'A':
                        case U'B':
                        case U'C':
                        case U'D':
                        case U'E':
                        case U'F':
                            value = (value << 4) + 10 + aChar - U'A';
                            break;
                        default:
                            Logger::E("Properties", "Malformed \\uxxxx encoding.");
                            return E_ILLEGAL_ARGUMENT_EXCEPTION;
                    }
                }
                // The character is the one the four digits name as a
                // whole: cutting it down to the width of a char would
                // lose everything above the low eight bits of it, and
                // sign extend the ones that are left.
                out[outLen++] = (Char)value;
            } else {
                if (aChar == U't')
                    aChar = U'\t';
                else if (aChar == U'r')
                    aChar = U'\r';
                else if (aChar == U'n')
                    aChar = U'\n';
                else if (aChar == U'f')
                    aChar = U'\f';
                out[outLen++] = aChar;
            }
        } else {
            out[outLen++] = aChar;
        }
    }
    *str = String(out, 0, outLen);
    return NOERROR;
}

#define FAIL_RETURN_SAVECONVERT(expr) \
    do {                              \
        ECode ec = expr;              \
        if (FAILED(ec))               \
            return ec;                \
    } while (0);

ECode Properties::SaveConvert(
    /* [in] */ const String& theString,
    /* [in] */ Boolean escapeSpace,
    /* [in] */ Boolean escapeUnicode,
    /* [out] */ String* out)
{
    Integer len = theString.GetLength();
    // Every character may come out as two, and a length over half of what
    // an Integer holds doubles into a negative one, so the product is
    // worked out in Long and clamped instead of overflowing.
    Long bufLen = (Long)len * 2;
    if (bufLen > IInteger::MAX_VALUE) {
        bufLen = IInteger::MAX_VALUE;
    }
    AutoPtr<IStringBuffer> outBuffer;
    ECode ec = CStringBuffer::New((Integer)bufLen, IID_IStringBuffer,
                                  (IInterface**)&outBuffer);
    if (FAILED(ec))
        return ec;

    for (Integer x = 0; x < len; x++) {
        Char aChar = theString.GetChar(x);
        // Handle common case first, selecting largest block that
        // avoids the specials below
        if ((aChar > 61) && (aChar < 127)) {
            if (aChar == U'\\') {
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                continue;
            }
            FAIL_RETURN_SAVECONVERT(outBuffer->Append(aChar));
            continue;
        }
        switch (aChar) {
            case U' ':
                if (x == 0 || escapeSpace) {
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                }
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U' '));
                break;
            case U'\t':
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U't'));
                break;
            case U'\n':
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'n'));
                break;
            case U'\r':
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'r'));
                break;
            case U'\f':
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'f'));
                break;
            case U'=':  // Fall through
            case U':':  // Fall through
            case U'#':  // Fall through
            case U'!':
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                FAIL_RETURN_SAVECONVERT(outBuffer->Append(aChar));
                break;
            default:
                if (((aChar < 0x0020) || (aChar > 0x007e)) & escapeUnicode) {
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'\\'));
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(U'u'));
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(ToHex((aChar >> 12) & 0xF)));
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(ToHex((aChar >> 8) & 0xF)));
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(ToHex((aChar >> 4) & 0xF)));
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(ToHex(aChar & 0xF)));
                } else {
                    FAIL_RETURN_SAVECONVERT(outBuffer->Append(aChar));
                }
        }
    }
    String str;
    outBuffer->ToString(str);
    *out = str;
    return NOERROR;
}

ECode Properties::WriteComments(
    /* [in] */ IBufferedWriter* bw,
    /* [in] */ const String& comments)
{
    FAIL_RETURN(IWriter::Probe(bw)->Write(String("#")));
    Integer len = comments.GetLength();
    Integer current = 0;
    Integer last = 0;
    Array<Char> uu(6);
    if (uu.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    uu[0] = U'\\';
    uu[1] = U'u';
    while (current < len) {
        Char c = comments.GetChar(current);
        if (c > 0x00ff || c == U'\n' || c == U'\r') {
            if (last != current) {
                FAIL_RETURN(IWriter::Probe(bw)->Write(comments.Substring(last, current)));
            }
            if (c > 0x00ff) {
                uu[2] = ToHex((c >> 12) & 0xf);
                uu[3] = ToHex((c >> 8) & 0xf);
                uu[4] = ToHex((c >> 4) & 0xf);
                uu[5] = ToHex(c & 0xf);
                FAIL_RETURN(IWriter::Probe(bw)->Write(String(uu)));
            } else {
                FAIL_RETURN(bw->NewLine());
                if (c == U'\r' && current != len - 1 && comments.GetChar(current + 1) == U'\n') {
                    current++;
                }
                if (current == len - 1 || (comments.GetChar(current + 1) != U'#' &&
                                           comments.GetChar(current + 1) != U'!'))
                    FAIL_RETURN(IWriter::Probe(bw)->Write(String("#")));
            }
            last = current + 1;
        }
        current++;
    }
    if (last != current) {
        FAIL_RETURN(IWriter::Probe(bw)->Write(comments.Substring(last, current)));
    }
    FAIL_RETURN(bw->NewLine());
    return NOERROR;
}

ECode Properties::Save(
    /* [in] */ IOutputStream* outstream,
    /* [in] */ const String& comments)
{
    /**
     * Deprecated in favour of Store, and answering what Store answered rather
     * than always NOERROR: a caller who is told the properties were written
     * out when nothing was written anywhere has no way of finding that out.
     */
    return Store(outstream, comments);
}

ECode Properties::Store(
    /* [in] */ IWriter* writer,
    /* [in] */ const String& comments)
{
    if (nullptr == writer) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IBufferedWriter> bw = IBufferedWriter::Probe(writer);
    if (nullptr == bw) {
        FAIL_RETURN(CBufferedWriter::New(writer, IID_IBufferedWriter, (IInterface**)&bw));
    }
    return Store0(bw, comments, false);
}

ECode Properties::Store(
    /* [in] */ IOutputStream* outstream,
    /* [in] */ const String& comments)
{
    if (nullptr == outstream) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IOutputStreamWriter> sw;
    FAIL_RETURN(COutputStreamWriter::New(outstream, String("8859_1"), IID_IOutputStreamWriter,
                                         (IInterface**)&sw));
    AutoPtr<IBufferedWriter> bw;
    FAIL_RETURN(CBufferedWriter::New(IWriter::Probe(sw), IID_IBufferedWriter, (IInterface**)&bw));
    return Store0(bw, comments, true);
}

ECode Properties::Store0(
    /* [in] */ IBufferedWriter* bw,
    /* [in] */ const String& comments,
    /* [in] */ Boolean escUnicode)
{
    if (!comments.IsNull()) {
        FAIL_RETURN(WriteComments(bw, comments));
    }
    AutoPtr<IDate> d;
    CDate::New(IID_IDate, (IInterface**)&d);
    IWriter::Probe(bw)->Write(String("#") + Object::ToString(d));
    bw->NewLine();
    {
        AutoLock lock(this);
        AutoPtr<IEnumeration> e;
        GetKeys(e);
        Boolean hasMore;
        while (e->HasMoreElements(hasMore), hasMore) {
            AutoPtr<IInterface> ko, vo;
            e->NextElement(ko);
            Get(ko, vo);
            /**
             * Only a name and a value that are strings can be written out.
             * What is not one used to be written as an empty string, which
             * hands the next reader a setting that says something it does
             * not say; java answers the whole table with a ClassCastException
             * instead, and so does this.
             */
            if (nullptr == IString::Probe(ko) || nullptr == IString::Probe(vo)) {
                return E_CLASS_CAST_EXCEPTION;
            }
            String key = CoreUtils::Unbox(ICharSequence::Probe(ko));
            String val = CoreUtils::Unbox(ICharSequence::Probe(vo));
            // The error of a conversion is answered instead of being
            // turned into an empty string that looks like a value.
            FAIL_RETURN(SaveConvert(key, true, escUnicode, &key));
            FAIL_RETURN(SaveConvert(val, false, escUnicode, &val));
            IWriter::Probe(bw)->Write(key + "=" + val);
            bw->NewLine();
        }
    }
    IWriter::Probe(bw)->Flush();
    return NOERROR;
}

ECode Properties::LoadFromXML(
    /* [in] */ IInputStream* instream)
{
    if (nullptr == instream) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(XMLUtils::Load(this, instream));
    return instream->Close();
}

ECode Properties::StoreToXML(
    /* [in] */ IOutputStream* os,
    /* [in] */ const String& comment)
{
    return StoreToXML(os, comment, String("UTF-8"));
}

ECode Properties::StoreToXML(
    /* [in] */ IOutputStream* os,
    /* [in] */ const String& comment,
    /* [in] */ const String& encoding)
{
    return XMLUtils::Save(this, os, comment, encoding);
}

ECode Properties::GetProperty(
    /* [in] */ const String& key,
    /* [out] */ String& value)
{
    AutoPtr<IInterface> oval;
    Hashtable::Get(CoreUtils::Box(key), oval);
    String sval;
    if (nullptr != IString::Probe(oval)) {
        ICharSequence::Probe(oval)->ToString(sval);
    }
    if (sval.IsNull() && nullptr != mDefaults) {
        mDefaults->GetProperty(key, sval);
    }
    value = sval;
    return NOERROR;
}

ECode Properties::GetProperty(
    /* [in] */ const String& key,
    /* [in] */ const String& defaultValue,
    /* [out] */ String& value)
{
    String val;
    GetProperty(key, val);
    value = val.IsNull() ? defaultValue : val;
    return NOERROR;
}

ECode Properties::PropertyNames(
    /* [out] */ AutoPtr<IEnumeration>& names)
{
    AutoPtr<IHashtable> h;
    FAIL_RETURN(CHashtable::New(IID_IHashtable, (IInterface**)&h));
    Enumerate(h);
    return h->GetKeys(names);
}

ECode Properties::StringPropertyNames(
    /* [out] */ AutoPtr<ISet>& names)
{
    AutoPtr<IHashtable> h;
    FAIL_RETURN(CHashtable::New(IID_IHashtable, (IInterface**)&h));
    EnumerateStringProperties(h);

    AutoPtr<ISet> keySet;
    FAIL_RETURN(h->GetKeySet(keySet));

    /**
     * The names are answered as a set of their own, and not as a view of the
     * table they were gathered in: that table is a temporary one, and a view
     * of it would outlive it and lean on a table that is no longer there.
     */
    AutoPtr<ISet> answer;
    FAIL_RETURN(CHashSet::New(ICollection::Probe(keySet), IID_ISet,
            (IInterface**)&answer));
    names = std::move(answer);
    return NOERROR;
}

ECode Properties::List(
    /* [in] */ IPrintStream* outstream)
{
    if (nullptr == outstream) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    outstream->Println(String("-- listing properties --"));
    AutoPtr<IHashtable> h;
    CHashtable::New(IID_IHashtable, (IInterface**)&h);
    Enumerate(h);
    AutoPtr<IEnumeration> e;
    h->GetKeys(e);
    Boolean hasMore;
    while (e->HasMoreElements(hasMore), hasMore) {
        AutoPtr<IInterface> okey;
        e->NextElement(okey);
        AutoPtr<IInterface> oval;
        h->Get(okey, oval);
        // As when the table is written out: a name or a value that is not a
        // string is answered with a ClassCastException and not written as one
        if (nullptr == IString::Probe(okey) || nullptr == IString::Probe(oval)) {
            return E_CLASS_CAST_EXCEPTION;
        }
        String key = CoreUtils::Unbox(ICharSequence::Probe(okey));
        String val = CoreUtils::Unbox(ICharSequence::Probe(oval));
        if (val.GetLength() > 40) {
            val = val.Substring(0, 37) + "...";
        }
        outstream->Println(key + "=" + val);
    }
    return NOERROR;
}

ECode Properties::List(
    /* [in] */ IPrintWriter* outwriter)
{
    if (nullptr == outwriter) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    outwriter->Println(String("-- listing properties --"));
    AutoPtr<IHashtable> h;
    CHashtable::New(IID_IHashtable, (IInterface**)&h);
    Enumerate(h);
    AutoPtr<IEnumeration> e;
    h->GetKeys(e);
    Boolean hasMore;
    while (e->HasMoreElements(hasMore), hasMore) {
        AutoPtr<IInterface> okey;
        e->NextElement(okey);
        AutoPtr<IInterface> oval;
        h->Get(okey, oval);
        // As when the table is written out: a name or a value that is not a
        // string is answered with a ClassCastException and not written as one
        if (nullptr == IString::Probe(okey) || nullptr == IString::Probe(oval)) {
            return E_CLASS_CAST_EXCEPTION;
        }
        String key = CoreUtils::Unbox(ICharSequence::Probe(okey));
        String val = CoreUtils::Unbox(ICharSequence::Probe(oval));
        if (val.GetLength() > 40) {
            val = val.Substring(0, 37) + "...";
        }
        outwriter->Println(key + "=" + val);
    }
    return NOERROR;
}

void Properties::Enumerate(
    /* [in] */ IHashtable* h)
{
    if (nullptr != mDefaults) {
        ((Properties*)mDefaults.Get())->Enumerate(h);
    }
    AutoPtr<IEnumeration> e;
    GetKeys(e);
    Boolean hasMore;
    while (e->HasMoreElements(hasMore), hasMore) {
        AutoPtr<IInterface> okey;
        e->NextElement(okey);
        AutoPtr<IInterface> oval;
        Get(okey, oval);
        h->Put(okey, oval);
    }
}

void Properties::EnumerateStringProperties(
    /* [in] */ IHashtable* h)
{
    if (nullptr != mDefaults) {
        ((Properties*)mDefaults.Get())->EnumerateStringProperties(h);
    }
    AutoPtr<IEnumeration> e;
    GetKeys(e);
    Boolean hasMore;
    while (e->HasMoreElements(hasMore), hasMore) {
        AutoPtr<IInterface> okey;
        e->NextElement(okey);
        AutoPtr<IInterface> oval;
        Get(okey, oval);
        if (nullptr != IString::Probe(okey) && nullptr != IString::Probe(oval)) {
            h->Put(okey, oval);
        }
    }
}

Char Properties::ToHex(
    /* [in] */ Integer nibble)
{
    static Char sHexDigit[] = {U'0', U'1', U'2', U'3', U'4', U'5', U'6', U'7',
                               U'8', U'9', U'A', U'B', U'C', U'D', U'E', U'F'};
    return sHexDigit[nibble & 0xF];
}

//-------------------------------------------------------------------

Properties::LineReader::LineReader(
    /* [in] */ IInputStream* inStream)
    : mInByteBuf(8192), mInStream(inStream)
{
}

Properties::LineReader::LineReader(
    /* [in] */ IReader* reader)
    : mInCharBuf(8192), mReader(reader)
{
}

ECode Properties::LineReader::ReadLine(
    /* [in] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    Integer len = 0;
    Char c = 0;

    Boolean skipWhiteSpace = true;
    Boolean isCommentLine = false;
    Boolean isNewLine = true;
    Boolean appendedLineBegin = false;
    Boolean precedingBackslash = false;
    Boolean skipLF = false;

    while (true) {
        if (mInOff >= mInLimit) {
            if (nullptr == mInStream) {
                FAIL_RETURN(mReader->Read(mInCharBuf, mInLimit));
            } else {
                FAIL_RETURN(mInStream->Read(mInByteBuf, mInLimit));
            }
            mInOff = 0;
            if (mInLimit <= 0) {
                if (len == 0 || isCommentLine) {
                    *number = -1;
                    return NOERROR;
                }
                if (precedingBackslash) {
                    len--;
                }
                *number = len;
                return NOERROR;
            }
        }
        if (nullptr != mInStream) {
            // The line below is equivalent to calling a
            // ISO8859-1 decoder.
            c = (Char)(0xff & mInByteBuf[mInOff++]);
        } else {
            c = mInCharBuf[mInOff++];
        }
        if (skipLF) {
            skipLF = false;
            if (c == U'\n') {
                continue;
            }
        }
        if (skipWhiteSpace) {
            if (Character::IsWhitespace(c)) {
                continue;
            }
            if (!appendedLineBegin && (c == U'\r' || c == U'\n')) {
                continue;
            }
            skipWhiteSpace = false;
            appendedLineBegin = false;
        }
        if (isNewLine) {
            isNewLine = false;
            if (c == U'#' || c == U'!') {
                isCommentLine = true;
                continue;
            }
        }

        if (c != U'\n' && c != U'\r') {
            mLineBuf[len++] = c;
            if (len == mLineBuf.GetLength()) {
                Integer newLength = mLineBuf.GetLength() * 2;
                if (newLength < 0) {
                    newLength = IInteger::MAX_VALUE;
                }
                Array<Char> buf(newLength);
                buf.Copy(0, mLineBuf, 0, mLineBuf.GetLength());
                mLineBuf = buf;
            }
            // flip the preceding backslash flag
            if (c == U'\\') {
                precedingBackslash = !precedingBackslash;
            } else {
                precedingBackslash = false;
            }
        } else {
            // reached EOL
            if (isCommentLine || len == 0) {
                isCommentLine = false;
                isNewLine = true;
                skipWhiteSpace = true;
                len = 0;
                continue;
            }
            if (mInOff >= mInLimit) {
                if (nullptr == mInStream) {
                    FAIL_RETURN(mReader->Read(mInCharBuf, mInLimit));
                } else {
                    FAIL_RETURN(mInStream->Read(mInByteBuf, mInLimit));
                }
                mInOff = 0;
                if (mInLimit <= 0) {
                    if (precedingBackslash) {
                        len--;
                    }
                    *number = len;
                    return NOERROR;
                }
            }
            if (precedingBackslash) {
                len -= 1;
                // skip the leading whitespace characters in following line
                skipWhiteSpace = true;
                appendedLineBegin = true;
                precedingBackslash = false;
                if (c == U'\r') {
                    skipLF = true;
                }
            } else {
                // The length of the line is what the caller asked for,
                // and it used to be answered as the ECode instead: the
                // caller was left with whatever its own variable held,
                // and read a line of that length out of the buffer.
                *number = len;
                return NOERROR;
            }
        }
    }
}

}  // namespace util
}  // namespace como
