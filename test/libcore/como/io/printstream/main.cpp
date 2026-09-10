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
#include "como.io.CBufferedOutputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CPrintStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IPrintStream.h"
#include "como.util.ILocale.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IAppendable;
using como::core::ICharSequence;
using como::core::StringUtils;
using como::core::System;
using como::io::CBufferedOutputStream;
using como::io::CByteArrayOutputStream;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CPrintStream;
using como::io::E_UNSUPPORTED_ENCODING_EXCEPTION;
using como::io::IByteArrayOutputStream;
using como::io::IFile;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IPrintStream;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IPrintStream;
using como::util::ILocale;
using como::util::LocaleFactory;

static String TempFileName()
{
    return String("/tmp/como_printstream_test.txt");
}

static AutoPtr<IByteArrayOutputStream> MakeSink()
{
    AutoPtr<IByteArrayOutputStream> sink;
    if (FAILED(CByteArrayOutputStream::New(
            IID_IByteArrayOutputStream, (IInterface**)&sink))) {
        return nullptr;
    }
    return sink;
}

static AutoPtr<IOutputStream> MakeBuffered(IOutputStream* sink, Integer size)
{
    AutoPtr<IOutputStream> out;
    if (FAILED(CBufferedOutputStream::New(
            sink, size, IID_IOutputStream, (IInterface**)&out))) {
        return nullptr;
    }
    return out;
}

static Integer SinkSize(IByteArrayOutputStream* sink)
{
    Integer size = -1;
    EXPECT_TRUE(SUCCEEDED(sink->GetSize(size)));
    return size;
}

static String SinkText(IByteArrayOutputStream* sink)
{
    String text;
    EXPECT_TRUE(SUCCEEDED(sink->ToString(text)));
    return text;
}

/**
 * The stream under test seen through the three faces the tests need: the
 * printing methods live on IPrintStream, the byte oriented ones on
 * IOutputStream and the text appending ones on IAppendable.
 */
struct UnderTest
{
    AutoPtr<IOutputStream> mOut;
    AutoPtr<IPrintStream> mPs;
    AutoPtr<IAppendable> mAppendable;

    Boolean IsNull() const
    {
        return mOut == nullptr || mPs == nullptr || mAppendable == nullptr;
    }
};

static UnderTest MakePrintStream(
    IOutputStream* out, Boolean autoFlush, Boolean withAutoFlush = true)
{
    UnderTest under;

    AutoPtr<IInterface> obj;
    ECode ec = withAutoFlush
            ? CPrintStream::New(out, autoFlush, IID_IPrintStream, (IInterface**)&obj)
            : CPrintStream::New(out, IID_IPrintStream, (IInterface**)&obj);
    if (FAILED(ec)) {
        return under;
    }

    under.mPs = IPrintStream::Probe(obj);
    under.mOut = IOutputStream::Probe(obj);
    under.mAppendable = IAppendable::Probe(obj);
    return under;
}

static UnderTest MakePrintStreamOver(
    IByteArrayOutputStream* sink, Boolean autoFlush)
{
    return MakePrintStream(IOutputStream::Probe(sink), autoFlush);
}

/**
 * The line.separator system property, which is the separator a freshly
 * constructed stream picks up. It is hardcoded to "\n" in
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

/**
 * Checks that the sink holds body followed by exactly one line separator.
 */
static void ExpectLine(IByteArrayOutputStream* sink, const String& body)
{
    String sep = LineSeparator();
    String text = SinkText(sink);
    EXPECT_EQ(body.GetLength() + sep.GetLength(), text.GetLength());
    EXPECT_STREQ(text.Substring(0, body.GetLength()).string(), body.string());
    EXPECT_STREQ(text.Substring(body.GetLength()).string(), sep.string());
}

/**
 * Reads a whole small file and reports how many bytes it held, or -1 when the
 * file could not be opened.
 */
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

TEST(PrintStreamTest, PrintsEveryPrimitiveType)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakePrintStreamOver(sink, true);
    ASSERT_FALSE(under.IsNull());
    IPrintStream* ps = under.mPs;

    ASSERT_TRUE(SUCCEEDED(ps->Print(true)));
    EXPECT_STREQ(SinkText(sink).string(), "true");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Print(false)));
    EXPECT_STREQ(SinkText(sink).string(), "false");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->PrintChar('A')));
    EXPECT_STREQ(SinkText(sink).string(), "A");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Print(42)));
    EXPECT_STREQ(SinkText(sink).string(), "42");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Print((Long)1234567890123LL)));
    EXPECT_STREQ(SinkText(sink).string(), "1234567890123");
    sink->Reset();

    // Float and Double go through the same conversion the rest of the library
    // uses to turn them into text.
    ASSERT_TRUE(SUCCEEDED(ps->Print(1.5f)));
    EXPECT_STREQ(SinkText(sink).string(), StringUtils::ToString(1.5f).string());
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Print(2.25)));
    EXPECT_STREQ(SinkText(sink).string(), StringUtils::ToString(2.25).string());
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Print(String("text"))));
    EXPECT_STREQ(SinkText(sink).string(), "text");
    sink->Reset();

    Array<Char> chars{ 'c', 'h', 'a', 'r' };
    ASSERT_TRUE(SUCCEEDED(ps->Print(chars)));
    EXPECT_STREQ(SinkText(sink).string(), "char");
}

TEST(PrintStreamTest, PrintsNullLiterals)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakePrintStreamOver(sink, true);
    ASSERT_FALSE(under.IsNull());
    IPrintStream* ps = under.mPs;

    // A null String and a null object both print the four letters.
    ASSERT_TRUE(SUCCEEDED(ps->Print(String())));
    EXPECT_STREQ(SinkText(sink).string(), "null");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Print((IInterface*)nullptr)));
    EXPECT_STREQ(SinkText(sink).string(), "null");
}

TEST(PrintStreamTest, PrintsObjectsThroughTheirToString)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakePrintStreamOver(sink, true);
    ASSERT_FALSE(under.IsNull());

    // A boxed value is a COMO object, so Print(IInterface*) asks it for its
    // own text instead of taking any of the primitive shortcuts.
    ASSERT_TRUE(SUCCEEDED(under.mPs->Print(CoreUtils::Box(7))));
    EXPECT_STREQ(SinkText(sink).string(), "7");
}

TEST(PrintStreamTest, PrintlnAddsTheLineSeparator)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakePrintStreamOver(sink, true);
    ASSERT_FALSE(under.IsNull());
    IPrintStream* ps = under.mPs;

    String sep = LineSeparator();
    ASSERT_FALSE(sep.IsEmpty());

    // Println() on its own brings nothing but the platform separator.
    ASSERT_TRUE(SUCCEEDED(ps->Println()));
    EXPECT_STREQ(SinkText(sink).string(), sep.string());
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Println(String("line"))));
    ExpectLine(sink, String("line"));
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Println(42)));
    ExpectLine(sink, String("42"));
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->PrintCharln('x')));
    ExpectLine(sink, String("x"));
    sink->Reset();

    // Println(IInterface*) is what the stack trace machinery is built on.
    ASSERT_TRUE(SUCCEEDED(ps->Println(CoreUtils::Box(9))));
    ExpectLine(sink, String("9"));
}

TEST(PrintStreamTest, NewlineByteFlushesOnlyWhenAutoFlushIsOn)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> buffered = MakeBuffered(IOutputStream::Probe(sink), 128);
    ASSERT_TRUE(buffered != nullptr);

    UnderTest quiet = MakePrintStream(buffered, false);
    ASSERT_FALSE(quiet.IsNull());
    ASSERT_TRUE(SUCCEEDED(quiet.mOut->Write((Integer)'\n')));
    // The newline is still sitting in the buffer.
    EXPECT_EQ(0, SinkSize(sink));

    UnderTest loud = MakePrintStream(buffered, true);
    ASSERT_FALSE(loud.IsNull());
    ASSERT_TRUE(SUCCEEDED(loud.mOut->Write((Integer)'\n')));
    // Auto flush pulled both newlines through, the buffered one included.
    EXPECT_EQ(2, SinkSize(sink));
}

TEST(PrintStreamTest, WriteArrayFlushesOnlyWhenAutoFlushIsOn)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);

    Array<Byte> bytes(3);
    ASSERT_FALSE(bytes.IsNull());
    bytes[0] = (Byte)'a';
    bytes[1] = (Byte)'b';
    bytes[2] = (Byte)'c';

    {
        AutoPtr<IOutputStream> buffered =
                MakeBuffered(IOutputStream::Probe(sink), 128);
        ASSERT_TRUE(buffered != nullptr);
        UnderTest quiet = MakePrintStream(buffered, false);
        ASSERT_FALSE(quiet.IsNull());

        ASSERT_TRUE(SUCCEEDED(quiet.mOut->Write(bytes)));
        EXPECT_EQ(0, SinkSize(sink));

        // Flushing the PrintStream is what finally hands the bytes over.
        ASSERT_TRUE(SUCCEEDED(quiet.mOut->Flush()));
        EXPECT_EQ(3, SinkSize(sink));
        EXPECT_STREQ(SinkText(sink).string(), "abc");
    }

    sink->Reset();
    {
        AutoPtr<IOutputStream> buffered =
                MakeBuffered(IOutputStream::Probe(sink), 128);
        ASSERT_TRUE(buffered != nullptr);
        UnderTest loud = MakePrintStream(buffered, true);
        ASSERT_FALSE(loud.IsNull());

        ASSERT_TRUE(SUCCEEDED(loud.mOut->Write(bytes)));
        EXPECT_EQ(3, SinkSize(sink));
    }
}

TEST(PrintStreamTest, TextReachesTheStreamWithoutAnExplicitFlush)
{
    // A deviation from java, where printing only fills the char buffer: the
    // writer chain is flushed for every text write, so the encoded bytes have
    // already left the buffered stream even with auto flush off.
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> buffered = MakeBuffered(IOutputStream::Probe(sink), 128);
    ASSERT_TRUE(buffered != nullptr);

    UnderTest under = MakePrintStream(buffered, false);
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mPs->Print(String("abc"))));
    EXPECT_EQ(3, SinkSize(sink));
    EXPECT_STREQ(SinkText(sink).string(), "abc");
}

TEST(PrintStreamTest, CloseFlushesAndThenRefusesWrites)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> buffered = MakeBuffered(IOutputStream::Probe(sink), 128);
    ASSERT_TRUE(buffered != nullptr);

    UnderTest under = MakePrintStream(buffered, false);
    ASSERT_FALSE(under.IsNull());
    IPrintStream* ps = under.mPs;

    Boolean hasErrors = true;
    ASSERT_TRUE(SUCCEEDED(ps->CheckError(hasErrors)));
    EXPECT_FALSE(hasErrors);

    ASSERT_TRUE(SUCCEEDED(ps->Print(String("kept"))));
    ASSERT_TRUE(SUCCEEDED(under.mOut->Close()));
    EXPECT_EQ(4, SinkSize(sink));
    EXPECT_STREQ(SinkText(sink).string(), "kept");

    // Printing after the close is swallowed, but CheckError reports it.
    ASSERT_TRUE(SUCCEEDED(ps->Print(String("lost"))));
    ASSERT_TRUE(SUCCEEDED(ps->CheckError(hasErrors)));
    EXPECT_TRUE(hasErrors);
    EXPECT_EQ(4, SinkSize(sink));

    // Closing twice is harmless, and the underlying stream went down with the
    // print stream, exactly like java.io.PrintStream.
    ASSERT_TRUE(SUCCEEDED(under.mOut->Close()));
    EXPECT_FALSE(SUCCEEDED(buffered->Flush()));
    EXPECT_EQ(4, SinkSize(sink));
}

TEST(PrintStreamTest, CheckErrorDelegatesToANestedPrintStream)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);

    UnderTest inner = MakePrintStreamOver(sink, false);
    ASSERT_FALSE(inner.IsNull());
    UnderTest outer = MakePrintStream(inner.mOut, false);
    ASSERT_FALSE(outer.IsNull());

    // Closing the inner stream makes it remember every further failure.
    ASSERT_TRUE(SUCCEEDED(inner.mOut->Close()));
    ASSERT_TRUE(SUCCEEDED(inner.mPs->Print(String("boom"))));

    // The outer stream has nothing of its own to report, it asks the inner one.
    Boolean hasErrors = false;
    ASSERT_TRUE(SUCCEEDED(outer.mPs->CheckError(hasErrors)));
    EXPECT_TRUE(hasErrors);
}

TEST(PrintStreamTest, FormatAndPrintf)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakePrintStreamOver(sink, true);
    ASSERT_FALSE(under.IsNull());
    IPrintStream* ps = under.mPs;

    Array<IInterface*> args{ CoreUtils::Box(42) };
    ASSERT_TRUE(SUCCEEDED(ps->Printf(String("value=%d"), &args)));
    EXPECT_STREQ(SinkText(sink).string(), "value=42");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Format(String("%d"), &args)));
    EXPECT_STREQ(SinkText(sink).string(), "42");
    sink->Reset();

    // The locale aware variants take the same text apart.
    AutoPtr<ILocale> locale;
    ASSERT_TRUE(SUCCEEDED(LocaleFactory::GetDefault(&locale)));
    ASSERT_TRUE(locale != nullptr);
    ASSERT_TRUE(SUCCEEDED(ps->Printf(locale, String("value=%d"), &args)));
    EXPECT_STREQ(SinkText(sink).string(), "value=42");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(ps->Format(locale, String("%d"), &args)));
    EXPECT_STREQ(SinkText(sink).string(), "42");
}

TEST(PrintStreamTest, AppendsCharSequences)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakePrintStreamOver(sink, true);
    ASSERT_FALSE(under.IsNull());
    IAppendable* appender = under.mAppendable;

    AutoPtr<ICharSequence> csq = CoreUtils::Box(String("abcdef"));

    ASSERT_TRUE(SUCCEEDED(appender->Append(csq)));
    EXPECT_STREQ(SinkText(sink).string(), "abcdef");
    sink->Reset();

    // Only the requested window of the sequence is appended.
    ASSERT_TRUE(SUCCEEDED(appender->Append(csq, 1, 4)));
    EXPECT_STREQ(SinkText(sink).string(), "bcd");
    sink->Reset();

    ASSERT_TRUE(SUCCEEDED(appender->Append('Z')));
    EXPECT_STREQ(SinkText(sink).string(), "Z");
    sink->Reset();

    // A null sequence appends the same four letters printing a null would.
    ASSERT_TRUE(SUCCEEDED(appender->Append((ICharSequence*)nullptr)));
    EXPECT_STREQ(SinkText(sink).string(), "null");
}

TEST(PrintStreamTest, ConstructorRejectsBadArguments)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = IOutputStream::Probe(sink);
    ASSERT_TRUE(out != nullptr);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPrintStream::New(
            (IOutputStream*)nullptr, IID_IPrintStream, (IInterface**)&obj));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPrintStream::New(
            (IOutputStream*)nullptr, true, IID_IPrintStream, (IInterface**)&obj));

    // A charset name no encoder knows about is refused before anything is
    // written; a null one is refused as well.
    EXPECT_EQ(E_UNSUPPORTED_ENCODING_EXCEPTION, CPrintStream::New(
            out, false, String("no-such-charset"),
            IID_IPrintStream, (IInterface**)&obj));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPrintStream::New(
            out, false, String(), IID_IPrintStream, (IInterface**)&obj));
}

TEST(PrintStreamTest, FileNameConstructorWritesTheFile)
{
    DeleteTempFile();
    {
        AutoPtr<IPrintStream> ps;
        ASSERT_TRUE(SUCCEEDED(CPrintStream::New(
                TempFileName(), IID_IPrintStream, (IInterface**)&ps)));
        AutoPtr<IOutputStream> closer = IOutputStream::Probe(ps);
        ASSERT_TRUE(closer != nullptr);
        ASSERT_TRUE(SUCCEEDED(ps->Print(String("hello world"))));
        ASSERT_TRUE(SUCCEEDED(closer->Close()));
    }

    Array<Byte> bytes;
    Integer n = ReadFileBytes(TempFileName(), bytes);
    ASSERT_EQ(11, n);
    EXPECT_STREQ(String(bytes, 0, n).string(), "hello world");

    DeleteTempFile();
}

TEST(PrintStreamTest, FileNameConstructorUsesTheGivenCharset)
{
    // U+4E2D is three bytes in UTF-8; checking the exact bytes shows the
    // stream really went through the named charset and not the default one.
    DeleteTempFile();
    {
        AutoPtr<IPrintStream> ps;
        ASSERT_TRUE(SUCCEEDED(CPrintStream::New(TempFileName(), String("UTF-8"),
                IID_IPrintStream, (IInterface**)&ps)));
        AutoPtr<IOutputStream> closer = IOutputStream::Probe(ps);
        ASSERT_TRUE(closer != nullptr);
        Array<Char> chars{ 0x4E2D };
        ASSERT_TRUE(SUCCEEDED(ps->Print(chars)));
        ASSERT_TRUE(SUCCEEDED(closer->Close()));
    }

    Array<Byte> bytes;
    Integer n = ReadFileBytes(TempFileName(), bytes);
    ASSERT_EQ(3, n);
    EXPECT_EQ(0xE4, (Integer)(bytes[0] & 0xff));
    EXPECT_EQ(0xB8, (Integer)(bytes[1] & 0xff));
    EXPECT_EQ(0xAD, (Integer)(bytes[2] & 0xff));

    DeleteTempFile();
}

TEST(PrintStreamTest, FileConstructorWritesTheFile)
{
    String path = TempFileName();
    AutoPtr<IFile> file;
    ASSERT_TRUE(SUCCEEDED(CFile::New(path, IID_IFile, (IInterface**)&file)));

    {
        AutoPtr<IPrintStream> ps;
        ASSERT_TRUE(SUCCEEDED(CPrintStream::New(
                file, IID_IPrintStream, (IInterface**)&ps)));
        AutoPtr<IOutputStream> closer = IOutputStream::Probe(ps);
        ASSERT_TRUE(closer != nullptr);
        ASSERT_TRUE(SUCCEEDED(ps->Print(String("from a file"))));
        ASSERT_TRUE(SUCCEEDED(closer->Close()));
    }

    Array<Byte> bytes;
    Integer n = ReadFileBytes(path, bytes);
    ASSERT_EQ(11, n);
    EXPECT_STREQ(String(bytes, 0, n).string(), "from a file");

    Boolean deleted = false;
    ASSERT_TRUE(SUCCEEDED(file->Delete(&deleted)));
    EXPECT_TRUE(deleted);
}

TEST(PrintStreamTest, SystemOutAndErrAreWiredUp)
{
    AutoPtr<IPrintStream> out = System::GetOut();
    ASSERT_TRUE(out != nullptr);

    // System.out and System.err are singletons created on first use.
    EXPECT_TRUE(out.Get() == System::GetOut().Get());

    AutoPtr<IOutputStream> outBytes = IOutputStream::Probe(out);
    ASSERT_TRUE(outBytes != nullptr);
    ASSERT_TRUE(SUCCEEDED(out->Print(String("System.out is wired up"))));
    ASSERT_TRUE(SUCCEEDED(out->Println()));
    ASSERT_TRUE(SUCCEEDED(outBytes->Flush()));

    Boolean hasError = true;
    ASSERT_TRUE(SUCCEEDED(out->CheckError(hasError)));
    EXPECT_FALSE(hasError);

    AutoPtr<IPrintStream> err = System::GetErr();
    ASSERT_TRUE(err != nullptr);
    EXPECT_TRUE(err.Get() == System::GetErr().Get());

    AutoPtr<IOutputStream> errBytes = IOutputStream::Probe(err);
    ASSERT_TRUE(errBytes != nullptr);
    ASSERT_TRUE(SUCCEEDED(err->Print(String("System.err is wired up"))));
    ASSERT_TRUE(SUCCEEDED(err->Println()));
    ASSERT_TRUE(SUCCEEDED(errBytes->Flush()));
    ASSERT_TRUE(SUCCEEDED(err->CheckError(hasError)));
    EXPECT_FALSE(hasError);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
