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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
