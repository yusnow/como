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

#include "como.io.CBufferedReader.h"
#include "como.io.CCharArrayReader.h"
#include "como.io.CStringReader.h"
#include "como.io.IBufferedReader.h"
#include "como.io.ICloseable.h"
#include "como.io.IReader.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using como::io::CBufferedReader;
using como::io::CCharArrayReader;
using como::io::CStringReader;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedReader;
using como::io::ICloseable;
using como::io::IID_IBufferedReader;
using como::io::IID_IReader;
using como::io::IReader;

static Array<Char> Chars(const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Char> chars(length);
    for (Integer i = 0;  i < length;  i++) {
        chars[i] = (Char)text[i];
    }
    return chars;
}

TEST(ReaderTest, StringReaderReadChar)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("hello"), IID_IReader, (IInterface**)&reader)));

    const char* expected = "hello";
    for (Integer i = 0;  i < 5;  i++) {
        Integer c = 0;
        ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
        EXPECT_EQ((Integer)expected[i], c);
    }

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ(-1, c);
}

TEST(ReaderTest, StringReaderReadBuffer)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(4);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(4, n);
    EXPECT_EQ((Char)'a', buffer[0]);
    EXPECT_EQ((Char)'d', buffer[3]);

    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(2, n);
    EXPECT_EQ((Char)'e', buffer[0]);
    EXPECT_EQ((Char)'f', buffer[1]);

    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(-1, n);
}

TEST(ReaderTest, StringReaderSkipMarkReset)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&reader)));

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(2, skipped)));
    EXPECT_EQ(2, skipped);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'c', c);

    ASSERT_TRUE(SUCCEEDED(reader->Mark(0)));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'d', c);

    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'d', c);

    Boolean ready = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsReady(ready)));
    EXPECT_TRUE(ready);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);
}

TEST(ReaderTest, StringReaderReadAfterClose)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abc"), IID_IReader, (IInterface**)&reader)));

    ICloseable* closeable = ICloseable::Probe(reader);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    Array<Char> buffer(1);
    Integer n = 0;
    EXPECT_EQ(E_IO_EXCEPTION, reader->Read(buffer, n));
}

TEST(ReaderTest, CharArrayReaderBasic)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CCharArrayReader::New(
            Chars("abcde"), IID_IReader, (IInterface**)&reader)));

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'a', c);

    ASSERT_TRUE(SUCCEEDED(reader->Mark(0)));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);

    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(1, skipped)));
    EXPECT_EQ(1, skipped);

    Array<Char> buffer(2);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(2, n);
    EXPECT_EQ((Char)'d', buffer[0]);
    EXPECT_EQ((Char)'e', buffer[1]);

    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(-1, n);
}

TEST(ReaderTest, CharArrayReaderOffsetLength)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CCharArrayReader::New(
            Chars("abcde"), 1, 3, IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(4);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ((Char)'b', buffer[0]);
    EXPECT_EQ((Char)'c', buffer[1]);
    EXPECT_EQ((Char)'d', buffer[2]);
}

TEST(ReaderTest, BufferedReaderReadLine)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("one\ntwo\r\nthree\rfour"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IBufferedReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), IID_IBufferedReader, (IInterface**)&reader)));

    String line;

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("one"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("two"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("three"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("four"));

    // At end of input readLine() reports the end of stream with a null string.
    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.IsNull());
}

TEST(ReaderTest, BufferedReaderReadBuffer)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdefgh"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), 4, IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(6);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(6, n);
    EXPECT_EQ((Char)'a', buffer[0]);
    EXPECT_EQ((Char)'f', buffer[5]);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'g', c);

    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'h', c);

    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ(-1, c);
}

TEST(ReaderTest, BufferedReaderMarkReset)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), IID_IReader, (IInterface**)&reader)));

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'a', c);

    ASSERT_TRUE(SUCCEEDED(reader->Mark(4)));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'c', c);

    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);
}

TEST(ReaderTest, BufferedReaderSkipAndClose)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), IID_IReader, (IInterface**)&reader)));

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(4, skipped)));
    EXPECT_EQ(4, skipped);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'e', c);

    ICloseable* closeable = ICloseable::Probe(reader);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, reader->Read(c));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
