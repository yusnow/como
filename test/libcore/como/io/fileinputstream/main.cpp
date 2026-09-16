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

#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CFileOutputStream.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include <comosp.h>
#include <comotypes.h>
#include <string.h>
#include <test/gtest.h>

using namespace como;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CFileOutputStream;
using como::io::E_FILE_NOT_FOUND_EXCEPTION;
using como::io::E_IO_EXCEPTION;
using como::io::IFile;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IInputStream;
using como::io::IOutputStream;

static const char* LICENSE[] = {
    "//=========================================================================",
    "// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project",
    "//",
    "// Licensed under the Apache License, Version 2.0 (the \"License\");",
    "// you may not use this file except in compliance with the License.",
    "// You may obtain a copy of the License at",
    "//",
    "//      http://www.apache.org/licenses/LICENSE-2.0",
    "//",
    "// Unless required by applicable law or agreed to in writing, software",
    "// distributed under the License is distributed on an \"AS IS\" BASIS,",
    "// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.",
    "// See the License for the specific language governing permissions and",
    "// limitations under the License.",
    "//=========================================================================",
};

/*
 * The tests below build the file they read from themselves, so they do not
 * depend on a fixture in the tree or on what a previous run left behind. The
 * file lives in /tmp because the tests are started from the binary directory,
 * which the build system owns.
 */
static const char* kTempFile = "/tmp/como_fis_test.bin";

static void RemoveTempFile()
{
    AutoPtr<IFile> file;
    if (SUCCEEDED(CFile::New(String(kTempFile), IID_IFile, (IInterface**)&file))) {
        Boolean deleted = false;
        file->Delete(&deleted);
    }
}

static ECode WriteTempFile(const Byte* bytes, Integer length)
{
    AutoPtr<IOutputStream> out;
    ECode ec = CFileOutputStream::New(
            String(kTempFile), IID_IOutputStream, (IInterface**)&out);
    if (FAILED(ec)) {
        return ec;
    }

    Array<Byte> buffer(length);
    if (buffer.IsNull() && length > 0) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0;  i < length;  i++) {
        buffer[i] = bytes[i];
    }

    ec = out->Write(buffer, 0, length);
    if (FAILED(ec)) {
        return ec;
    }
    return out->Close();
}

static ECode WriteTextTempFile(const char* text)
{
    return WriteTempFile((const Byte*)text, (Integer)strlen(text));
}

static AutoPtr<IInputStream> OpenTempFile()
{
    AutoPtr<IInputStream> in;
    CFileInputStream::New(String(kTempFile), IID_IInputStream, (IInterface**)&in);
    return in;
}

TEST(FileInputStreamTest, ReadsOneByteAtATime)
{
    RemoveTempFile();

    const Byte bytes[] = { (Byte)0x01, (Byte)0x7F, (Byte)0xFF };
    ASSERT_TRUE(SUCCEEDED(WriteTempFile(bytes, 3)));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    // Read(Integer&) reports the byte as an unsigned value, so 0xFF comes back
    // as 255 and not as -1, which is reserved for the end of the file.
    const Integer expected[] = { 0x01, 0x7F, 0xFF };
    for (Integer i = 0;  i < 3;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(expected[i], value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, ReadIntoABufferStopsAtTheEndOfTheFile)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abcdef")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(4);
    Integer n = 0;

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(4, n);
    EXPECT_EQ((Byte)'a', buffer[0]);
    EXPECT_EQ((Byte)'b', buffer[1]);
    EXPECT_EQ((Byte)'c', buffer[2]);
    EXPECT_EQ((Byte)'d', buffer[3]);

    // Only the two bytes that are left are handed over, the buffer is not
    // filled up with anything.
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(2, n);
    EXPECT_EQ((Byte)'e', buffer[0]);
    EXPECT_EQ((Byte)'f', buffer[1]);

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(-1, n);

    // A zero length read is answered with zero even at the end of the file.
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 0, n)));
    EXPECT_EQ(0, n);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, ReadWithAnOffsetLeavesTheRestOfTheBufferAlone)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abc")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(6);
    for (Integer i = 0;  i < 6;  i++) {
        buffer[i] = (Byte)0xEE;
    }

    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 2, 3, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ((Byte)'a', buffer[2]);
    EXPECT_EQ((Byte)'b', buffer[3]);
    EXPECT_EQ((Byte)'c', buffer[4]);

    EXPECT_EQ((Byte)0xEE, buffer[0]);
    EXPECT_EQ((Byte)0xEE, buffer[1]);
    EXPECT_EQ((Byte)0xEE, buffer[5]);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, ReadWithARangeOutsideTheBufferIsRejected)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abc")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(3);
    Integer n = 0;

    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 2, 5, n));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, -1, 2, n));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 0, -1, n));

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, AvailableCountsTheBytesThatAreLeft)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abcde")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    Integer available = -1;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(5, available);

    Array<Byte> buffer(2);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(2, n);

    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(3, available);

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(2, n);
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(1, available);

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(1, n);
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(0, available);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, SkipMovesTheFilePosition)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abcdefgh")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(3, skipped)));
    EXPECT_EQ(3, skipped);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ((Integer)'d', value);

    // Skipping nothing reports nothing.
    ASSERT_TRUE(SUCCEEDED(in->Skip(0, skipped)));
    EXPECT_EQ(0, skipped);

    // Skipping past the end is allowed, and reading there reports the end.
    ASSERT_TRUE(SUCCEEDED(in->Skip(100, skipped)));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, ClosedStreamRefusesFurtherReads)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abc")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    // Closing twice is not an error.
    EXPECT_TRUE(SUCCEEDED(in->Close()));

    Integer value = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(value));

    Array<Byte> buffer(2);
    Integer n = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(buffer, n));

    Integer available = -1;
    EXPECT_EQ(E_IO_EXCEPTION, in->Available(available));

    Long skipped = -1;
    EXPECT_EQ(E_IO_EXCEPTION, in->Skip(1, skipped));

    RemoveTempFile();
}

TEST(FileInputStreamTest, MarkIsNotSupported)
{
    RemoveTempFile();
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile("abc")));

    AutoPtr<IInputStream> in = OpenTempFile();
    ASSERT_TRUE(in != nullptr);

    Boolean supported = true;
    ASSERT_TRUE(SUCCEEDED(in->IsMarkSupported(supported)));
    EXPECT_FALSE(supported);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ((Integer)'a', value);

    // Mark does nothing on a file stream, so reading simply goes on ...
    ASSERT_TRUE(SUCCEEDED(in->Mark(1)));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ((Integer)'b', value);

    // ... and there is nothing to go back to.
    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());

    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ((Integer)'c', value);

    ASSERT_TRUE(SUCCEEDED(in->Close()));
    RemoveTempFile();
}

/**
 * The text of a file comes back out of the stream byte for byte, and the
 * stream knows how much of the file is left: the file is built by the test
 * itself, so that the test does not depend on the directory it is started
 * from.
 */
TEST(FileInputStreamTest, FileInputStreamReadTest)
{
    RemoveTempFile();

    String licenseText;
    for (Integer i = 0;  i < (Integer)(sizeof(LICENSE) / sizeof(LICENSE[0]));  i++) {
        licenseText = licenseText + String(LICENSE[i]) + String("\n");
    }
    ASSERT_TRUE(SUCCEEDED(WriteTextTempFile(licenseText.string())));

    AutoPtr<IInputStream> input = OpenTempFile();
    ASSERT_TRUE(input != nullptr);

    Integer number = 0;
    ASSERT_TRUE(SUCCEEDED(input->Available(number)));
    EXPECT_EQ(licenseText.GetByteLength(), number);

    Array<Byte> buffer(100);
    ASSERT_TRUE(SUCCEEDED(input->Read(buffer, 0, 75, number)));
    EXPECT_EQ((Integer)strlen(LICENSE[0]), number);
    EXPECT_STREQ(LICENSE[0], String(buffer, 0, number).string());

    ASSERT_TRUE(SUCCEEDED(input->Close()));
    RemoveTempFile();
}

TEST(FileInputStreamTest, OpeningAMissingFileFails)
{
    RemoveTempFile();

    AutoPtr<IInputStream> in;
    EXPECT_EQ(E_FILE_NOT_FOUND_EXCEPTION, CFileInputStream::New(
            String(kTempFile), IID_IInputStream, (IInterface**)&in));
    EXPECT_TRUE(in == nullptr);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
