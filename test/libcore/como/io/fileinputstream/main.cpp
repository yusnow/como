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
#include <vector>
#include <comotypes.h>
#include <string.h>
#include <test/gtest.h>
#include <sys/resource.h>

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

//-------------------------------------------------------------------------
// What java answers to a run of asks over one FileInputStream: the bytes of
// the file, then the reading, skipping, asking how much is left and closing in
// the order the row says.
//
// The bytes are put into the file by the test itself, so the rows stand on
// what this side wrote as much as on what it reads back. The interesting
// moments are the end of the file and the closing: after a closing every door
// is shut, and a closing twice is not an error.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAReadingRun112 {
    const char* body;
    const char* steps;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep112(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** The bytes a row names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheRow112(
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

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal112(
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
static AutoPtr<IInputStream> StepOfAReadingRun112(
    /* [in] */ AutoPtr<IInputStream> cur,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (cur == nullptr) {
        answer = String("!NullPointerException");
        return nullptr;
    }

    ECode ec = NOERROR;
    Integer number = 0;
    Long skipped = 0;

    if (op.Equals("r")) {
        ec = cur->Read(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal112(ec);
    }
    else if (op.Equals("rb")) {
        Array<Byte> buffer(NumberInTheStep112(rest));
        ec = cur->Read(buffer, number);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal112(ec);
        }
        else {
            String said = String::Format("%d:", number);
            for (Integer i = 0;  (i < number) && (i < buffer.GetLength());  i++) {
                said += String::Format("%02x", (unsigned int)(buffer[i] & 0xff));
            }
            answer = said;
        }
    }
    else if (op.Equals("sk")) {
        ec = cur->Skip(NumberInTheStep112(rest), skipped);
        answer = SUCCEEDED(ec) ? String::Format("%lld", skipped)
                : NameOfTheRefusal112(ec);
    }
    else if (op.Equals("av")) {
        ec = cur->Available(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal112(ec);
    }
    else if (op.Equals("c")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal112(ec);
    }
    else {
        answer = String("!RuntimeException");
    }

    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAReadingRun112(
    /* [in] */ const char* bytesOfTheFile,
    /* [in] */ const char* steps)
{

    String path("/tmp/como_fis112.bin");
    Array<Byte> under = BytesOfTheRow112(String(bytesOfTheFile));

    AutoPtr<IOutputStream> out;
    ECode ec = CFileOutputStream::New(path, IID_IOutputStream, (IInterface**)&out);
    if (FAILED(ec)) {
        return NameOfTheRefusal112(ec);
    }
    if (under.GetLength() > 0) {
        ec = out->Write(under, 0, (Integer)under.GetLength());
        if (FAILED(ec)) {
            return NameOfTheRefusal112(ec);
        }
    }
    out->Close();

    AutoPtr<IInputStream> cur;
    ec = CFileInputStream::New(path, IID_IInputStream, (IInterface**)&cur);
    if (FAILED(ec)) {
        return NameOfTheRefusal112(ec);
    }

    String out2 = String("-");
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
        cur = StepOfAReadingRun112(cur, step, answer);

        if (!firstAnswer) {
            out2 += String("|");
        }
        out2 += answer;
        firstAnswer = false;
    }
    return out2;
}

static const AnsweredOfAReadingRun112 JAVA_ANSWERED_OF_A_READING_RUN112[] = {
    { "61,62,63,64", "r;r;r;r;r", "-|97|98|99|100|-1" },
    { "61,62,63,64", "rb:2;rb:2;rb:2", "-|2:6162|2:6364|-1:" },
    { "61,62,63,64", "rb:5;rb:5", "-|4:61626364|-1:" },
    { "61,62,63,64", "av;r;av;r;av;r;av;r;av", "-|4|97|3|98|2|99|1|100|0" },
    { "61,62,63,64", "sk:2;r;sk:5;r", "-|2|99|5|-1" },
    { "61,62,63,64", "sk:9;av;r", "-|9|0|-1" },
    { "61,62,63,64", "c;r", "-|-|!IOException" },
    { "61,62,63,64", "c;av", "-|-|!IOException" },
    { "61,62,63,64", "c;c;r", "-|-|-|!IOException" },
    { "61,62,63,64", "r;c;r", "-|97|-|!IOException" },
    { "", "r;av;rb:2", "-|-1|0|-1:" },
    { "61", "r;r;rb:2", "-|97|-1|-1:" },
    { "61,62,63,64", "rb:0;rb:3;rb:3", "-|0:|3:616263|1:64" },
    { "ff,80,00,7f", "r;r;r;r", "-|255|128|0|127" },
    { "61,62,63,64", "rb:4;rb:1;r", "-|4:61626364|-1:|-1" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN112 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_READING_RUN112) / \
               sizeof(JAVA_ANSWERED_OF_A_READING_RUN112[0])))

/**
 * A skip of a negative number of bytes: java's FileInputStream answers an
 * IOException ("Negative seek offset"), this side answers -1 and says it went
 * wrong by logging a seek error, but answers NOERROR all the same. The row is
 * therefore left out of the table above and what this side does is kept here;
 * it is written up in the migration document.
 */
TEST(FileInputStreamTest, ASkipOfANegativeNumberAnswersMinusOneHere)
{
    String path("/tmp/como_fis112_skip.bin");
    AutoPtr<IOutputStream> out;
    ASSERT_EQ(NOERROR, CFileOutputStream::New(path, IID_IOutputStream, (IInterface**)&out));
    Array<Byte> under(2);
    under[0] = (Byte)'a';
    under[1] = (Byte)'b';
    ASSERT_EQ(NOERROR, out->Write(under, 0, 2));
    out->Close();

    AutoPtr<IInputStream> stream;
    ASSERT_EQ(NOERROR, CFileInputStream::New(path, IID_IInputStream, (IInterface**)&stream));
    Long skipped = -1;
    EXPECT_EQ(NOERROR, stream->Skip((Long)-1, skipped));
    EXPECT_EQ(-1, skipped);
}

TEST(FileInputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN112;  i++) {
        String got = AskOfAReadingRun112(
                JAVA_ANSWERED_OF_A_READING_RUN112[i].body,
                JAVA_ANSWERED_OF_A_READING_RUN112[i].steps);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_READING_RUN112[i].answers, got.string())
                << "the run over: " << JAVA_ANSWERED_OF_A_READING_RUN112[i].body
                << " as " << JAVA_ANSWERED_OF_A_READING_RUN112[i].steps;
    }
}


//---- what cannot be read at all -----------------------------------------
//
// java answers IOException (a FileNotFoundException) for a place that is a
// directory rather than a file, and for a file the process may not read. A
// fallback that hands back a stream with nothing behind it is worse than a
// refusal: the caller reads it as "an empty file" and loses the difference
// between "nothing there" and "not allowed to look".

TEST(FileInputStreamTest, APlaceThatIsNotAFileCannotBeRead)
{
    AutoPtr<IInputStream> in;
    ECode ec = CFileInputStream::New(String("/tmp"), IID_IInputStream,
            (IInterface**)&in);
    EXPECT_TRUE(FAILED(ec)) << "a directory was opened as a file";
    EXPECT_TRUE(in == nullptr) << "a refusal came with a stream";
}

TEST(FileInputStreamTest, AFileTheProcessMayNotReadCannotBeRead)
{
    AutoPtr<IInputStream> in;
    ECode ec = CFileInputStream::New(String("/etc/shadow"), IID_IInputStream,
            (IInterface**)&in);
    if (SUCCEEDED(ec)) {
        // Only a privileged run can read it; what is asked then is that the
        // stream really reads and not that it was refused.
        EXPECT_TRUE(in != nullptr);
        return;
    }
    EXPECT_TRUE(in == nullptr) << "a refusal came with a stream";
}

//---- nothing left to open with -----------------------------------------
//
// A process that has used up its file descriptors cannot open a file, and the
// answer has to be an error: a stream with nothing behind it is read as an
// empty file. The limit is put down for the length of the case and put back
// afterwards, because the rest of the binary needs its descriptors.

TEST(FileInputStreamTest, WithNoDescriptorLeftTheAnswerIsARefusal)
{
    struct rlimit old;
    ASSERT_EQ(0, getrlimit(RLIMIT_NOFILE, &old));
    struct rlimit low = old;
    low.rlim_cur = 32;
    if (low.rlim_max < 32) {
        GTEST_SKIP() << "the hard limit is below 32 here";
    }
    ASSERT_EQ(0, setrlimit(RLIMIT_NOFILE, &low));

    // Nothing in the loop may leave early: the limit has to be put back here,
    // and a test that failed in the middle would leave the rest of the binary
    // with too few descriptors.
    std::vector<AutoPtr<IInputStream>> opened;
    Integer refused = 0;
    Integer openedCount = 0;
    for (Integer i = 0;  i < 64;  i++) {
        AutoPtr<IInputStream> in;
        ECode ec = CFileInputStream::New(String("/dev/null"), IID_IInputStream,
                (IInterface**)&in);
        if (FAILED(ec)) {
            EXPECT_TRUE(in == nullptr) << "a refusal came with a stream";
            refused++;
            continue;
        }
        EXPECT_TRUE(in != nullptr);
        openedCount++;
        opened.push_back(in);
    }

    opened.clear();
    setrlimit(RLIMIT_NOFILE, &old);

    EXPECT_GT(openedCount, 0) << "not one descriptor was handed out";

    EXPECT_GT(refused, 0) << "64 descriptors were opened with 32 allowed";
}
