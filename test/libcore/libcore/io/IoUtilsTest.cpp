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

/**
 * What reading a whole file answers: the bytes of the file decoded as UTF-8,
 * every time, or a refusal when they cannot be read.
 *
 * Three things are kept in view. The first is the text itself, taken from a
 * table the same files produce on the other side (read whole, decoded as
 * UTF-8, counted in code points). That side decodes with Android's own UTF-8
 * branch rather than with a desktop JDK, because the two part company on four
 * shapes and the port follows Android: a character cut short by the end of the
 * file answers one replacement for every byte it was made of, a three-byte
 * U+D800 and an overlong two-byte U+002F are taken as they stand, and a value
 * past U+10FFFF answers a single replacement. The second is that a file of no
 * stated length - a pipe, a file under /proc - is read to its end, however long
 * it turns out to be. The third is that a read that fails is a refusal and not
 * an empty answer: a file that opens and cannot be read is not a file that
 * holds nothing.
 */
#include "como.io.IFileDescriptor.h"
#include "libcore.io.CIoBridge.h"
#include "libcore.io.IIoBridge.h"
#include "libcore/io/IoUtils.h"
#include <comosp.h>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Byte;
using como::Char;
using como::ECode;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::E_IO_EXCEPTION;
using como::io::IFileDescriptor;
using libcore::io::CIoBridge;
using libcore::io::IID_IIoBridge;
using libcore::io::IIoBridge;
using libcore::io::IoUtils;

namespace {

/** The flags of open(2), so a case says what it means. */
constexpr Integer OPEN_FOR_READING = 0;                  // O_RDONLY
constexpr Integer OPEN_FOR_WRITING = 1;                  // O_WRONLY
constexpr Integer NOT_BLOCKING = 0x800;                  // O_NONBLOCK
constexpr Integer ASK_FOR_THE_FLAGS = 3;                 // F_GETFL

/**
 * The body of one of the files the table is about. Every one of them is a
 * recipe the other side runs as well, so the two read the same bytes.
 */
Array<Byte> BodyOf(
    /* [in] */ const char* name)
{
    if (0 == strcmp("empty", name)) {
        return Array<Byte>(0);
    }
    if (0 == strcmp("one", name) || 0 == strcmp("lines", name)) {
        const char* text = (0 == strcmp("one", name)) ? "a" : "abc\n";
        Integer length = (Integer)strlen(text);
        Array<Byte> body(length);
        for (Integer i = 0; i < length; i++) {
            body[i] = (Byte)text[i];
        }
        return body;
    }
    if (0 == strcmp("chinese", name)) {
        // "中文测试" in UTF-8.
        const Byte bytes[] = {
            (Byte)0xe4, (Byte)0xb8, (Byte)0xad, (Byte)0xe6, (Byte)0x96,
            (Byte)0x87, (Byte)0xe6, (Byte)0xb5, (Byte)0x8b, (Byte)0xe8,
            (Byte)0xaf, (Byte)0x95 };
        Array<Byte> body(12);
        for (Integer i = 0; i < 12; i++) {
            body[i] = bytes[i];
        }
        return body;
    }
    if (0 == strcmp("nul", name)) {
        Array<Byte> body(4);
        body[0] = 'a';
        body[1] = 0;
        body[2] = 'b';
        body[3] = 0;
        return body;
    }
    if (0 == strcmp("two-byte", name)) {
        // U+00E9 in UTF-8.
        Array<Byte> body(2);
        body[0] = (Byte)0xc3;
        body[1] = (Byte)0xa9;
        return body;
    }
    if (0 == strcmp("four-byte", name)) {
        // U+1F600 in UTF-8.
        Array<Byte> body(4);
        body[0] = (Byte)0xf0;
        body[1] = (Byte)0x9f;
        body[2] = (Byte)0x98;
        body[3] = (Byte)0x80;
        return body;
    }
    if (0 == strcmp("bad-utf8", name)) {
        const Byte bytes[] = { (Byte)0xc3, 0x28, (Byte)0x80, (Byte)0xe2,
                               (Byte)0x82, (Byte)0xff, (Byte)0xf0, (Byte)0x9f,
                               (Byte)0x98, (Byte)0x80 };
        Array<Byte> body(10);
        for (Integer i = 0; i < 10; i++) {
            body[i] = bytes[i];
        }
        return body;
    }
    if (0 == strcmp("cut-short", name)) {
        // The same bytes, with the four-byte character cut short by the end of
        // the file.
        const Byte bytes[] = { (Byte)0xc3, 0x28, (Byte)0x80, (Byte)0xe2,
                               (Byte)0x82, (Byte)0xff, (Byte)0xf0, (Byte)0x9f };
        Array<Byte> body(8);
        for (Integer i = 0; i < 8; i++) {
            body[i] = bytes[i];
        }
        return body;
    }
    if (0 == strcmp("bad-continuation", name)) {
        const Byte bytes[] = { (Byte)0xe2, 0x28, (Byte)0xa1 };
        Array<Byte> body(3);
        for (Integer i = 0; i < 3; i++) {
            body[i] = bytes[i];
        }
        return body;
    }
    if (0 == strcmp("overlong", name)) {
        // U+002F written in two bytes, which Android also takes as it stands.
        const Byte bytes[] = { (Byte)0xc0, (Byte)0xaf };
        Array<Byte> body(2);
        for (Integer i = 0; i < 2; i++) {
            body[i] = bytes[i];
        }
        return body;
    }
    if (0 == strcmp("beyond-unicode", name)) {
        // U+110000, past the last code point there is.
        const Byte bytes[] = { (Byte)0xf4, (Byte)0x90, (Byte)0x80, (Byte)0x80 };
        Array<Byte> body(4);
        for (Integer i = 0; i < 4; i++) {
            body[i] = bytes[i];
        }
        return body;
    }
    if (0 == strcmp("100k", name)) {
        Array<Byte> body(100000);
        for (Integer i = 0; i < 100000; i++) {
            body[i] = (Byte)('a' + (i % 26));
        }
        return body;
    }

    // The rest are the alphabet round and round, of the length the name says,
    // the last of the "trail" one being a newline.
    Integer length = 0;
    Boolean trailing = false;
    if (0 == strcmp("trail", name)) {
        length = 100000;
        trailing = true;
    }
    else {
        length = atoi(name);
    }
    Array<Byte> body(length);
    for (Integer i = 0; i < length; i++) {
        body[i] = (Byte)('a' + (i % 26));
    }
    if (trailing && length > 0) {
        body[length - 1] = '\n';
    }
    return body;
}

/** A file of its own holding the given bytes, taken away when the case ends. */
class SomeFile
{
public:
    explicit SomeFile(
        /* [in] */ const Array<Byte>& body)
    {
        char path[] = "/tmp/comoIoUtilsFileXXXXXX";
        int fd = mkstemp(path);
        if (fd < 0) {
            return;
        }
        Integer written = 0;
        while (written < body.GetLength()) {
            ssize_t one = write(fd, body.GetPayload() + written,
                    (size_t)(body.GetLength() - written));
            if (one <= 0) {
                close(fd);
                return;
            }
            written += (Integer)one;
        }
        close(fd);
        mPath = String(path);
    }

    ~SomeFile()
    {
        if (!mPath.IsNull()) {
            unlink(mPath.string());
        }
    }

    Boolean IsMade() const
    {
        return !mPath.IsNull();
    }

    const String& Path() const
    {
        return mPath;
    }

private:
    String mPath;
};

/** A directory of its own, taken away when the case ends. */
class SomeDirectory
{
public:
    SomeDirectory()
    {
        char path[] = "/tmp/comoIoUtilsDirXXXXXX";
        if (nullptr == mkdtemp(path)) {
            return;
        }
        mPath = String(path);
    }

    ~SomeDirectory()
    {
        if (!mPath.IsNull()) {
            rmdir(mPath.string());
        }
    }

    Boolean IsMade() const
    {
        return !mPath.IsNull();
    }

    const String& Path() const
    {
        return mPath;
    }

private:
    String mPath;
};

/** A pipe under a name of its own, taken away when the case ends. */
class SomePipe
{
public:
    SomePipe()
    {
        char path[] = "/tmp/comoIoUtilsPipeXXXXXX";
        int fd = mkstemp(path);
        if (fd < 0) {
            return;
        }
        close(fd);
        unlink(path);
        if (0 != mkfifo(path, 0600)) {
            return;
        }
        mPath = String(path);
    }

    ~SomePipe()
    {
        if (!mPath.IsNull()) {
            unlink(mPath.string());
        }
    }

    Boolean IsMade() const
    {
        return !mPath.IsNull();
    }

    const String& Path() const
    {
        return mPath;
    }

private:
    String mPath;
};

/** What a thread writing into a pipe is told: where and how much. */
struct WhatIsWritten {
    String mPath;
    Integer mLength;
};

void* WriteTheWholeOfIt(
    /* [in] */ void* argument)
{
    WhatIsWritten* written = (WhatIsWritten*)argument;
    int fd = open(written->mPath.string(), O_WRONLY);
    if (fd < 0) {
        return nullptr;
    }
    Integer left = written->mLength;
    Integer index = 0;
    while (left > 0) {
        char block[1024];
        Integer count = (left < (Integer)sizeof(block)) ? left : (Integer)sizeof(block);
        for (Integer i = 0; i < count; i++) {
            block[i] = (char)('a' + ((index + i) % 26));
        }
        ssize_t one = write(fd, block, (size_t)count);
        if (one <= 0) {
            break;
        }
        index += (Integer)one;
        left -= (Integer)one;
    }
    close(fd);
    return nullptr;
}

/**
 * The rolling sum over the code points of a text, the same one the other side
 * prints: the sum is taken modulo 2^64, so the two sides cannot disagree about
 * what the number means.
 */
Long SumOf(
    /* [in] */ const String& text)
{
    unsigned long long sum = 0;
    for (Integer i = 0; i < text.GetLength(); i++) {
        sum = sum * 131 + (unsigned long long)text.GetChar(i);
    }
    return (Long)sum;
}

/** The first eight code points, each lowercase hex and a comma. */
String HeadOf(
    /* [in] */ const String& text)
{
    String head = String("");
    Integer count = (text.GetLength() < 8) ? text.GetLength() : 8;
    for (Integer i = 0; i < count; i++) {
        char one[16];
        snprintf(one, sizeof(one), "%x,", (unsigned int)text.GetChar(i));
        head += String(one);
    }
    return head;
}

String UnsignedOf(
    /* [in] */ Long value)
{
    char text[32];
    snprintf(text, sizeof(text), "%llu", (unsigned long long)value);
    return String(text);
}

/** The two ways of opening a file the cases need, through the bridge. */
AutoPtr<IFileDescriptor> OpenForReading(
    /* [in] */ const String& path)
{
    AutoPtr<IIoBridge> bridge;
    EXPECT_EQ(NOERROR, CIoBridge::New(IID_IIoBridge, (IInterface**)&bridge));
    AutoPtr<IFileDescriptor> fd;
    EXPECT_EQ(NOERROR, bridge->Open(path, OPEN_FOR_READING, &fd));
    return fd;
}

/**
 * The flags the descriptor really carries, asked of the system with the number
 * the descriptor holds.
 */
Integer FlagsOf(
    /* [in] */ AutoPtr<IFileDescriptor>& fd)
{
    Integer number = -1;
    EXPECT_EQ(NOERROR, fd->GetInt(number));
    if (number < 0) {
        return -1;
    }
    return fcntl(number, ASK_FOR_THE_FLAGS);
}

} // namespace

//-------------------------------------------------------------------------
// What reading each of the files whole answers, one row per file: the name,
// the number of code points, the rolling sum over them, and the first eight.
// The rows come from the other side, where the same bytes were written and
// read with the same two steps (read whole, decode as UTF-8).
//-------------------------------------------------------------------------

struct IuRow {
    const char* mName;
    Integer mChars;
    const char* mSum;
    const char* mHead;
};

static const IuRow IU_ROWS[] = {
    { "empty", 0, "0", "" },
    { "one", 1, "97", "61," },
    { "lines", 4, "219759584", "61,62,63,a," },
    { "chinese", 4, "45440777780", "4e2d,6587,6d4b,8bd5," },
    { "nul", 4, "218077665", "61,0,62,0," },
    { "two-byte", 1, "233", "e9," },
    { "four-byte", 1, "128512", "1f600," },
    { "8192", 8192, "5754769611119611728", "61,62,63,64,65,66,67,68," },
    { "8193", 8193, "16005056108287071827", "61,62,63,64,65,66,67,68," },
    { "100k", 100000, "2290745213873275768", "61,62,63,64,65,66,67,68," },
    { "trail", 100000, "2290745213873275678", "61,62,63,64,65,66,67,68," },
    { "bad-utf8", 6, "2528389932768474", "fffd,28,fffd,fffd,fffd,1f600," },
    { "cut-short", 7, "331219081184485378",
      "fffd,28,fffd,fffd,fffd,fffd,fffd," },
    { "overlong", 1, "47", "2f," },
    { "beyond-unicode", 1, "65533", "fffd," },
    { "bad-continuation", 3, "1124682586", "fffd,28,fffd," },
};

TEST(IoUtilsTest, WhatIsReadFromAWholeFile)
{
    for (const IuRow& row : IU_ROWS) {
        SomeFile file(BodyOf(row.mName));
        ASSERT_TRUE(file.IsMade()) << row.mName;

        String text;
        ECode ec = IoUtils::ReadFileAsString(file.Path(), &text);
        EXPECT_EQ(NOERROR, ec) << row.mName;
        if (FAILED(ec)) {
            continue;
        }

        EXPECT_EQ(row.mChars, text.GetLength()) << row.mName;
        EXPECT_STREQ(row.mSum, UnsignedOf(SumOf(text)).string()) << row.mName;
        EXPECT_STREQ(row.mHead, HeadOf(text).string()) << row.mName;
    }
}

/**
 * A file that opens and then cannot be read is a refusal, not an empty answer.
 * /proc/self/mem is the shape: fstat says it is empty, and the first read is
 * refused by the system.
 */
TEST(IoUtilsTest, AFileThatCannotBeReadIsNotAnsweredAsEmpty)
{
    String text;
    EXPECT_EQ(E_IO_EXCEPTION,
            IoUtils::ReadFileAsString(String("/proc/self/mem"), &text));

    SomeDirectory directory;
    ASSERT_TRUE(directory.IsMade());
    EXPECT_NE(NOERROR,
            IoUtils::ReadFileAsString(directory.Path(), &text));

    EXPECT_NE(NOERROR, IoUtils::ReadFileAsString(
            String("/tmp/como-no-such-file-for-io-utils"), &text));
}

/**
 * A file that states no length - everything under /proc does that - is read to
 * its end. The oracle here is the same file read by hand, byte by byte.
 */
TEST(IoUtilsTest, AFileOfNoStatedLengthIsReadToItsEnd)
{
    const char* PATH = "/proc/self/cmdline";

    Array<Byte> body(65536);
    Integer count = 0;
    int fd = open(PATH, O_RDONLY);
    ASSERT_GE(fd, 0);
    while (count < body.GetLength()) {
        ssize_t one = read(fd, body.GetPayload() + count,
                (size_t)(body.GetLength() - count));
        if (one <= 0) {
            break;
        }
        count += (Integer)one;
    }
    close(fd);
    ASSERT_GT(count, 0);

    String text;
    ASSERT_EQ(NOERROR, IoUtils::ReadFileAsString(String(PATH), &text));

    ASSERT_EQ(count, text.GetLength());
    for (Integer i = 0; i < count; i++) {
        ASSERT_EQ((Char)(body[i] & 0xff), text.GetChar(i)) << "i=" << i;
    }
}

/**
 * A pipe states no length either, and it can hold more than the eight thousand
 * bytes a first guess would take: what comes out has to be the whole of it.
 */
TEST(IoUtilsTest, AFileOfNoStatedLengthThatKeepsGoingIsReadWhole)
{
    const Integer LENGTHS[] = { 9000, 20000 };

    for (Integer length : LENGTHS) {
        SomePipe pipe;
        ASSERT_TRUE(pipe.IsMade());

        WhatIsWritten written;
        written.mPath = pipe.Path();
        written.mLength = length;

        pthread_t writer;
        ASSERT_EQ(0, pthread_create(&writer, nullptr, WriteTheWholeOfIt, &written));

        String text;
        ECode ec = IoUtils::ReadFileAsString(pipe.Path(), &text);
        pthread_join(writer, nullptr);

        EXPECT_EQ(NOERROR, ec) << "length=" << length;
        EXPECT_EQ(length, text.GetLength()) << "length=" << length;
        if (length == text.GetLength()) {
            for (Integer i = 0; i < length; i++) {
                if (text.GetChar(i) != (Char)('a' + (i % 26))) {
                    EXPECT_EQ((Char)('a' + (i % 26)), text.GetChar(i))
                            << "length=" << length << " i=" << i;
                    break;
                }
            }
        }
    }
}

/**
 * Turning blocking on and off is what the flags of the descriptor say, and a
 * descriptor that is no longer open cannot be asked.
 */
TEST(IoUtilsTest, SetBlockingSetsAndClearsTheFlag)
{
    SomeFile file(BodyOf("one"));
    ASSERT_TRUE(file.IsMade());

    AutoPtr<IFileDescriptor> fd = OpenForReading(file.Path());
    ASSERT_TRUE(fd != nullptr);

    Integer flags = FlagsOf(fd);
    ASSERT_GE(flags, 0);
    ASSERT_EQ(0, flags & NOT_BLOCKING);

    EXPECT_EQ(NOERROR, IoUtils::SetBlocking(fd, false));
    flags = FlagsOf(fd);
    ASSERT_GE(flags, 0);
    EXPECT_NE(0, flags & NOT_BLOCKING);

    EXPECT_EQ(NOERROR, IoUtils::SetBlocking(fd, true));
    flags = FlagsOf(fd);
    ASSERT_GE(flags, 0);
    EXPECT_EQ(0, flags & NOT_BLOCKING);

    IoUtils::CloseQuietly(fd);
    EXPECT_EQ(E_IO_EXCEPTION, IoUtils::SetBlocking(fd, false));
}

/**
 * Closing what is not there is not an error, and closing what is there leaves
 * it closed.
 */
TEST(IoUtilsTest, WhatCloseDoesWithADescriptor)
{
    EXPECT_EQ(NOERROR, IoUtils::Close(nullptr));
    IoUtils::CloseQuietly(nullptr);

    SomeFile file(BodyOf("one"));
    ASSERT_TRUE(file.IsMade());

    AutoPtr<IFileDescriptor> fd = OpenForReading(file.Path());
    ASSERT_TRUE(fd != nullptr);

    Boolean valid = true;
    ASSERT_EQ(NOERROR, fd->Valid(valid));
    ASSERT_TRUE(valid);

    EXPECT_EQ(NOERROR, IoUtils::Close(fd));
    ASSERT_EQ(NOERROR, fd->Valid(valid));
    EXPECT_FALSE(valid);

    // A descriptor already closed is not closed again, and that is not an
    // error either.
    EXPECT_EQ(NOERROR, IoUtils::Close(fd));
    IoUtils::CloseQuietly(fd);
}
