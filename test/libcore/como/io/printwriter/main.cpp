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

#include "como/core/CoreUtils.h"
#include "como/core/StringUtils.h"
#include "como/core/System.h"
#include "como/util/LocaleFactory.h"
#include "como.core.IAppendable.h"
#include "como.core.ICharSequence.h"
#include "como.io.CBufferedWriter.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CPrintStream.h"
#include "como.io.CPrintWriter.h"
#include "como.io.CStringWriter.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IPrintStream.h"
#include "como.io.IPrintWriter.h"
#include "como.io.IStringWriter.h"
#include "como.io.IWriter.h"
#include "como.security.IPrivilegedAction.h"
#include "como.util.ILocale.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <limits>
#include <vector>
#include <string.h>

using namespace como;
using como::core::CoreUtils;
using como::core::IAppendable;
using como::core::ICharSequence;
using como::core::StringUtils;
using como::core::System;
using como::io::CBufferedWriter;
using como::io::CByteArrayOutputStream;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CPrintStream;
using como::io::CPrintWriter;
using como::io::CStringWriter;
using como::io::IByteArrayOutputStream;
using como::io::IFile;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IPrintStream;
using como::io::IID_IPrintWriter;
using como::io::IID_IStringWriter;
using como::io::IID_IWriter;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IPrintStream;
using como::io::IPrintWriter;
using como::io::IStringWriter;
using como::io::IWriter;
using como::util::ILocale;
using como::util::LocaleFactory;

static String TempFileName()
{
    return String("/tmp/como_printwriter_test.txt");
}

/**
 * The writer the print writer feeds. A StringWriter is used because it
 * collects everything it receives, which makes the text readable back without
 * going through a charset.
 */
struct Sink
{
    AutoPtr<IStringWriter> mSw;
    AutoPtr<IWriter> mWriter;
};

static Sink MakeSink()
{
    Sink sink;

    AutoPtr<IInterface> obj;
    if (FAILED(CStringWriter::New(IID_IStringWriter, (IInterface**)&obj))) {
        return sink;
    }

    sink.mSw = IStringWriter::Probe(obj);
    sink.mWriter = IWriter::Probe(obj);
    return sink;
}

static String Collected(Sink& sink)
{
    String text;
    EXPECT_TRUE(SUCCEEDED(sink.mSw->ToString(text)));
    return text;
}

/*
 * There is no helper emptying the sink between two calls: shrinking a
 * StringBuffer through SetLength does not take effect, the byte count ToString
 * works with is left behind. Instead of clearing one sink, the checks below
 * are made against everything the writer has printed so far.
 */

static void ExpectCollected(Sink& sink, const char* expected)
{
    EXPECT_STREQ(expected, Collected(sink).string());
}

/**
 * The writer under test seen through the faces the tests need: the printing
 * methods live on IPrintWriter, the character methods on IWriter and the
 * appending ones on IAppendable.
 */
struct UnderTest
{
    AutoPtr<IPrintWriter> mPw;
    AutoPtr<IWriter> mWriter;
    AutoPtr<IAppendable> mAppendable;

    Boolean IsNull() const
    {
        return mPw == nullptr || mWriter == nullptr || mAppendable == nullptr;
    }
};

static UnderTest MakeWriterFrom(IInterface* obj)
{
    UnderTest under;

    if (obj == nullptr) {
        return under;
    }

    under.mPw = IPrintWriter::Probe(obj);
    under.mWriter = IWriter::Probe(obj);
    under.mAppendable = IAppendable::Probe(obj);
    return under;
}

/**
 * A print writer over another writer, with auto flush left at its default.
 */
static UnderTest MakeWriter(IWriter* out)
{
    AutoPtr<IInterface> obj;
    if (FAILED(CPrintWriter::New(out, IID_IPrintWriter, (IInterface**)&obj))) {
        return UnderTest();
    }
    return MakeWriterFrom(obj);
}

/**
 * A print writer over another writer, asking for auto flush or not.
 */
static UnderTest MakeWriter(IWriter* out, Boolean autoFlush)
{
    AutoPtr<IInterface> obj;
    if (FAILED(CPrintWriter::New(
            out, autoFlush, IID_IPrintWriter, (IInterface**)&obj))) {
        return UnderTest();
    }
    return MakeWriterFrom(obj);
}

/**
 * A print writer over an output stream: the stream is wrapped in an output
 * stream writer and a buffered writer, unless it is a print stream, which is
 * kept around for CheckError.
 */
static UnderTest MakeWriterOverStream(IOutputStream* out, Boolean autoFlush)
{
    AutoPtr<IInterface> obj;
    if (FAILED(CPrintWriter::New(
            out, autoFlush, IID_IPrintWriter, (IInterface**)&obj))) {
        return UnderTest();
    }
    return MakeWriterFrom(obj);
}

/**
 * A buffered writer over the given writer, the one a print writer built with
 * auto flush pushes its text through.
 */
static AutoPtr<IWriter> MakeBuffered(IWriter* down)
{
    AutoPtr<IInterface> obj;
    if (FAILED(CBufferedWriter::New(
            down, IID_IWriter, (IInterface**)&obj))) {
        return nullptr;
    }
    return IWriter::Probe(obj);
}

/**
 * The line.separator system property, which is the separator a freshly
 * constructed writer picks up. It is hardcoded to "\n" in
 * HardcodedSystemProperties, so it is the same on every platform libcore runs
 * on. Reading it here instead of hardcoding it also keeps System's property
 * table honest: the tests below fail when it does not hold the separator.
 */
static String LineSeparator()
{
    String separator;
    System::GetProperty(String("line.separator"), separator);
    EXPECT_FALSE(separator.IsEmpty());
    return separator;
}

static Array<Char> MakeChars(const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Char> chars(length);
    for (Integer i = 0;  i < length;  i++) {
        chars[i] = (Char)text[i];
    }
    return chars;
}

/**
 * A print stream over a byte array sink, the way PrintWriter gets one when it
 * is built on an output stream.
 */
static AutoPtr<IPrintStream> MakePrintStream(AutoPtr<IByteArrayOutputStream>& bytes)
{
    AutoPtr<IPrintStream> ps;
    if (FAILED(CByteArrayOutputStream::New(
            IID_IByteArrayOutputStream, (IInterface**)&bytes))) {
        return nullptr;
    }
    if (FAILED(CPrintStream::New(
            IOutputStream::Probe(bytes), IID_IPrintStream, (IInterface**)&ps))) {
        return nullptr;
    }
    return ps;
}

static Integer ReadFileBytes(const String& fileName, Array<Byte>& buffer)
{
    buffer = Array<Byte>(64);
    if (buffer.IsNull()) {
        return -1;
    }

    AutoPtr<IInputStream> in;
    if (FAILED(CFileInputStream::New(
            fileName, IID_IInputStream, (IInterface**)&in))) {
        return -1;
    }

    Integer n = -1;
    if (FAILED(in->Read(buffer, n))) {
        return -1;
    }
    in->Close();
    return n;
}

static void DeleteTempFile()
{
    AutoPtr<IFile> file;
    if (SUCCEEDED(CFile::New(TempFileName(), IID_IFile, (IInterface**)&file))) {
        Boolean deleted = false;
        file->Delete(&deleted);
    }
}

TEST(PrintWriterTest, PrintsEveryPrimitiveType)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());
    IPrintWriter* pw = under.mPw;

    String expected;

    ASSERT_TRUE(SUCCEEDED(pw->Print(true)));
    expected += String("true");
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Print(false)));
    expected += String("false");
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->PrintChar('A')));
    expected += String("A");
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Print(42)));
    expected += String("42");
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Print((Long)1234567890123LL)));
    expected += String("1234567890123");
    ExpectCollected(sink, expected.string());

    // Float and Double go through the same conversion the rest of the library
    // uses to turn them into text.
    ASSERT_TRUE(SUCCEEDED(pw->Print(1.5f)));
    expected += StringUtils::ToString(1.5f);
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Print(2.25)));
    expected += StringUtils::ToString(2.25);
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Print(String("text"))));
    expected += String("text");
    ExpectCollected(sink, expected.string());

    Array<Char> chars = MakeChars("chars");
    ASSERT_TRUE(SUCCEEDED(pw->Print(chars)));
    expected += String("chars");
    ExpectCollected(sink, expected.string());
}

TEST(PrintWriterTest, PrintsNullLiterals)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());

    // A null String and a null object both print the four letters.
    ASSERT_TRUE(SUCCEEDED(under.mPw->Print(String())));
    ExpectCollected(sink, "null");

    ASSERT_TRUE(SUCCEEDED(under.mPw->Print((IInterface*)nullptr)));
    ExpectCollected(sink, "nullnull");
}

TEST(PrintWriterTest, PrintsObjectsThroughTheirToString)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());

    // A boxed value is a COMO object, so Print(IInterface*) asks it for its
    // own text instead of taking any of the primitive shortcuts.
    ASSERT_TRUE(SUCCEEDED(under.mPw->Print(CoreUtils::Box(7))));
    ExpectCollected(sink, "7");
}

TEST(PrintWriterTest, PrintlnAddsTheLineSeparator)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());
    IPrintWriter* pw = under.mPw;

    String sep = LineSeparator();
    ASSERT_FALSE(sep.IsEmpty());

    String expected;

    // Println() on its own brings nothing but the platform separator.
    ASSERT_TRUE(SUCCEEDED(pw->Println()));
    expected += sep;
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Println(String("line"))));
    expected += String("line") + sep;
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Println(42)));
    expected += String("42") + sep;
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->PrintCharln('x')));
    expected += String("x") + sep;
    ExpectCollected(sink, expected.string());

    // Println(IInterface*) is what the stack trace machinery is built on.
    ASSERT_TRUE(SUCCEEDED(pw->Println(CoreUtils::Box(9))));
    expected += String("9") + sep;
    ExpectCollected(sink, expected.string());
}

TEST(PrintWriterTest, WriteOverloadsReachTheWriter)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());
    IWriter* writer = under.mWriter;

    ASSERT_TRUE(SUCCEEDED(writer->Write((Integer)'a')));
    ASSERT_TRUE(SUCCEEDED(writer->Write(String("bcd"))));
    ExpectCollected(sink, "abcd");

    Array<Char> buffer = MakeChars("xefy");
    ASSERT_TRUE(SUCCEEDED(writer->Write(buffer)));
    ExpectCollected(sink, "abcdxefy");

    ASSERT_TRUE(SUCCEEDED(writer->Write(buffer, 1, 2)));
    ExpectCollected(sink, "abcdxefyef");

    ASSERT_TRUE(SUCCEEDED(writer->Write(String("0123456"), 2, 3)));
    ExpectCollected(sink, "abcdxefyef234");
}

TEST(PrintWriterTest, AppendsCharSequences)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());
    IAppendable* appender = under.mAppendable;

    AutoPtr<ICharSequence> csq = CoreUtils::Box(String("abcdef"));

    ASSERT_TRUE(SUCCEEDED(appender->Append(csq)));
    ExpectCollected(sink, "abcdef");

    ASSERT_TRUE(SUCCEEDED(appender->Append(csq, 1, 4)));
    ExpectCollected(sink, "abcdefbcd");

    ASSERT_TRUE(SUCCEEDED(appender->Append('Z')));
    ExpectCollected(sink, "abcdefbcdZ");

    // A null sequence appends the same four letters printing a null would.
    ASSERT_TRUE(SUCCEEDED(appender->Append((ICharSequence*)nullptr)));
    ExpectCollected(sink, "abcdefbcdZnull");
}

TEST(PrintWriterTest, AutoFlushOnlyHappensOnNewLine)
{
    // With auto flush off the characters stay in the buffer of the writer
    // below, newline or not.
    Sink quietSink = MakeSink();
    ASSERT_TRUE(quietSink.mSw != nullptr);
    AutoPtr<IWriter> quietBuffered = MakeBuffered(quietSink.mWriter);
    ASSERT_TRUE(quietBuffered != nullptr);

    UnderTest quiet = MakeWriter(quietBuffered, false);
    ASSERT_FALSE(quiet.IsNull());
    ASSERT_TRUE(SUCCEEDED(quiet.mPw->Println(String("quiet"))));
    EXPECT_TRUE(Collected(quietSink).IsEmpty());
    ASSERT_TRUE(SUCCEEDED(quietBuffered->Flush()));
    ExpectCollected(quietSink, "quiet\n");

    // With auto flush on it is the newline that pushes the text through.
    Sink loudSink = MakeSink();
    ASSERT_TRUE(loudSink.mSw != nullptr);
    AutoPtr<IWriter> loudBuffered = MakeBuffered(loudSink.mWriter);
    ASSERT_TRUE(loudBuffered != nullptr);

    UnderTest loud = MakeWriter(loudBuffered, true);
    ASSERT_FALSE(loud.IsNull());
    ASSERT_TRUE(SUCCEEDED(loud.mPw->Print(String("loud"))));
    EXPECT_TRUE(Collected(loudSink).IsEmpty());

    ASSERT_TRUE(SUCCEEDED(loud.mPw->Println()));
    ExpectCollected(loudSink, "loud\n");
}

TEST(PrintWriterTest, ErrorsAreSwallowedAndCheckErrorReports)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());

    Boolean hasErrors = true;
    ASSERT_TRUE(SUCCEEDED(under.mPw->CheckError(hasErrors)));
    EXPECT_FALSE(hasErrors);

    ASSERT_TRUE(SUCCEEDED(under.mPw->Print(String("kept"))));
    ExpectCollected(sink, "kept");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));

    // Everything printed after the close is swallowed, and no error travels
    // back to the caller: CheckError is the only way to learn about it.
    ASSERT_TRUE(SUCCEEDED(under.mPw->Print(String("lost"))));
    ASSERT_TRUE(SUCCEEDED(under.mPw->Print(42)));
    ExpectCollected(sink, "kept");

    ASSERT_TRUE(SUCCEEDED(under.mPw->CheckError(hasErrors)));
    EXPECT_TRUE(hasErrors);

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));
}

TEST(PrintWriterTest, CheckErrorDelegatesToANestedPrintWriter)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);

    UnderTest inner = MakeWriter(sink.mWriter);
    ASSERT_FALSE(inner.IsNull());
    UnderTest outer = MakeWriter(inner.mWriter);
    ASSERT_FALSE(outer.IsNull());

    // Closing the inner writer makes it remember every further failure.
    ASSERT_TRUE(SUCCEEDED(inner.mWriter->Close()));
    ASSERT_TRUE(SUCCEEDED(inner.mPw->Print(String("boom"))));

    // The outer writer has nothing of its own to report, it asks the inner one.
    Boolean hasErrors = false;
    ASSERT_TRUE(SUCCEEDED(outer.mPw->CheckError(hasErrors)));
    EXPECT_TRUE(hasErrors);
}

TEST(PrintWriterTest, CheckErrorDelegatesToAPrintStream)
{
    AutoPtr<IByteArrayOutputStream> bytes;
    AutoPtr<IPrintStream> ps = MakePrintStream(bytes);
    ASSERT_TRUE(ps != nullptr);
    AutoPtr<IOutputStream> asStream = IOutputStream::Probe(ps);
    ASSERT_TRUE(asStream != nullptr);

    // A print writer built on a print stream keeps it around, just to ask it
    // for its error state later on.
    UnderTest under = MakeWriterOverStream(asStream, false);
    ASSERT_FALSE(under.IsNull());

    Boolean hasErrors = true;
    ASSERT_TRUE(SUCCEEDED(under.mPw->CheckError(hasErrors)));
    EXPECT_FALSE(hasErrors);

    ASSERT_TRUE(SUCCEEDED(asStream->Close()));
    ASSERT_TRUE(SUCCEEDED(under.mPw->Print(String("boom"))));

    ASSERT_TRUE(SUCCEEDED(under.mPw->CheckError(hasErrors)));
    EXPECT_TRUE(hasErrors);
}

TEST(PrintWriterTest, FormatAndPrintf)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mSw != nullptr);
    UnderTest under = MakeWriter(sink.mWriter);
    ASSERT_FALSE(under.IsNull());
    IPrintWriter* pw = under.mPw;

    Array<IInterface*> args{ CoreUtils::Box(42) };

    String expected;

    ASSERT_TRUE(SUCCEEDED(pw->Printf(String("value=%d"), &args)));
    expected += String("value=42");
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Format(String("%d"), &args)));
    expected += String("42");
    ExpectCollected(sink, expected.string());

    // The locale aware variants take the same text apart.
    AutoPtr<ILocale> locale;
    ASSERT_TRUE(SUCCEEDED(LocaleFactory::GetDefault(&locale)));
    ASSERT_TRUE(locale != nullptr);

    ASSERT_TRUE(SUCCEEDED(pw->Printf(locale, String("value=%d"), &args)));
    expected += String("value=42");
    ExpectCollected(sink, expected.string());

    ASSERT_TRUE(SUCCEEDED(pw->Format(locale, String("%d"), &args)));
    expected += String("42");
    ExpectCollected(sink, expected.string());
}

TEST(PrintWriterTest, FileNameConstructorWritesTheFile)
{
    DeleteTempFile();
    {
        AutoPtr<IPrintWriter> pw;
        ASSERT_TRUE(SUCCEEDED(CPrintWriter::New(
                TempFileName(), IID_IPrintWriter, (IInterface**)&pw)));
        AutoPtr<IWriter> closer = IWriter::Probe(pw);
        ASSERT_TRUE(closer != nullptr);

        ASSERT_TRUE(SUCCEEDED(pw->Print(String("hello world"))));
        ASSERT_TRUE(SUCCEEDED(closer->Close()));
    }

    Array<Byte> bytes;
    Integer n = ReadFileBytes(TempFileName(), bytes);
    ASSERT_EQ(11, n);
    EXPECT_STREQ("hello world", String(bytes, 0, n).string());

    DeleteTempFile();
}

// ---------------------------------------------------------------------------
// What the Android source of java.io.PrintWriter answers, asked of this one.
//
// Every line of every table below was asked of /home/xilong/hd8t/tmp/jprobe/
// and9/java/io/PrintWriter.java - the Android source taken out of its package,
// compiled on its own and asked through PS29.java - and is written down here
// the way it answered. What is asked of it goes over these lines: what each
// value is printed as, what it is printed on a line of its own as, when a
// writer that is told to flush itself does so, what is written after the
// writer is closed, and what append adds.
//
// The second and third of those are where the two differ from the stream:
// a writer that flushes itself does it at the end of a line it prints, and
// never because a newline happens to stand in what is written - a stream
// does both the other way round.
// ---------------------------------------------------------------------------

/** The text as it is written in a table: a backslash stands for the one after it. */
static String Unescaped(const String& s)
{
    std::string one;
    for (Integer i = 0;  i < s.GetLength();  i++) {
        Char c = s.GetChar(i);
        if (c == 0x5C) {
            i++;
            if (i >= s.GetLength()) {
                break;
            }
            c = s.GetChar(i);
            if (c == U'n') c = 0x0A;
            else if (c == U'r') c = 0x0D;
            else if (c == U't') c = 0x09;
            else if (c == U'0') c = 0x01;
        }
        if (c > 0x7F) {
            char utf8[4];
            int n = 0;
            if (c < 0x800) {
                utf8[n++] = (char)(0xC0 | (c >> 6));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            else {
                utf8[n++] = (char)(0xE0 | (c >> 12));
                utf8[n++] = (char)(0x80 | ((c >> 6) & 0x3F));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            one.append(utf8, n);
        }
        else {
            one += (char)c;
        }
    }
    return String(one.c_str());
}

/** The same text the other way round, so that it can be stood for in a table. */
static String Escaped(const String& s)
{
    std::string one;
    for (Integer i = 0;  i < s.GetLength();  i++) {
        Char c = s.GetChar(i);
        if ((c == 0x5C) || (c == 0x0A) || (c == 0x0D) || (c == 0x09) || (c == 0x01)) {
            one += (char)0x5C;
            if (c == 0x0A) c = U'n';
            else if (c == 0x0D) c = U'r';
            else if (c == 0x09) c = U't';
            else if (c == 0x01) c = U'0';
        }
        if (c > 0x7F) {
            char utf8[4];
            int n = 0;
            if (c < 0x800) {
                utf8[n++] = (char)(0xC0 | (c >> 6));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            else {
                utf8[n++] = (char)(0xE0 | (c >> 12));
                utf8[n++] = (char)(0x80 | ((c >> 6) & 0x3F));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            one.append(utf8, n);
        }
        else {
            one += (char)c;
        }
    }
    return String(one.c_str());
}

/** The pieces a line of the table holds, one behind the other. */
static std::vector<String> PiecesOf(const String& s)
{
    std::vector<String> pieces;
    std::string one;
    for (Integer i = 0;  i < s.GetLength();  i++) {
        Char c = s.GetChar(i);
        if (c == 0x01) {
            pieces.push_back(String(one.c_str()));
            one.clear();
        }
        else {
            one += (char)c;
        }
    }
    pieces.push_back(String(one.c_str()));
    return pieces;
}

static Float AFloatOf(const char* value)
{
    if (strcmp(value, "NaN") == 0) return std::numeric_limits<Float>::quiet_NaN();
    if (strcmp(value, "Infinity") == 0) return std::numeric_limits<Float>::infinity();
    if (strcmp(value, "-Infinity") == 0) return -std::numeric_limits<Float>::infinity();
    return (Float)strtof(value, nullptr);
}

static Double ADoubleOf(const char* value)
{
    if (strcmp(value, "NaN") == 0) return std::numeric_limits<Double>::quiet_NaN();
    if (strcmp(value, "Infinity") == 0) return std::numeric_limits<Double>::infinity();
    if (strcmp(value, "-Infinity") == 0) return -std::numeric_limits<Double>::infinity();
    return (Double)strtod(value, nullptr);
}

/** Prints or prints a line of one specimen of the table, the way it is named there. */
static Boolean PrintOne(
    /* [in] */ IPrintWriter* pw,
    /* [in] */ const char* kind,
    /* [in] */ const char* value,
    /* [in] */ Boolean line)
{
    String text = (value[0] == U'~') ? String() : String(Unescaped(String(value)));
    if (strcmp(kind, "b") == 0) {
        Boolean b = (strcmp(value, "true") == 0);
        return SUCCEEDED(line ? pw->Println(b) : pw->Print(b));
    }
    if (strcmp(kind, "c") == 0) {
        Char c = (Char)strtol(value, nullptr, 16);
        return SUCCEEDED(line ? pw->PrintCharln(c) : pw->PrintChar(c));
    }
    if (strcmp(kind, "i") == 0) {
        Integer i = (Integer)strtoll(value, nullptr, 10);
        return SUCCEEDED(line ? pw->Println(i) : pw->Print(i));
    }
    if (strcmp(kind, "l") == 0) {
        Long l = (Long)strtoll(value, nullptr, 10);
        return SUCCEEDED(line ? pw->Println(l) : pw->Print(l));
    }
    if (strcmp(kind, "f") == 0) {
        Float f = AFloatOf(value);
        return SUCCEEDED(line ? pw->Println(f) : pw->Print(f));
    }
    if (strcmp(kind, "d") == 0) {
        Double d = ADoubleOf(value);
        return SUCCEEDED(line ? pw->Println(d) : pw->Print(d));
    }
    if (strcmp(kind, "s") == 0) {
        return SUCCEEDED(line ? pw->Println(text) : pw->Print(text));
    }
    if (strcmp(kind, "a") == 0) {
        Array<Char> chars(text.GetLength());
        for (Integer i = 0;  i < text.GetLength();  i++) {
            chars.Set(i, text.GetChar(i));
        }
        if (line) {
            return SUCCEEDED(pw->Print(chars)) && SUCCEEDED(pw->Println());
        }
        return SUCCEEDED(pw->Print(chars));
    }
    if (strcmp(kind, "on") == 0) {
        AutoPtr<IInterface> nothing;
        return SUCCEEDED(line ? pw->Println(nothing) : pw->Print(nothing));
    }
    if (strcmp(kind, "oi") == 0) {
        AutoPtr<IInterface> o = CoreUtils::Box((Integer)strtoll(value, nullptr, 10));
        return SUCCEEDED(line ? pw->Println(o) : pw->Print(o));
    }
    if (strcmp(kind, "os") == 0) {
        AutoPtr<IInterface> o = CoreUtils::Box(text);
        return SUCCEEDED(line ? pw->Println(o) : pw->Print(o));
    }
    return false;
}

/** Does one thing a table asks for, the way it is named there. */
static Boolean CallOne(
    /* [in] */ UnderTest& under,
    /* [in] */ const String& call)
{
    Integer at = call.IndexOf(U':');
    String name = (at < 0) ? call : call.Substring(0, at);
    String arg = (at < 0) ? String() : Unescaped(call.Substring(at + 1,
            call.GetLength()));
    if (name.Equals(String("w"))) {
        return SUCCEEDED(under.mWriter->Write(arg));
    }
    if (name.Equals(String("wa"))) {
        Array<Char> chars(arg.GetLength());
        for (Integer i = 0;  i < arg.GetLength();  i++) {
            chars.Set(i, arg.GetChar(i));
        }
        return SUCCEEDED(under.mWriter->Write(chars));
    }
    if (name.Equals(String("wc"))) {
        return SUCCEEDED(under.mWriter->Write(
                (Integer)strtol(arg.string(), nullptr, 16)));
    }
    if (name.Equals(String("ws"))) {
        return SUCCEEDED(under.mPw->Print(arg));
    }
    if (name.Equals(String("wl"))) {
        return SUCCEEDED(under.mPw->Println(arg));
    }
    if (name.Equals(String("n"))) {
        return SUCCEEDED(under.mPw->Println());
    }
    if (name.Equals(String("i"))) {
        return SUCCEEDED(under.mPw->Print((Integer)strtoll(arg.string(), nullptr, 10)));
    }
    if (name.Equals(String("il"))) {
        return SUCCEEDED(under.mPw->Println((Integer)strtoll(arg.string(), nullptr, 10)));
    }
    if (name.Equals(String("cl"))) {
        return SUCCEEDED(under.mPw->PrintChar(arg.GetChar(0)));
    }
    if (name.Equals(String("cn"))) {
        return SUCCEEDED(under.mPw->PrintCharln(arg.GetChar(0)));
    }
    if (name.Equals(String("ap"))) {
        AutoPtr<ICharSequence> csq = ICharSequence::Probe(CoreUtils::Box(arg));
        return SUCCEEDED(under.mAppendable->Append(csq));
    }
    if (name.Equals(String("ce"))) {
        Boolean hasError = false;
        return SUCCEEDED(under.mPw->CheckError(hasError));
    }
    if (name.Equals(String("fl"))) {
        return SUCCEEDED(under.mWriter->Flush());
    }
    return false;
}

/** The pieces of a call, one behind the other. */
static std::vector<String> PartsOf(const String& s)
{
    std::vector<String> parts;
    String rest = s;
    while (true) {
        Integer at = rest.IndexOf(U':');
        if (at < 0) {
            parts.push_back(rest);
            break;
        }
        parts.push_back(rest.Substring(0, at));
        rest = rest.Substring(at + 1, rest.GetLength());
    }
    return parts;
}

/** Asks one thing that may be refused, the way it is named there. */
static ECode AskOne(
    /* [in] */ UnderTest& under,
    /* [in] */ const String& call)
{
    std::vector<String> parts = PartsOf(call);
    String name = parts.empty() ? String() : parts[0];
    String text = (parts.size() > 1) && !parts[1].Equals(String("~"))
            ? Unescaped(parts[1]) : String();
    /* An array that is not there is one that was never given room: asking
       for room for none of them is an array with none in it, which is
       another thing and is written as it stands. */
    Array<Char> chars;
    if (!text.IsNull()) {
        chars = Array<Char>(text.GetLength());
        for (Integer i = 0;  i < text.GetLength();  i++) {
            chars.Set(i, text.GetChar(i));
        }
    }
    if (name.Equals(String("w"))) {
        return under.mWriter->Write(text);
    }
    if (name.Equals(String("wa"))) {
        return under.mWriter->Write(chars);
    }
    if (name.Equals(String("a"))) {
        return under.mPw->Print(chars);
    }
    if (name.Equals(String("al"))) {
        return under.mPw->Println(chars);
    }
    if (name.Equals(String("ws"))) {
        return under.mPw->Print(text);
    }
    if (name.Equals(String("wsl"))) {
        return under.mPw->Println(text);
    }
    if (name.Equals(String("ap"))) {
        AutoPtr<ICharSequence> csq;
        if (!text.IsNull()) {
            csq = ICharSequence::Probe(CoreUtils::Box(text));
        }
        return under.mAppendable->Append(csq);
    }
    if (name.Equals(String("ar")) && parts.size() > 3) {
        Integer off = (Integer)strtol(parts[2].string(), nullptr, 10);
        Integer len = (Integer)strtol(parts[3].string(), nullptr, 10);
        return under.mWriter->Write(chars, off, len);
    }
    if (name.Equals(String("wr")) && parts.size() > 3) {
        Integer off = (Integer)strtol(parts[2].string(), nullptr, 10);
        Integer len = (Integer)strtol(parts[3].string(), nullptr, 10);
        return under.mWriter->Write(text, off, len);
    }
    return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
}

/** One value, and what printing it writes. */
struct PrintedCase
{
    const char* kind;
    const char* value;
    const char* text;
};

static const PrintedCase PRINTED[] = {
    { "b", "true", "true" },
    { "b", "false", "false" },
    { "c", "61", "a" },
    { "c", "5a", "Z" },
    { "c", "20", " " },
    { "c", "09", "\\t" },
    { "c", "0a", "\\n" },
    { "c", "e9", "é" },
    { "c", "4e2d", "中" },
    { "i", "0", "0" },
    { "i", "1", "1" },
    { "i", "-1", "-1" },
    { "i", "2147483647", "2147483647" },
    { "i", "-2147483648", "-2147483648" },
    { "i", "1000000", "1000000" },
    { "l", "0", "0" },
    { "l", "1", "1" },
    { "l", "-1", "-1" },
    { "l", "9223372036854775807", "9223372036854775807" },
    { "l", "-9223372036854775808", "-9223372036854775808" },
    { "l", "123456789012345", "123456789012345" },
    { "f", "0.0", "0.0" },
    { "f", "-0.0", "-0.0" },
    { "f", "1.0", "1.0" },
    { "f", "1.5", "1.5" },
    { "f", "-1.5", "-1.5" },
    { "f", "0.1", "0.1" },
    { "f", "1.0E10", "1.0E10" },
    { "f", "3.4028235E38", "3.4028235E38" },
    { "f", "1.4E-45", "1.4E-45" },
    { "f", "NaN", "NaN" },
    { "f", "Infinity", "Infinity" },
    { "f", "-Infinity", "-Infinity" },
    { "d", "0.0", "0.0" },
    { "d", "-0.0", "-0.0" },
    { "d", "1.0", "1.0" },
    { "d", "1.5", "1.5" },
    { "d", "-1.5", "-1.5" },
    { "d", "0.1", "0.1" },
    { "d", "1.0E10", "1.0E10" },
    { "d", "4.9E-324", "4.9E-324" },
    { "d", "1.7976931348623157E308", "1.7976931348623157E308" },
    { "d", "NaN", "NaN" },
    { "d", "Infinity", "Infinity" },
    { "d", "-Infinity", "-Infinity" },
    { "s", "", "" },
    { "s", "abc", "abc" },
    { "s", "a b", "a b" },
    { "s", "中文", "中文" },
    { "s", "a\\tb", "a\\tb" },
    { "s", "a\\nb", "a\\nb" },
    { "s", "a\\\\b", "a\\\\b" },
    { "s", "a\"b", "a\"b" },
    { "s", "null", "null" },
    { "s", "~", "null" },
    { "a", "", "" },
    { "a", "abc", "abc" },
    { "a", "a b", "a b" },
    { "a", "中文", "中文" },
    { "a", "a\\tb", "a\\tb" },
    { "a", "a\\nb", "a\\nb" },
    { "a", "a\\\\b", "a\\\\b" },
    { "a", "a\"b", "a\"b" },
    { "a", "null", "null" },
    { "on", "~", "null" },
    { "oi", "0", "0" },
    { "oi", "-1", "-1" },
    { "oi", "2147483647", "2147483647" },
    { "oi", "-2147483648", "-2147483648" },
    { "os", "abc", "abc" },
};

/** One value, and what printing a line of it writes. */
struct OnALineCase
{
    const char* kind;
    const char* value;
    const char* text;
};

static const OnALineCase ON_A_LINE[] = {
    { "b", "true", "true\\n" },
    { "b", "false", "false\\n" },
    { "c", "61", "a\\n" },
    { "c", "5a", "Z\\n" },
    { "c", "20", " \\n" },
    { "c", "09", "\\t\\n" },
    { "c", "0a", "\\n\\n" },
    { "c", "e9", "é\\n" },
    { "c", "4e2d", "中\\n" },
    { "i", "0", "0\\n" },
    { "i", "1", "1\\n" },
    { "i", "-1", "-1\\n" },
    { "i", "2147483647", "2147483647\\n" },
    { "i", "-2147483648", "-2147483648\\n" },
    { "i", "1000000", "1000000\\n" },
    { "l", "0", "0\\n" },
    { "l", "1", "1\\n" },
    { "l", "-1", "-1\\n" },
    { "l", "9223372036854775807", "9223372036854775807\\n" },
    { "l", "-9223372036854775808", "-9223372036854775808\\n" },
    { "l", "123456789012345", "123456789012345\\n" },
    { "f", "0.0", "0.0\\n" },
    { "f", "-0.0", "-0.0\\n" },
    { "f", "1.0", "1.0\\n" },
    { "f", "1.5", "1.5\\n" },
    { "f", "-1.5", "-1.5\\n" },
    { "f", "0.1", "0.1\\n" },
    { "f", "1.0E10", "1.0E10\\n" },
    { "f", "3.4028235E38", "3.4028235E38\\n" },
    { "f", "1.4E-45", "1.4E-45\\n" },
    { "f", "NaN", "NaN\\n" },
    { "f", "Infinity", "Infinity\\n" },
    { "f", "-Infinity", "-Infinity\\n" },
    { "d", "0.0", "0.0\\n" },
    { "d", "-0.0", "-0.0\\n" },
    { "d", "1.0", "1.0\\n" },
    { "d", "1.5", "1.5\\n" },
    { "d", "-1.5", "-1.5\\n" },
    { "d", "0.1", "0.1\\n" },
    { "d", "1.0E10", "1.0E10\\n" },
    { "d", "4.9E-324", "4.9E-324\\n" },
    { "d", "1.7976931348623157E308", "1.7976931348623157E308\\n" },
    { "d", "NaN", "NaN\\n" },
    { "d", "Infinity", "Infinity\\n" },
    { "d", "-Infinity", "-Infinity\\n" },
    { "s", "", "\\n" },
    { "s", "abc", "abc\\n" },
    { "s", "a b", "a b\\n" },
    { "s", "中文", "中文\\n" },
    { "s", "a\\tb", "a\\tb\\n" },
    { "s", "a\\nb", "a\\nb\\n" },
    { "s", "a\\\\b", "a\\\\b\\n" },
    { "s", "a\"b", "a\"b\\n" },
    { "s", "null", "null\\n" },
    { "s", "~", "null\\n" },
    { "a", "", "\\n" },
    { "a", "abc", "abc\\n" },
    { "a", "a b", "a b\\n" },
    { "a", "中文", "中文\\n" },
    { "a", "a\\tb", "a\\tb\\n" },
    { "a", "a\\nb", "a\\nb\\n" },
    { "a", "a\\\\b", "a\\\\b\\n" },
    { "a", "a\"b", "a\"b\\n" },
    { "a", "null", "null\\n" },
    { "on", "~", "null\\n" },
    { "oi", "0", "0\\n" },
    { "oi", "-1", "-1\\n" },
    { "oi", "2147483647", "2147483647\\n" },
    { "oi", "-2147483648", "-2147483648\\n" },
    { "os", "abc", "abc\\n" },
};

/** A writer in front of the sink that holds what it is given until it is flushed. */
struct FlushedCase
{
    Boolean autoFlush;
    const char* calls;
    const char* sizes;
};

static const FlushedCase FLUSHED[] = {
    { false, "ws:abc\\0wl:abc\\0n\\0w:a\\nb\\0ap:xy\\0ce\\0fl", "0,0,0,0,0,13,13" },
    { true, "ws:abc\\0w:a\\nb\\0wc:0a\\0wl:abc\\0n\\0ap:xy\\0i:5\\0il:5\\0cn:61\\0ce\\0fl", "0,0,0,11,12,12,12,17,19,19,19" },
};

/** A writer built on a stream, and how much has reached the stream after each call. */
struct OverStreamCase
{
    Boolean autoFlush;
    const char* calls;
    const char* sizes;
};

static const OverStreamCase OVER_A_STREAM[] = {
    { false, "ws:abc\\0wl:abc\\0n\\0w:a\\nb\\0ce\\0fl", "0,0,0,0,11,11" },
    { true, "ws:abc\\0wl:abc\\0n\\0w:a\\nb\\0ce\\0fl", "0,7,8,8,11,11" },
};

/** One thing asked of a writer that has been closed. */
struct ClosedCase
{
    const char* call;
    const char* text;
    Boolean errors;
};

static const ClosedCase AFTER_CLOSED[] = {
    { "ws:x", "before", true },
    { "wl:x", "before", true },
    { "n", "before", true },
    { "w:x", "before", true },
    { "wc:61", "before", true },
    { "ap:x", "before", true },
    { "fl", "before", true },
    { "cl:61", "before", true },
    { "i:7", "before", true },
};

/** One thing appended, and what it adds. */
struct AppendedCase
{
    const char* kind;
    const char* value;
    const char* text;
};

static const AppendedCase APPENDED[] = {
    { "csq", "abcdef", "abcdef" },
    { "csq", "", "" },
    { "csq", "中文", "中文" },
    { "csq", "a\\nb", "a\\nb" },
    { "sub", "abcdef", "bcd" },
    { "sub", "中文ab", "文ab" },
    { "sub", "a\\nbc", "\\nbc" },
    { "char", "5a", "Z" },
    { "char", "20", " " },
    { "char", "4e2d", "中" },
    { "csq", "~", "null" },
    { "sub", "~", "ull" },
};

/** One thing asked of a writer, and whether it is refused or written. */
struct RefusedCase
{
    const char* call;
    const char* answer;
};

static const RefusedCase REFUSED[] = {
    { "w:~", "NullPointerException" },
    { "wa:~", "NullPointerException" },
    { "a:~", "NullPointerException" },
    { "al:~", "NullPointerException" },
    { "ws:~", "ok:null" },
    { "wsl:~", "ok:null\\n" },
    { "ap:~", "ok:null" },
    { "wr:abcdef:1:9", "StringIndexOutOfBoundsException" },
    { "wr:abcdef:-1:2", "StringIndexOutOfBoundsException" },
    { "wr:abcdef:3:20", "StringIndexOutOfBoundsException" },
    { "wr:abcdef:2:4", "ok:cdef" },
    { "ar:abcdef:1:9", "IndexOutOfBoundsException" },
    { "ar:abcdef:-1:2", "IndexOutOfBoundsException" },
    { "ar:abcdef:2:4", "ok:cdef" },
};

TEST(PrintWriterTest, WhatEveryValueIsPrintedAs)
{
    for (const PrintedCase& c : PRINTED) {
        Sink sink = MakeSink();
        ASSERT_TRUE(sink.mSw != nullptr);
        UnderTest under = MakeWriter(sink.mWriter);
        ASSERT_FALSE(under.IsNull());
        EXPECT_TRUE(PrintOne(under.mPw, c.kind, c.value, false))
                << c.kind << " / " << c.value;
        EXPECT_TRUE(SUCCEEDED(under.mWriter->Flush()));
        EXPECT_STREQ(c.text, Escaped(Collected(sink)).string())
                << c.kind << " / " << c.value;
    }
}

TEST(PrintWriterTest, WhatEveryValueIsPrintedOnALineOfItsOwnAs)
{
    for (const OnALineCase& c : ON_A_LINE) {
        Sink sink = MakeSink();
        ASSERT_TRUE(sink.mSw != nullptr);
        UnderTest under = MakeWriter(sink.mWriter);
        ASSERT_FALSE(under.IsNull());
        EXPECT_TRUE(PrintOne(under.mPw, c.kind, c.value, true))
                << c.kind << " / " << c.value;
        EXPECT_TRUE(SUCCEEDED(under.mWriter->Flush()));
        EXPECT_STREQ(c.text, Escaped(Collected(sink)).string())
                << c.kind << " / " << c.value;
    }
}

/**
 * A writer with a buffer of its own in front of the sink: nothing reaches
 * the sink except by being flushed out of that buffer, so what is asked
 * here is exactly when the writer flushes itself. The answer of the source
 * this is taken from is that a line it prints is flushed and nothing else
 * is - not the writing of a newline, which is what a print stream does.
 */
TEST(PrintWriterTest, WhenAWriterThatIsToldToFlushItselfDoes)
{
    for (const FlushedCase& c : FLUSHED) {
        Sink sink = MakeSink();
        ASSERT_TRUE(sink.mSw != nullptr);
        AutoPtr<IWriter> buffered = MakeBuffered(sink.mWriter);
        ASSERT_TRUE(buffered != nullptr);
        UnderTest under = MakeWriter(buffered, c.autoFlush);
        ASSERT_FALSE(under.IsNull());
        std::vector<String> calls = PiecesOf(String(Unescaped(String(c.calls))));
        std::string seen;
        for (size_t i = 0;  i < calls.size();  i++) {
            EXPECT_TRUE(CallOne(under, calls[i])) << c.calls;
            if (i > 0) {
                seen += ',';
            }
            seen += std::to_string(Collected(sink).GetLength());
        }
        EXPECT_STREQ(c.sizes, seen.c_str())
                << c.autoFlush << " / " << c.calls;
    }
}

/**
 * The same question asked of a writer that was built on a stream: the text
 * has to be pushed out of a buffered writer and out of the writer that
 * turns it into bytes before a byte of it stands in the stream.
 */
TEST(PrintWriterTest, WhatAWriterBuiltOnAStreamPushesThrough)
{
    for (const OverStreamCase& c : OVER_A_STREAM) {
        AutoPtr<IByteArrayOutputStream> bytes;
        ASSERT_TRUE(SUCCEEDED(CByteArrayOutputStream::New(
                IID_IByteArrayOutputStream, (IInterface**)&bytes)));
        UnderTest under = MakeWriterOverStream(IOutputStream::Probe(bytes), c.autoFlush);
        ASSERT_FALSE(under.IsNull());
        std::vector<String> calls = PiecesOf(String(Unescaped(String(c.calls))));
        std::string seen;
        for (size_t i = 0;  i < calls.size();  i++) {
            EXPECT_TRUE(CallOne(under, calls[i])) << c.calls;
            Integer size = -1;
            EXPECT_TRUE(SUCCEEDED(bytes->GetSize(size)));
            if (i > 0) {
                seen += ',';
            }
            seen += std::to_string(size);
        }
        EXPECT_STREQ(c.sizes, seen.c_str())
                << c.autoFlush << " / " << c.calls;
    }
}

TEST(PrintWriterTest, WhatIsWrittenAfterTheWriterIsClosed)
{
    for (const ClosedCase& c : AFTER_CLOSED) {
        Sink sink = MakeSink();
        ASSERT_TRUE(sink.mSw != nullptr);
        UnderTest under = MakeWriter(sink.mWriter);
        ASSERT_FALSE(under.IsNull());
        EXPECT_TRUE(SUCCEEDED(under.mPw->Print(String("before"))));
        EXPECT_TRUE(SUCCEEDED(under.mWriter->Flush()));
        EXPECT_TRUE(SUCCEEDED(under.mWriter->Close()));
        EXPECT_TRUE(CallOne(under, String(Unescaped(String(c.call)))));
        Boolean hasError = false;
        EXPECT_TRUE(SUCCEEDED(under.mPw->CheckError(hasError)));
        EXPECT_STREQ(c.text, Escaped(Collected(sink)).string()) << c.call;
        EXPECT_EQ(c.errors, hasError) << c.call;
    }
}

TEST(PrintWriterTest, WhatAppendingAdds)
{
    for (const AppendedCase& c : APPENDED) {
        Sink sink = MakeSink();
        ASSERT_TRUE(sink.mSw != nullptr);
        UnderTest under = MakeWriter(sink.mWriter);
        ASSERT_FALSE(under.IsNull());
        String value = String(Unescaped(String(c.value)));
        if (strcmp(c.kind, "char") == 0) {
            EXPECT_TRUE(SUCCEEDED(under.mAppendable->Append(
                    (Char)strtol(c.value, nullptr, 16))));
        }
        else if (strcmp(c.kind, "sub") == 0) {
            AutoPtr<ICharSequence> csq = (strcmp(c.value, "~") == 0) ? nullptr
                    : ICharSequence::Probe(CoreUtils::Box(value));
            EXPECT_TRUE(SUCCEEDED(under.mAppendable->Append(csq, 1, 4)));
        }
        else {
            AutoPtr<ICharSequence> csq = (strcmp(c.value, "~") == 0) ? nullptr
                    : ICharSequence::Probe(CoreUtils::Box(value));
            EXPECT_TRUE(SUCCEEDED(under.mAppendable->Append(csq)));
        }
        EXPECT_TRUE(SUCCEEDED(under.mWriter->Flush()));
        EXPECT_STREQ(c.text, Escaped(Collected(sink)).string())
                << c.kind << " / " << c.value;
    }
}

/**
 * What the source throws rather than writes: a sequence or an array that is
 * not there, and a part of a text that is not in it. A writer that is given
 * such a thing refuses it and says so; it does not write nothing and answer
 * that all is well.
 */
TEST(PrintWriterTest, WhatIsRefusedRatherThanWritten)
{
    for (const RefusedCase& c : REFUSED) {
        Sink sink = MakeSink();
        ASSERT_TRUE(sink.mSw != nullptr);
        UnderTest under = MakeWriter(sink.mWriter);
        ASSERT_FALSE(under.IsNull());
        ECode ec = AskOne(under, String(Unescaped(String(c.call))));
        String answer = String(c.answer);
        if (answer.StartsWith(String("ok:"))) {
            EXPECT_EQ(NOERROR, ec) << c.call;
            EXPECT_STREQ(Unescaped(answer.Substring(3, answer.GetLength())).string(),
                    Collected(sink).string()) << c.call;
        }
        else if (answer.Equals(String("NullPointerException"))) {
            EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, ec) << c.call;
        }
        else {
            EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec) << c.call;
        }
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * A format that does not fit its arguments is refused as a format error and is
 * not also counted as trouble, which is what java does: PrintWriter.format
 * lets the IllegalFormatException out and only counts an IOException.
 */
TEST(PrintWriterTest, ABadFormatIsRefusedAndIsNotTrouble)
{
    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, CStringWriter::New(IID_IStringWriter, (IInterface**)&obj));
    ASSERT_TRUE(obj != nullptr);
    AutoPtr<IStringWriter> sw = IStringWriter::Probe(obj);
    AutoPtr<IPrintWriter> out;
    ASSERT_EQ(NOERROR, CPrintWriter::New(IWriter::Probe(obj), true, IID_IPrintWriter,
                                         (IInterface**)&out));
    ASSERT_TRUE(out != nullptr);

    AutoPtr<IInterface> argument = CoreUtils::Box(String("x"));
    Array<IInterface*> args(1);
    args.Set(0, argument.Get());
    EXPECT_EQ(como::util::E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION,
              out->Format(String("%d"), &args));

    Boolean trouble = true;
    ASSERT_EQ(NOERROR, out->CheckError(trouble));
    EXPECT_FALSE(trouble);

    // And the writer still works afterwards.
    ASSERT_EQ(NOERROR, out->Print(String("ok")));
    ASSERT_EQ(NOERROR, IWriter::Probe(out)->Flush());
    String text;
    ASSERT_EQ(NOERROR, sw->ToString(text));
    EXPECT_STREQ("ok", text.string());
}
#include "como/core/SyncObject.h"

using como::core::SyncObject;

/**
 * An object that refuses to say what text it is.
 */
class RefusingText250
    : public SyncObject
{
public:
    COMO_INTERFACE_DECL();

    ECode ToString(
        /* [out] */ String& info) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingText250, SyncObject, IObject);

/**
 * B250: java's print(Object) is String.valueOf(obj) inside the writer, and
 * java only catches the IOException of the write - what the object's own
 * toString refuses travels out of the print. What this one answered was a
 * text of nothing while the answer was being dropped on the floor. A place
 * holding nothing is printed as "null".
 */
TEST(PrintWriterTest, WhatARefusingObjectComesOutOfPrintAndPrintln)
{
    Sink sink = MakeSink();
    ASSERT_TRUE(sink.mWriter != nullptr);
    UnderTest ut = MakeWriter(sink.mWriter);
    ASSERT_TRUE(ut.mPw != nullptr);

    AutoPtr<RefusingText250> refusing = new RefusingText250();
    AutoPtr<RefusingText250> other = new RefusingText250();

    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              ut.mPw->Print((IInterface*)(IObject*)refusing.Get()))
            << "the object refuses its text and the print says so";
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              ut.mPw->Println((IInterface*)(IObject*)other.Get()))
            << "and the println says so as well";

    // And nothing was written on the way out.
    EXPECT_STREQ("", Collected(sink).string());

    // A place holding nothing is printed as "null", the way java does.
    IInterface* nothing = nullptr;
    EXPECT_EQ(NOERROR, ut.mPw->Print(nothing));
    EXPECT_STREQ("null", Collected(sink).string());
}
