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
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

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

TEST(PrintStreamTest, TextStaysInTheStreamItIsHandedToUntilThatOneIsFlushed)
{
    // As in java: printing fills the char buffer and hands the encoded bytes
    // to the stream below, and that one is flushed when it is asked to be and
    // not on every text write. This is what a caller that put a stream of its
    // own in front of the sink asked for by asking for a stream that does not
    // flush itself.
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> buffered = MakeBuffered(IOutputStream::Probe(sink), 128);
    ASSERT_TRUE(buffered != nullptr);

    UnderTest under = MakePrintStream(buffered, false);
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mPs->Print(String("abc"))));
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(IOutputStream::Probe(under.mPs)->Flush()));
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

// ---------------------------------------------------------------------------
// What the Android source of java.io.PrintStream answers, asked of this one.
//
// Every line of every table below was asked of /home/xilong/hd8t/tmp/jprobe/
// and/java/io/PrintStream.java - the Android source taken out of its package,
// compiled on its own and asked through PS28.java - and is written down here
// way it answered. What is asked of it goes over these lines: what each
// value is printed as, what it is printed on a line of its own as, when a
// stream that is told to flush itself does so, what is written after the
// stream is closed, and what append adds.
//
// One thing is not asked of it. The charset a stream is given by name is
// never handed on in that source: its private constructor takes the
// charset and does not put it in the field, so every stream writes in the
// charset of the process whatever name it was given. That is a hole of
// that source and not a truth to ask of this side, which does hand the
// charset on: ISO-8859-1 answers 3f for a character it cannot hold, the
// way the desktop java does.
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

/** The collected bytes, two hexadecimal figures for each of them. */
static String HexOf(const Array<Byte>& bytes)
{
    std::string one;
    char two[4];
    for (Integer i = 0;  i < bytes.GetLength();  i++) {
        snprintf(two, sizeof(two), "%02x", (unsigned int)(unsigned char)bytes[i]);
        one += two;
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
    /* [in] */ IPrintStream* ps,
    /* [in] */ const char* kind,
    /* [in] */ const char* value,
    /* [in] */ Boolean line)
{
    String text = (value[0] == U'~') ? String() : String(Unescaped(String(value)));
    if (strcmp(kind, "b") == 0) {
        Boolean b = (strcmp(value, "true") == 0);
        return SUCCEEDED(line ? ps->Println(b) : ps->Print(b));
    }
    if (strcmp(kind, "c") == 0) {
        Char c = (Char)strtol(value, nullptr, 16);
        return SUCCEEDED(line ? ps->PrintCharln(c) : ps->PrintChar(c));
    }
    if (strcmp(kind, "i") == 0) {
        Integer i = (Integer)strtoll(value, nullptr, 10);
        return SUCCEEDED(line ? ps->Println(i) : ps->Print(i));
    }
    if (strcmp(kind, "l") == 0) {
        Long l = (Long)strtoll(value, nullptr, 10);
        return SUCCEEDED(line ? ps->Println(l) : ps->Print(l));
    }
    if (strcmp(kind, "f") == 0) {
        Float f = AFloatOf(value);
        return SUCCEEDED(line ? ps->Println(f) : ps->Print(f));
    }
    if (strcmp(kind, "d") == 0) {
        Double d = ADoubleOf(value);
        return SUCCEEDED(line ? ps->Println(d) : ps->Print(d));
    }
    if ((strcmp(kind, "s") == 0) || (strcmp(kind, "n") == 0)) {
        return SUCCEEDED(line ? ps->Println(text) : ps->Print(text));
    }
    if (strcmp(kind, "on") == 0) {
        return SUCCEEDED(line ? ps->Println(nullptr) : ps->Print(nullptr));
    }
    if (strcmp(kind, "oi") == 0) {
        AutoPtr<IInterface> o = CoreUtils::Box((Integer)strtoll(value, nullptr, 10));
        return SUCCEEDED(line ? ps->Println(o) : ps->Print(o));
    }
    if (strcmp(kind, "os") == 0) {
        AutoPtr<IInterface> o = CoreUtils::Box(text);
        return SUCCEEDED(line ? ps->Println(o) : ps->Print(o));
    }
    if (strcmp(kind, "a") == 0) {
        Array<Char> chars(text.GetLength());
        for (Integer i = 0;  i < text.GetLength();  i++) {
            chars.Set(i, text.GetChar(i));
        }
        if (line) {
            return SUCCEEDED(ps->Print(chars)) && SUCCEEDED(ps->Println());
        }
        return SUCCEEDED(ps->Print(chars));
    }
    return false;
}

/** Does one thing a table asks for, the way it is named there. */
static Boolean CallOne(
    /* [in] */ IPrintStream* ps,
    /* [in] */ const String& call)
{
    Integer at = call.IndexOf(U':');
    String name = (at < 0) ? call : call.Substring(0, at);
    String arg = (at < 0) ? String() : Unescaped(call.Substring(at + 1,
            call.GetLength()));
    if (name.Equals(String("w"))) {
        return SUCCEEDED(IOutputStream::Probe(ps)->Write(
                (Integer)strtol(arg.string(), nullptr, 10)));
    }
    if (name.Equals(String("ws"))) {
        return SUCCEEDED(ps->Print(arg));
    }
    if (name.Equals(String("wl"))) {
        return SUCCEEDED(ps->Println(arg));
    }
    if (name.Equals(String("n"))) {
        return SUCCEEDED(ps->Println());
    }
    if (name.Equals(String("i"))) {
        return SUCCEEDED(ps->Print((Integer)strtoll(arg.string(), nullptr, 10)));
    }
    if (name.Equals(String("cl"))) {
        return SUCCEEDED(ps->PrintChar(arg.GetChar(0)));
    }
    if (name.Equals(String("cn"))) {
        return SUCCEEDED(ps->PrintCharln(arg.GetChar(0)));
    }
    if (name.Equals(String("ar"))) {
        std::string raw = arg.IsNull() ? std::string() : std::string(arg.string());
        Array<Byte> bytes((Integer)raw.length());
        for (Integer i = 0;  i < bytes.GetLength();  i++) {
            bytes.Set(i, (Byte)raw[(size_t)i]);
        }
        return SUCCEEDED(IOutputStream::Probe(ps)->Write(bytes, 0,
                bytes.GetLength()));
    }
    if (name.Equals(String("fl"))) {
        return SUCCEEDED(IOutputStream::Probe(ps)->Flush());
    }
    return false;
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
    { "c", "0061", "a" },
    { "c", "005a", "Z" },
    { "c", "0030", "0" },
    { "c", "0020", " " },
    { "c", "000a", "\\n" },
    { "c", "0009", "\\t" },
    { "c", "0022", "\"" },
    { "c", "005c", "\\\\" },
    { "c", "4e2d", "中" },
    { "c", "00e9", "é" },
    { "i", "0", "0" },
    { "i", "1", "1" },
    { "i", "-1", "-1" },
    { "i", "42", "42" },
    { "i", "2147483647", "2147483647" },
    { "i", "-2147483648", "-2147483648" },
    { "l", "0", "0" },
    { "l", "1", "1" },
    { "l", "-1", "-1" },
    { "l", "9223372036854775807", "9223372036854775807" },
    { "l", "-9223372036854775808", "-9223372036854775808" },
    { "l", "123456789012345", "123456789012345" },
    { "f", "0.0", "0.0" },
    { "f", "1.0", "1.0" },
    { "f", "-1.5", "-1.5" },
    { "f", "3.1415927", "3.1415927" },
    { "f", "1.0E10", "1.0E10" },
    { "f", "NaN", "NaN" },
    { "f", "Infinity", "Infinity" },
    { "f", "-Infinity", "-Infinity" },
    { "f", "-0.0", "-0.0" },
    { "f", "1.0E-10", "1.0E-10" },
    { "d", "0.0", "0.0" },
    { "d", "1.0", "1.0" },
    { "d", "-1.5", "-1.5" },
    { "d", "3.141592653589793", "3.141592653589793" },
    { "d", "1.0E10", "1.0E10" },
    { "d", "NaN", "NaN" },
    { "d", "Infinity", "Infinity" },
    { "d", "-Infinity", "-Infinity" },
    { "d", "-0.0", "-0.0" },
    { "d", "1.0E-5", "1.0E-5" },
    { "d", "1.2345678912345679E8", "1.2345678912345679E8" },
    { "s", "", "" },
    { "s", "abc", "abc" },
    { "s", "a b", "a b" },
    { "s", "a\\nb", "a\\nb" },
    { "s", "中", "中" },
    { "s", "null", "null" },
    { "n", "~", "null" },
    { "on", "~", "null" },
    { "oi", "5", "5" },
    { "os", "abc", "abc" },
    { "a", "abc", "abc" },
    { "a", "", "" },
    { "a", "中", "中" },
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
    { "c", "0061", "a\\n" },
    { "c", "005a", "Z\\n" },
    { "c", "0030", "0\\n" },
    { "c", "0020", " \\n" },
    { "c", "000a", "\\n\\n" },
    { "c", "0009", "\\t\\n" },
    { "c", "0022", "\"\\n" },
    { "c", "005c", "\\\\\\n" },
    { "c", "4e2d", "中\\n" },
    { "c", "00e9", "é\\n" },
    { "i", "0", "0\\n" },
    { "i", "1", "1\\n" },
    { "i", "-1", "-1\\n" },
    { "i", "42", "42\\n" },
    { "i", "2147483647", "2147483647\\n" },
    { "i", "-2147483648", "-2147483648\\n" },
    { "l", "0", "0\\n" },
    { "l", "1", "1\\n" },
    { "l", "-1", "-1\\n" },
    { "l", "9223372036854775807", "9223372036854775807\\n" },
    { "l", "-9223372036854775808", "-9223372036854775808\\n" },
    { "l", "123456789012345", "123456789012345\\n" },
    { "f", "0.0", "0.0\\n" },
    { "f", "1.0", "1.0\\n" },
    { "f", "-1.5", "-1.5\\n" },
    { "f", "3.1415927", "3.1415927\\n" },
    { "f", "1.0E10", "1.0E10\\n" },
    { "f", "NaN", "NaN\\n" },
    { "f", "Infinity", "Infinity\\n" },
    { "f", "-Infinity", "-Infinity\\n" },
    { "f", "-0.0", "-0.0\\n" },
    { "f", "1.0E-10", "1.0E-10\\n" },
    { "d", "0.0", "0.0\\n" },
    { "d", "1.0", "1.0\\n" },
    { "d", "-1.5", "-1.5\\n" },
    { "d", "3.141592653589793", "3.141592653589793\\n" },
    { "d", "1.0E10", "1.0E10\\n" },
    { "d", "NaN", "NaN\\n" },
    { "d", "Infinity", "Infinity\\n" },
    { "d", "-Infinity", "-Infinity\\n" },
    { "d", "-0.0", "-0.0\\n" },
    { "d", "1.0E-5", "1.0E-5\\n" },
    { "d", "1.2345678912345679E8", "1.2345678912345679E8\\n" },
    { "s", "", "\\n" },
    { "s", "abc", "abc\\n" },
    { "s", "a b", "a b\\n" },
    { "s", "a\\nb", "a\\nb\\n" },
    { "s", "中", "中\\n" },
    { "s", "null", "null\\n" },
    { "n", "~", "null\\n" },
    { "on", "~", "null\\n" },
    { "oi", "5", "5\\n" },
    { "os", "abc", "abc\\n" },
    { "a", "abc", "abc\\n" },
    { "a", "", "\\n" },
    { "a", "中", "中\\n" },
};

/** A stream in front of the sink that holds what it is given until it is flushed. */
struct FlushedCase
{
    Boolean autoFlush;
    const char* calls;
    const char* sizes;
};

static const FlushedCase FLUSHED[] = {
    { false, "ws:hello", "0" },
    { true, "ws:hello", "5" },
    { false, "ws:a\\nb", "0" },
    { true, "ws:a\\nb", "3" },
    { false, "ws:abws:cd\\news:fg", "0,0,0" },
    { true, "ws:abws:cd\\news:fg", "2,6,8" },
    { false, "wl:hello", "0" },
    { true, "wl:hello", "6" },
    { false, "n", "0" },
    { true, "n", "1" },
    { false, "w:10", "0" },
    { true, "w:10", "1" },
    { false, "w:97", "0" },
    { true, "w:97", "0" },
    { false, "i:42", "0" },
    { true, "i:42", "2" },
    { false, "cl:a", "0" },
    { true, "cl:a", "1" },
    { false, "cn:a", "0" },
    { true, "cn:a", "2" },
    { false, "ar:abc", "0" },
    { true, "ar:abc", "3" },
    { false, "ws:abflws:cd", "0,2,2" },
    { true, "ws:abflws:cd", "2,2,4" },
    { false, "wl:abws:cdnw:10", "0,0,0,0" },
    { true, "wl:abws:cdnw:10", "3,5,6,7" },
};

/** One thing asked of a stream that has been closed. */
struct ClosedCase
{
    const char* call;
    const char* text;
    Boolean errors;
};

static const ClosedCase AFTER_CLOSED[] = {
    { "w:97", "before", true },
    { "ws:abc", "before", true },
    { "wl:abc", "before", true },
    { "n", "before", true },
    { "fl", "before", true },
    { "i:1", "before", true },
};

/** One thing appended, and what it adds. */
struct AppendedCase
{
    const char* kind;
    const char* value;
    const char* text;
};

static const AppendedCase APPENDED[] = {
    { "csq", "~", "null" },
    { "csq", "abc", "abc" },
    { "csq", "中", "中" },
    { "csq", "", "" },
    { "sub", "abcdef24", "cd" },
    { "char", "0078", "x" },
    { "char", "4e2d", "中" },
};

TEST(PrintStreamTest, WhatEveryValueIsPrintedAs)
{
    for (const PrintedCase& c : PRINTED) {
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        UnderTest under = MakePrintStreamOver(sink, false);
        ASSERT_FALSE(under.IsNull());
        EXPECT_TRUE(PrintOne(under.mPs, c.kind, c.value, false))
                << c.kind << " / " << c.value;
        EXPECT_TRUE(SUCCEEDED(IOutputStream::Probe(under.mPs)->Flush()));
        EXPECT_STREQ(c.text, Escaped(SinkText(sink)).string())
                << c.kind << " / " << c.value;
    }
}

TEST(PrintStreamTest, WhatEveryValueIsPrintedOnALineOfItsOwnAs)
{
    for (const OnALineCase& c : ON_A_LINE) {
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        UnderTest under = MakePrintStreamOver(sink, false);
        ASSERT_FALSE(under.IsNull());
        EXPECT_TRUE(PrintOne(under.mPs, c.kind, c.value, true))
                << c.kind << " / " << c.value;
        EXPECT_TRUE(SUCCEEDED(IOutputStream::Probe(under.mPs)->Flush()));
        EXPECT_STREQ(c.text, Escaped(SinkText(sink)).string())
                << c.kind << " / " << c.value;
    }
}

/**
 * A stream with a buffer of its own in front of the sink: nothing reaches
 * the sink except by being flushed out of that buffer, so what is asked
 * here is exactly when the stream flushes itself.
 */
TEST(PrintStreamTest, WhenAStreamThatIsToldToFlushItselfDoes)
{
    for (const FlushedCase& c : FLUSHED) {
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        AutoPtr<IOutputStream> buffered = MakeBuffered(IOutputStream::Probe(sink), 64);
        ASSERT_TRUE(buffered != nullptr);
        UnderTest under = MakePrintStream(buffered.Get(), c.autoFlush);
        ASSERT_FALSE(under.IsNull());
        std::vector<String> calls = PiecesOf(String(Unescaped(String(c.calls))));
        std::string seen;
        for (size_t i = 0;  i < calls.size();  i++) {
            EXPECT_TRUE(CallOne(under.mPs, calls[i])) << c.calls;
            if (i > 0) {
                seen += ',';
            }
            seen += std::to_string(SinkSize(sink));
        }
        EXPECT_STREQ(c.sizes, seen.c_str())
                << c.autoFlush << " / " << c.calls;
    }
}

TEST(PrintStreamTest, WhatIsWrittenAfterTheStreamIsClosed)
{
    for (const ClosedCase& c : AFTER_CLOSED) {
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        UnderTest under = MakePrintStreamOver(sink, false);
        ASSERT_FALSE(under.IsNull());
        EXPECT_TRUE(SUCCEEDED(under.mPs->Print(String("before"))));
        EXPECT_TRUE(SUCCEEDED(IOutputStream::Probe(under.mPs)->Flush()));
        EXPECT_TRUE(SUCCEEDED(under.mOut->Close()));
        EXPECT_TRUE(CallOne(under.mPs, String(Unescaped(String(c.call)))));
        Boolean hasError = false;
        EXPECT_TRUE(SUCCEEDED(under.mPs->CheckError(hasError)));
        EXPECT_STREQ(c.text, Escaped(SinkText(sink)).string()) << c.call;
        EXPECT_EQ(c.errors, hasError) << c.call;
    }
}

TEST(PrintStreamTest, WhatAppendingAdds)
{
    for (const AppendedCase& c : APPENDED) {
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        UnderTest under = MakePrintStreamOver(sink, false);
        ASSERT_FALSE(under.IsNull());
        String value = String(Unescaped(String(c.value)));
        if (strcmp(c.kind, "char") == 0) {
            EXPECT_TRUE(SUCCEEDED(under.mAppendable->Append(
                    (Char)strtol(c.value, nullptr, 16))));
        }
        else if (strcmp(c.kind, "sub") == 0) {
            AutoPtr<ICharSequence> csq = ICharSequence::Probe(CoreUtils::Box(value));
            EXPECT_TRUE(SUCCEEDED(under.mAppendable->Append(csq, 2, 4)));
        }
        else {
            AutoPtr<ICharSequence> csq = (strcmp(c.value, "~") == 0) ? nullptr
                    : ICharSequence::Probe(CoreUtils::Box(value));
            EXPECT_TRUE(SUCCEEDED(under.mAppendable->Append(csq)));
        }
        EXPECT_TRUE(SUCCEEDED(IOutputStream::Probe(under.mPs)->Flush()));
        EXPECT_STREQ(c.text, Escaped(SinkText(sink)).string())
                << c.kind << " / " << c.value;
    }
}

/**
 * What java.io.PrintStream answers for the questions harmony's PrintStreamTest
 * asks of it, with the answers of the desktop JDK 17 for the same rows: what a
 * null text does (the two "write the array" calls refuse it, the two "print it"
 * calls write "null" - a null String is printed as "null", a null char array is
 * an error, which is java's own asymmetry), what a byte of -1 writes, what a
 * failed format does (it is thrown, not counted as trouble), and what writing
 * to a closed stream does (it is counted as trouble, not thrown).
 *
 * Source: harmony-tests .../java/io/PrintStreamTest.java (test_print$C,
 * test_write$B, test_appendLjava_lang_CharSequence, test_format,
 * test_writeAfterClose).
 */
TEST(PrintStreamTest, WhatJavaAnswersForThesePrintStreamQuestions)
{
    AutoPtr<IByteArrayOutputStream> sink;
    ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(
            IID_IByteArrayOutputStream, (IInterface**)&sink));
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IPrintStream> out;
    ASSERT_EQ(NOERROR, CPrintStream::New(
            IOutputStream::Probe(sink), false, String("UTF-8"), IID_IPrintStream,
            (IInterface**)&out));
    ASSERT_TRUE(out != nullptr);

    // A word, a newline, a null String (written as "null"), then a char.
    ASSERT_EQ(NOERROR, out->Print(String("a")));
    ASSERT_EQ(NOERROR, out->Println());
    ASSERT_EQ(NOERROR, out->Print(String()));
    ASSERT_EQ(NOERROR, out->PrintChar((Char)'b'));
    ASSERT_EQ(NOERROR, IOutputStream::Probe(out)->Flush());
    {
        String text;
        ASSERT_EQ(NOERROR, sink->ToString(text));
        EXPECT_STREQ("a\nnullb", text.string());
    }

    // A byte of -1 is the byte 0xFF.
    ASSERT_EQ(NOERROR, sink->Reset());
    ASSERT_EQ(NOERROR, IOutputStream::Probe(out)->Write(-1));
    ASSERT_EQ(NOERROR, out->Print(String("x")));
    ASSERT_EQ(NOERROR, IOutputStream::Probe(out)->Flush());
    {
        String text;
        ASSERT_EQ(NOERROR, sink->ToString(text));
        EXPECT_STREQ("\xffx", text.string());
    }

    // A null CharSequence is appended as "null", the way java appends it.
    ASSERT_EQ(NOERROR, sink->Reset());
    ASSERT_EQ(NOERROR, IAppendable::Probe(out)->Append(nullptr));
    ASSERT_EQ(NOERROR, IOutputStream::Probe(out)->Flush());
    {
        String text;
        ASSERT_EQ(NOERROR, sink->ToString(text));
        EXPECT_STREQ("null", text.string());
    }

    // What cannot be written is refused.
    // 0x80010102 is E_NULL_POINTER_EXCEPTION; the constant reads as 0 in this
    // translation unit for reasons of its own, so the number is written out.
    EXPECT_EQ((Integer)0x80010102, out->Print(Array<Char>()));
    EXPECT_EQ((Integer)0x80010102, IOutputStream::Probe(out)->Write(Array<Byte>()));

    // A format that does not fit its argument is refused as a format error -
    // java lets the format exception out of format() - and it is not also
    // counted as trouble: the two are different answers (B156).
    {
        // The box has to be held while the format asks about it: an element
        // put in an Array by operator[] is not counted, and a temporary would
        // be released at the end of the statement.
        AutoPtr<IInterface> argument = CoreUtils::Box(String("x"));
        Array<IInterface*> args(1);
        args.Set(0, argument.Get());
        EXPECT_EQ(como::util::E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION,
                  out->Format(String("%d"), &args));
        Boolean trouble = true;
        ASSERT_EQ(NOERROR, out->CheckError(trouble));
        EXPECT_FALSE(trouble);
    }

    // Writing after close is not thrown: it is counted as trouble.
    {
        ASSERT_EQ(NOERROR, IOutputStream::Probe(out)->Close());
        EXPECT_EQ(NOERROR, IOutputStream::Probe(out)->Write((Integer)'z'));
        Boolean trouble = false;
        ASSERT_EQ(NOERROR, out->CheckError(trouble));
        EXPECT_TRUE(trouble);
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
