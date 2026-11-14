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
#include "como.io.COutputStreamWriter.h"
#include "como.io.IFile.h"
#include "como.io.IFileDescriptor.h"
#include "como.io.IFileOutputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IOutputStreamWriter.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include <comosp.h>
#include <vector>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CFileOutputStream;
using como::io::CInputStreamReader;
using como::io::COutputStreamWriter;
using como::io::E_FILE_NOT_FOUND_EXCEPTION;
using como::io::E_IO_EXCEPTION;
using como::io::IFile;
using como::io::IFileDescriptor;
using como::io::IFileOutputStream;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IOutputStreamWriter;
using como::io::IID_IReader;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IOutputStreamWriter;
using como::io::IReader;
using como::io::IWriter;

/*
 * Every test works on its own file and removes it again, so the suite does not
 * depend on anything checked into the tree or left behind by a previous run.
 * /tmp is used because the tests are run from the binary directory, which the
 * build system owns.
 */
static const char* kTestFile = "/tmp/como_fos_test.bin";
static const char* kMissingDirectoryFile = "/tmp/como_fos_no_such_dir/out.bin";

static const Integer kMaxFileBytes = 64;

static void RemoveTestFile()
{
    AutoPtr<IFile> file;
    if (SUCCEEDED(CFile::New(String(kTestFile), IID_IFile, (IInterface**)&file))) {
        Boolean deleted = false;
        file->Delete(&deleted);
    }
}

static Array<Byte> TextBytes(const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Byte> bytes(length);
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)text[i];
    }
    return bytes;
}

/**
 * Writes the given text to the test file through a fresh FileOutputStream and
 * closes it, which is what hands the bytes over to the file.
 */
static ECode WriteText(const char* text, Boolean append)
{
    AutoPtr<IOutputStream> out;
    ECode ec = append
            ? CFileOutputStream::New(String(kTestFile), true,
                    IID_IOutputStream, (IInterface**)&out)
            : CFileOutputStream::New(String(kTestFile),
                    IID_IOutputStream, (IInterface**)&out);
    if (FAILED(ec)) {
        return ec;
    }

    Array<Byte> bytes = TextBytes(text);
    if (bytes.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    ec = out->Write(bytes, 0, (Integer)bytes.GetLength());
    if (FAILED(ec)) {
        return ec;
    }
    return out->Close();
}

/**
 * Reads the whole test file back through a FileInputStream. That is what proves
 * a write reached the disk: FileOutputStream does not buffer anything, so a
 * byte missing here was never written.
 */
static Array<Byte> ReadBackBytes()
{
    AutoPtr<IInputStream> in;
    if (FAILED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in))) {
        return Array<Byte>();
    }

    Array<Byte> buffer(kMaxFileBytes);
    if (buffer.IsNull()) {
        in->Close();
        return Array<Byte>();
    }

    Integer n = 0;
    ECode ec = in->Read(buffer, n);
    in->Close();
    if (FAILED(ec)) {
        return Array<Byte>();
    }
    if (n < 0) {
        // An empty file reports the end of the stream instead of a count.
        n = 0;
    }

    Array<Byte> bytes(n);
    if (bytes.IsNull() && n > 0) {
        return Array<Byte>();
    }
    for (Integer i = 0;  i < n;  i++) {
        bytes[i] = buffer[i];
    }
    return bytes;
}

static void ExpectFileBytes(const Byte* expected, Integer length)
{
    Array<Byte> actual = ReadBackBytes();
    ASSERT_FALSE(actual.IsNull()) << "could not read " << kTestFile;

    Integer count = (Integer)actual.GetLength();
    if (length != count) {
        // Only a mismatch is worth reporting as text: both sides are small.
        String text(actual, 0, count);
        FAIL() << "expected " << length << " bytes, got " << count
               << " (\"" << text.string() << "\")";
    }
    for (Integer i = 0;  i < length;  i++) {
        EXPECT_EQ((Integer)(expected[i] & 0xff), (Integer)(actual[i] & 0xff))
                << "byte at index " << i;
    }
}

static void ExpectFileIs(const char* expected)
{
    Array<Byte> bytes = TextBytes(expected);
    ASSERT_FALSE(bytes.IsNull());
    ExpectFileBytes(bytes.GetPayload(), (Integer)bytes.GetLength());
}

TEST(FileOutputStreamTest, WritesACreatedFile)
{
    RemoveTestFile();

    ASSERT_TRUE(SUCCEEDED(WriteText("hello", false)));
    ExpectFileIs("hello");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, WritesOneByteAtATime)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    // Write(Integer) truncates to a byte, so 0xFF is stored as 0xFF and not
    // left as a negative number.
    ASSERT_TRUE(SUCCEEDED(out->Write((Integer)'a')));
    ASSERT_TRUE(SUCCEEDED(out->Write((Integer)'b')));
    ASSERT_TRUE(SUCCEEDED(out->Write((Integer)'c')));
    ASSERT_TRUE(SUCCEEDED(out->Write(0xFF)));
    ASSERT_TRUE(SUCCEEDED(out->Close()));

    const Byte expected[] = { (Byte)'a', (Byte)'b', (Byte)'c', (Byte)0xFF };
    ExpectFileBytes(expected, 4);

    RemoveTestFile();
}

TEST(FileOutputStreamTest, WritesAWindowOfAnArray)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    Array<Byte> buffer = TextBytes("xxABCxx");
    ASSERT_FALSE(buffer.IsNull());

    ASSERT_TRUE(SUCCEEDED(out->Write(buffer, 2, 3)));
    ASSERT_TRUE(SUCCEEDED(out->Close()));

    ExpectFileIs("ABC");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, WritesThroughTheFileObjectOverload)
{
    RemoveTestFile();

    AutoPtr<IFile> file;
    ASSERT_TRUE(SUCCEEDED(CFile::New(
            String(kTestFile), IID_IFile, (IInterface**)&file)));

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            (IFile*)file.Get(), IID_IOutputStream, (IInterface**)&out)));

    ASSERT_TRUE(SUCCEEDED(out->Write((Integer)'7')));
    ASSERT_TRUE(SUCCEEDED(out->Close()));

    ExpectFileIs("7");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, OpeningWithoutAppendTruncates)
{
    ASSERT_TRUE(SUCCEEDED(WriteText("abcdef", false)));
    ExpectFileIs("abcdef");

    // Reopening without append cuts the file back to the bytes written after
    // the open, so the "abcdef" above has to be gone.
    ASSERT_TRUE(SUCCEEDED(WriteText("xy", false)));
    ExpectFileIs("xy");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, AppendingKeepsTheExistingBytes)
{
    ASSERT_TRUE(SUCCEEDED(WriteText("abc", false)));
    ExpectFileIs("abc");

    ASSERT_TRUE(SUCCEEDED(WriteText("def", true)));
    ExpectFileIs("abcdef");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, FlushHandsTheBytesOverBeforeClose)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    Array<Byte> bytes = TextBytes("abc");
    ASSERT_FALSE(bytes.IsNull());
    ASSERT_TRUE(SUCCEEDED(out->Write(bytes, 0, 3)));

    // A file stream holds no buffer of its own, so flushing is enough for
    // another handle to see the bytes; closing is not required for that.
    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectFileIs("abc");

    ASSERT_TRUE(SUCCEEDED(out->Close()));

    RemoveTestFile();
}

TEST(FileOutputStreamTest, RejectsAWindowOutsideTheBuffer)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    Array<Byte> buffer = TextBytes("abc");
    ASSERT_FALSE(buffer.IsNull());

    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            out->Write(buffer, 2, 5));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            out->Write(buffer, -1, 2));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            out->Write(buffer, 0, -1));

    // An empty window is not an error and writes nothing.
    EXPECT_TRUE(SUCCEEDED(out->Write(buffer, 1, 0)));
    ASSERT_TRUE(SUCCEEDED(out->Close()));

    const Byte nothing[] = { 0 };
    ExpectFileBytes(nothing, 0);

    RemoveTestFile();
}

TEST(FileOutputStreamTest, ClosedStreamRefusesFurtherWrites)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    Array<Byte> bytes = TextBytes("ab");
    ASSERT_FALSE(bytes.IsNull());
    ASSERT_TRUE(SUCCEEDED(out->Write(bytes, 0, 2)));
    ASSERT_TRUE(SUCCEEDED(out->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, out->Write((Integer)'x'));
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(bytes, 0, 2));

    // Like Android's FileOutputStream, a closed stream only refuses a write
    // that would really put something out: a zero length write is accepted.
    EXPECT_TRUE(SUCCEEDED(out->Write(bytes, 0, 0)));

    ExpectFileIs("ab");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, CloseIsIdempotent)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    Array<Byte> bytes = TextBytes("ab");
    ASSERT_FALSE(bytes.IsNull());
    ASSERT_TRUE(SUCCEEDED(out->Write(bytes, 0, 2)));

    ASSERT_TRUE(SUCCEEDED(out->Close()));
    EXPECT_TRUE(SUCCEEDED(out->Close()));
    EXPECT_TRUE(SUCCEEDED(out->Close()));

    ExpectFileIs("ab");

    RemoveTestFile();
}

TEST(FileOutputStreamTest, GetFdReturnsTheOpenDescriptor)
{
    RemoveTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    AutoPtr<IFileOutputStream> fos = IFileOutputStream::Probe(out);
    ASSERT_TRUE(fos != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_TRUE(SUCCEEDED(fos->GetFD(fd)));
    ASSERT_TRUE(fd != nullptr);

    Boolean valid = false;
    ASSERT_TRUE(SUCCEEDED(fd->Valid(valid)));
    EXPECT_TRUE(valid);

    Integer raw = -1;
    ASSERT_TRUE(SUCCEEDED(fd->GetInt(raw)));
    EXPECT_GE(raw, 0);

    ASSERT_TRUE(SUCCEEDED(out->Close()));

    RemoveTestFile();
}

TEST(FileOutputStreamTest, OpeningAMissingDirectoryFails)
{
    AutoPtr<IOutputStream> out;
    EXPECT_EQ(E_FILE_NOT_FOUND_EXCEPTION, CFileOutputStream::New(
            String(kMissingDirectoryFile), IID_IOutputStream, (IInterface**)&out));
    EXPECT_TRUE(out == nullptr);
}

TEST(FileOutputStreamTest, OpeningADirectoryFails)
{
    // A directory cannot be opened for writing: the kernel refuses it, and the
    // failure has to reach the caller instead of leaving a broken stream.
    AutoPtr<IOutputStream> out;
    EXPECT_EQ(E_FILE_NOT_FOUND_EXCEPTION, CFileOutputStream::New(
            String("/tmp"), IID_IOutputStream, (IInterface**)&out));
    EXPECT_TRUE(out == nullptr);
}

TEST(FileOutputStreamTest, WriterAndReaderAgreeOnTheFile)
{
    RemoveTestFile();

    /*
     * COMO has no FileWriter/FileReader coclasses: Android's versions are
     * nothing but OutputStreamWriter/InputStreamReader wrapped around a file
     * stream, which is exactly what is put together here. It is also the only
     * place where the two halves of the file family meet, so a difference in
     * how they encode or decode shows up here.
     */
    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    AutoPtr<IOutputStreamWriter> osw;
    ASSERT_TRUE(SUCCEEDED(COutputStreamWriter::New(
            (IOutputStream*)out.Get(), String("UTF-8"),
            IID_IOutputStreamWriter, (IInterface**)&osw)));

    IWriter* writer = IWriter::Probe(osw);
    ASSERT_TRUE(writer != nullptr);
    ASSERT_TRUE(SUCCEEDED(writer->Write(String("line one\nline two\n"))));

    // Closing the writer closes the file stream underneath it.
    ASSERT_TRUE(SUCCEEDED(writer->Close()));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CInputStreamReader::New(
            (IInputStream*)in.Get(), String("UTF-8"),
            IID_IReader, (IInterface**)&reader)));

    // An InputStreamReader may hand its characters over in several rounds, so
    // the whole file is collected before it is compared.
    Array<Char> buffer(64);
    Array<Char> collected(64);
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

    EXPECT_EQ(18, total);
    String text(collected, 0, total);
    EXPECT_TRUE(text.Equals("line one\nline two\n"));

    Integer extra = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(extra)));
    EXPECT_EQ(-1, extra);

    RemoveTestFile();
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of writes through one FileOutputStream: whether
// the stream appends or starts the file over, what was already in the file,
// then the writes, the flushes and the closing in the order the row says.
//
// `n` reads the file back from outside the stream, so it shows what has
// really reached the file rather than what the stream believes it wrote.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAWritingRun113 {
    const char* append;
    const char* before;
    const char* steps;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep113(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return (Integer)strtol(text.string(), nullptr, radix);
}

/** The bytes a part of a row names, written as hexadecimal figures. */
static Array<Byte> BytesOfTheRow113(
    /* [in] */ const String& text)
{
    if (text.GetLength() == 0) {
        return Array<Byte>(0);
    }
    Integer count = 1;
    for (Integer i = 0;  i < text.GetLength();  i++) {
        if (text[i] == ',') {
            count++;
        }
    }
    Array<Byte> all(count);
    Integer at = 0;
    Integer put = 0;
    while (at < text.GetLength()) {
        Integer comma = text.IndexOf(",", at);
        if (comma < 0) {
            comma = text.GetLength();
        }
        all[put++] = (Byte)strtol(text.Substring(at, comma).string(), nullptr, 16);
        at = comma + 1;
    }
    return all;
}

/** The figures of the file, read back from outside the stream. */
static String WhatTheFileHolds113(
    /* [in] */ const String& path)
{
    AutoPtr<IInputStream> in;
    if (FAILED(CFileInputStream::New(path, IID_IInputStream, (IInterface**)&in))) {
        return String("!NoSuchElementException");
    }
    Array<Byte> all(1024);
    Integer number = 0;
    in->Read(all, number);
    in->Close();
    if (number < 0) {
        // an empty file answers -1 for the whole read, which is nought bytes
        number = 0;
    }

    String said = String::Format("%d:", number);
    for (Integer i = 0;  (i < number) && (i < all.GetLength());  i++) {
        said += String::Format("%02x", (unsigned int)(all[i] & 0xff));
    }
    return said;
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal113(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_IO_EXCEPTION) {
        return String("!IOException");
    }
    if (ec == como::io::E_FILE_NOT_FOUND_EXCEPTION) {
        return String("!FileNotFoundException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the stream the run has reached. */
static AutoPtr<IOutputStream> StepOfAWritingRun113(
    /* [in] */ AutoPtr<IOutputStream> cur,
    /* [in] */ const String& path,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (op.Equals("n")) {
        answer = WhatTheFileHolds113(path);
        return cur;
    }

    if (cur == nullptr) {
        answer = String("!NullPointerException");
        return nullptr;
    }

    ECode ec = NOERROR;

    if (op.Equals("w")) {
        Array<Byte> all = BytesOfTheRow113(rest);
        ec = cur->Write(all, 0, (Integer)all.GetLength());
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal113(ec);
    }
    else if (op.Equals("b")) {
        ec = cur->Write(NumberInTheStep113(rest, 16));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal113(ec);
    }
    else if (op.Equals("f")) {
        ec = cur->Flush();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal113(ec);
    }
    else if (op.Equals("c")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal113(ec);
    }
    else {
        answer = String("!RuntimeException");
    }

    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAWritingRun113(
    /* [in] */ Boolean append,
    /* [in] */ const char* before,
    /* [in] */ const char* steps)
{
    String path("/tmp/como_fos113.bin");

    // the file the run starts from is made here, then the stream is opened
    AutoPtr<IFile> file;
    if (SUCCEEDED(CFile::New(path, IID_IFile, (IInterface**)&file))) {
        Boolean deleted = false;
        file->Delete(&deleted);
    }
    Array<Byte> already = BytesOfTheRow113(String(before));
    if (already.GetLength() > 0) {
        AutoPtr<IOutputStream> first;
        ECode made = CFileOutputStream::New(path, IID_IOutputStream,
                (IInterface**)&first);
        if (FAILED(made)) {
            return NameOfTheRefusal113(made);
        }
        first->Write(already, 0, (Integer)already.GetLength());
        first->Close();
    }

    AutoPtr<IOutputStream> cur;
    ECode ec = CFileOutputStream::New(path, append, IID_IOutputStream,
            (IInterface**)&cur);
    String out = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal113(ec);
    if (FAILED(ec)) {
        cur = nullptr;
    }

    String all(steps);
    Boolean firstAnswer = false;
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String answer;
        cur = StepOfAWritingRun113(cur, path, step, answer);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfAWritingRun113 JAVA_ANSWERED_OF_A_WRITING_RUN113[] = {
    { "0", "", "w:61,62,63;n", "-|-|3:616263" },
    { "0", "61,62,63", "w:64;n", "-|-|1:64" },
    { "1", "61,62,63", "w:64;n", "-|-|4:61626364" },
    { "1", "", "w:61;n", "-|-|1:61" },
    { "0", "", "b:61;b:62;n", "-|-|-|2:6162" },
    { "0", "61,62,63", "b:64;n", "-|-|1:64" },
    { "1", "61,62,63", "b:64;n", "-|-|4:61626364" },
    { "0", "", "w:61,62;f;n;w:63;n", "-|-|-|2:6162|-|3:616263" },
    { "0", "", "w:61,62;c;n", "-|-|-|2:6162" },
    { "0", "", "w:61,62;c;c;n", "-|-|-|-|2:6162" },
    { "0", "", "n;n", "-|0:|0:" },
    { "1", "", "w:ff,80,00;n", "-|-|3:ff8000" },
    { "0", "", "w:;n", "-|-|0:" },
    { "0", "", "w:61,62,63;c;w:64", "-|-|-|!IOException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_WRITING_RUN113 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_WRITING_RUN113) / \
               sizeof(JAVA_ANSWERED_OF_A_WRITING_RUN113[0])))

TEST(FileOutputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_WRITING_RUN113;  i++) {
        const AnsweredOfAWritingRun113& row = JAVA_ANSWERED_OF_A_WRITING_RUN113[i];
        String got = AskOfAWritingRun113(String(row.append).Equals("1"),
                row.before, row.steps);
        EXPECT_STREQ(row.answers, got.string())
                << "the run: " << row.append << "|" << row.before << "|" << row.steps;
    }
}


//---- a device that refuses every byte ------------------------------------
//
// /dev/full is a file that answers ENOSPC to every write. A stream that hands
// the answer back is what java does (an IOException out of write); a stream
// that answers NOERROR says the bytes were written when they were not, and a
// caller that checks the answer has no way to know.

TEST(FileOutputStreamTest, AWriteThatTheDeviceRefusesIsNotAnsweredSuccess)
{
    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(String("/dev/full"),
            IID_IOutputStream, (IInterface**)&out)));

    Array<Byte> bytes = TextBytes("hello");
    ECode ec = out->Write(bytes);
    EXPECT_TRUE(FAILED(ec))
            << "the device refused every byte, the answer was success";

    out->Close();
}
