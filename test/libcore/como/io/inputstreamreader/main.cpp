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

#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CFileOutputStream.h"
#include "como.io.CInputStreamReader.h"
#include "como.io.ICloseable.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IInputStreamReader.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CFileOutputStream;
using como::io::CInputStreamReader;
using como::io::E_IO_EXCEPTION;
using como::io::E_UNSUPPORTED_ENCODING_EXCEPTION;
using como::io::ICloseable;
using como::io::IFile;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IInputStreamReader;
using como::io::IID_IOutputStream;
using como::io::IID_IReader;
using como::io::IInputStream;
using como::io::IInputStreamReader;
using como::io::IOutputStream;
using como::io::IReader;

static const char* kTestFile = "test_isr_utf8.txt";

/*
 * The UTF-8 bytes of "Hello \u4E2D\u6587 caf\u00E9 \uD83D\uDE00", i.e. a mix
 * of ASCII, two 3-byte sequences, one 2-byte sequence and one 4-byte sequence.
 *
 * The 4-byte one is one Char here: a Char is a whole code point (java spells
 * the same code point as two chars, a surrogate pair). This table used to hold
 * 0xD83D and 0xDE00, which is what the decoder answered before the ICU layer
 * learned to put a pair back together.
 */
static const Byte kUtf8[] = {
    (Byte)'H', (Byte)'e', (Byte)'l', (Byte)'l', (Byte)'o', (Byte)' ',
    (Byte)0xE4, (Byte)0xB8, (Byte)0xAD,             // U+4E2D
    (Byte)0xE6, (Byte)0x96, (Byte)0x87,             // U+6587
    (Byte)' ', (Byte)'c', (Byte)'a', (Byte)'f',
    (Byte)0xC3, (Byte)0xA9,                         // U+00E9
    (Byte)' ',
    (Byte)0xF0, (Byte)0x9F, (Byte)0x98, (Byte)0x80, // U+1F600
};

static const Char kExpected[] = {
    'H', 'e', 'l', 'l', 'o', ' ',
    0x4E2D, 0x6587,
    ' ', 'c', 'a', 'f',
    0x00E9,
    ' ',
    0x1F600,
};

static const Integer kUtf8Length = (Integer)(sizeof(kUtf8) / sizeof(kUtf8[0]));
static const Integer kExpectedLength = (Integer)(sizeof(kExpected) / sizeof(kExpected[0]));

static void RemoveTestFile()
{
    AutoPtr<IFile> f;
    if (SUCCEEDED(CFile::New(String(kTestFile), IID_IFile, (IInterface**)&f))) {
        Boolean deleted = false;
        f->Delete(&deleted);
    }
}

static ECode WriteTestFile()
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    FAIL_RETURN(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out));

    Array<Byte> bytes(kUtf8Length);
    if (bytes.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0;  i < kUtf8Length;  i++) {
        bytes[i] = kUtf8[i];
    }
    FAIL_RETURN(out->Write(bytes, 0, kUtf8Length));
    return out->Close();
}

TEST(InputStreamReaderTest, ReadOneCharAtATime)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), IID_IReader, (IInterface**)&reader)));

    for (Integer i = 0;  i < kExpectedLength;  i++) {
        Integer c = 0;
        ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
        EXPECT_EQ((Integer)kExpected[i], c) << "char at index " << i;
    }

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ(-1, c);

    RemoveTestFile();
}

TEST(InputStreamReaderTest, ReadIntoBuffer)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(4);
    Array<Char> collected(kExpectedLength + 8);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        for (Integer i = 0;  i < n;  i++) {
            collected[total++] = buffer[i];
        }
    }

    EXPECT_EQ(kExpectedLength, total);
    for (Integer i = 0;  (i < total) && (i < kExpectedLength);  i++) {
        EXPECT_EQ((Integer)kExpected[i], (Integer)collected[i]) << "char at index " << i;
    }

    RemoveTestFile();
}

TEST(InputStreamReaderTest, ReadWithOffset)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(8);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, 3, 4, n)));
    EXPECT_EQ(4, n);
    EXPECT_EQ((Char)'H', buffer[3]);
    EXPECT_EQ((Char)'e', buffer[4]);
    EXPECT_EQ((Char)'l', buffer[5]);
    EXPECT_EQ((Char)'l', buffer[6]);

    RemoveTestFile();
}

TEST(InputStreamReaderTest, GetEncoding)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IInputStreamReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), String("UTF-8"),
            IID_IInputStreamReader, (IInterface**)&reader)));

    String encoding;
    ASSERT_TRUE(SUCCEEDED(reader->GetEncoding(encoding)));
    EXPECT_TRUE(encoding.Equals("UTF-8"));

    RemoveTestFile();
}

TEST(InputStreamReaderTest, Skip)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), IID_IReader, (IInterface**)&reader)));

    // Skip the six ASCII characters of "Hello ".
    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(6, skipped)));
    EXPECT_EQ(6, skipped);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)0x4E2D, c);

    RemoveTestFile();
}

TEST(InputStreamReaderTest, UnsupportedEncoding)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IInputStreamReader> reader;
    ECode ec = CInputStreamReader::New(
            (IInputStream*)in.Get(), String("no-such-charset-xyz"),
            IID_IInputStreamReader, (IInterface**)&reader);
    EXPECT_EQ(E_UNSUPPORTED_ENCODING_EXCEPTION, ec);

    RemoveTestFile();
}

TEST(InputStreamReaderTest, ReadAfterClose)
{
    ASSERT_TRUE(SUCCEEDED(WriteTestFile()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), IID_IReader, (IInterface**)&reader)));

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'H', c);

    ICloseable* closeable = ICloseable::Probe(reader);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, reader->Read(c));

    RemoveTestFile();
}

/*
 * A file whose last bytes stop in the middle of a char: what was read before it
 * is the text, and the half char at the end is replaced with U+FFFD rather than
 * silently dropped or read as if the two bytes were the char.
 *
 * java's InputStreamReader answers "abc\uFFFD" for the bytes below
 * (well-formed prefix, then the first two bytes of a three byte sequence).
 */
TEST(InputStreamReaderTest, AHalfCharAtTheEndIsReplaced)
{
    static const Byte kHalf[] = {
        (Byte)'a', (Byte)'b', (Byte)'c',
        (Byte)0xE4, (Byte)0xB8,             // the first two bytes of U+4E2D
    };
    static const char* kFile = "test_isr_half.txt";

    {
        AutoPtr<IOutputStream> out;
        ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
                String(kFile), IID_IOutputStream, (IInterface**)&out)));
        Array<Byte> bytes((Integer)(sizeof(kHalf) / sizeof(kHalf[0])));
        for (Integer i = 0;  i < bytes.GetLength();  i++) {
            bytes[i] = kHalf[i];
        }
        ASSERT_TRUE(SUCCEEDED(out->Write(bytes, 0, bytes.GetLength())));
        ASSERT_TRUE(SUCCEEDED(out->Close()));
    }

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kFile), IID_IInputStream, (IInterface**)&in)));
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), IID_IReader, (IInterface**)&reader)));

    // A reader answers what it has, so the chars are collected until the end
    // of the file instead of being expected in one call.
    Array<Char> buffer(8);
    Array<Char> collected(16);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        for (Integer i = 0;  i < n && total < collected.GetLength();  i++) {
            collected[total++] = buffer[i];
        }
    }

    ASSERT_EQ(4, total);
    EXPECT_EQ((Integer)'a', (Integer)collected[0]);
    EXPECT_EQ((Integer)'b', (Integer)collected[1]);
    EXPECT_EQ((Integer)'c', (Integer)collected[2]);
    EXPECT_EQ((Integer)0xFFFD, (Integer)collected[3]);

    AutoPtr<IFile> f;
    if (SUCCEEDED(CFile::New(String(kFile), IID_IFile, (IInterface**)&f))) {
        Boolean deleted = false;
        f->Delete(&deleted);
    }
}



int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
