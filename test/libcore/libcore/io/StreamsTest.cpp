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
 * What the helpers over streams answer: reading a window whole, reading what is
 * left, skipping without reading it into the caller's hands, copying, and
 * reading a line.
 *
 * Four things are kept in view here.
 *
 * The first is that a window is a window. A reading is over the body it was
 * given, and the bounds are asked of the body before the stream is asked for
 * anything: a window that is not over the body is refused as a window and not
 * as a stream that failed, and nothing is taken out of the stream to find that
 * out.
 *
 * The second is that a body that is not there is refused. Every one of these
 * helpers takes the body and the streams by pointer, so a caller that hands
 * over nothing has to be told so rather than have the process taken with it.
 *
 * The third is that the count says what happened. A reading that stops short of
 * the window is an end of the stream; a skipping that reaches the end answers
 * how far it got, not how far it was asked to go.
 *
 * The fourth is that what is closed is closed. The two readings that take a
 * whole stream or a whole reader close what they were given, and the caller can
 * see that in what the stream answers next; the reading that says it leaves it
 * open really does leave it open.
 */
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CStringReader.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include "libcore/io/Streams.h"
#include <comotypes.h>
#include <gtest/gtest.h>
#include <string.h>
#include <unistd.h>
#include <cstdlib>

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
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CByteArrayInputStream;
using como::io::CByteArrayOutputStream;
using como::io::CFileInputStream;
using como::io::CStringReader;
using como::io::E_EOF_EXCEPTION;
using como::io::IByteArrayOutputStream;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IInputStream;
using como::io::IID_IReader;
using como::io::IID_IOutputStream;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IReader;
using libcore::io::Streams;

namespace {

/** The bytes of a text, as a body of bytes. */
Array<Byte> BodyOf(
    /* [in] */ const char* text)
{
    size_t length = strlen(text);
    Array<Byte> body((Integer)length);
    for (size_t i = 0; i < length; i++) {
        body.Set((Long)i, (Byte)text[i]);
    }
    return body;
}

/** A body of length bytes, every one of them the same. */
Array<Byte> BodyOfLength(
    /* [in] */ Integer length,
    /* [in] */ Byte fill)
{
    Array<Byte> body(length);
    for (Integer i = 0; i < length; i++) {
        body.Set((Long)i, fill);
    }
    return body;
}

/** The first count bytes of a body, as a text. */
String TextOf(
    /* [in] */ const Array<Byte>& body,
    /* [in] */ Integer count)
{
    char text[64];
    Integer length = (count < (Integer)sizeof(text) - 1) ? count : (Integer)sizeof(text) - 1;
    for (Integer i = 0; i < length; i++) {
        text[i] = (char)body[i];
    }
    text[length] = '\0';
    return String(text);
}

/** A stream that reads the body it was given. */
AutoPtr<IInputStream> AnInputOf(
    /* [in] */ const Array<Byte>& body)
{
    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(body, IID_IInputStream,
            (IInterface**)&in));
    return in;
}

/** A stream that reads the bytes of a text. */
AutoPtr<IInputStream> AnInputOfText(
    /* [in] */ const char* text)
{
    return AnInputOf(BodyOf(text));
}

/** A stream that reads the bytes of a file, and says so when it is closed. */
AutoPtr<IInputStream> AnInputOfAFile(
    /* [in] */ const String& path)
{
    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CFileInputStream::New(path, IID_IInputStream,
            (IInterface**)&in));
    return in;
}

/** A reader over a text. */
AutoPtr<IReader> AReaderOf(
    /* [in] */ const String& text)
{
    AutoPtr<IReader> reader;
    EXPECT_EQ(NOERROR, CStringReader::New(text, IID_IReader, (IInterface**)&reader));
    return reader;
}

/** A stream that collects what is written into it. */
AutoPtr<IOutputStream> ACollector(
    /* [out] */ AutoPtr<IByteArrayOutputStream>& collector)
{
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
            (IInterface**)&collector));
    return IOutputStream::Probe(collector);
}

/** What a collector has collected, as a text of the given length. */
String CollectedAsText(
    /* [in] */ IByteArrayOutputStream* collector,
    /* [in] */ Integer count)
{
    String text;
    Array<Byte>* held = nullptr;
    EXPECT_EQ(NOERROR, collector->ToByteArray(&held));
    if (nullptr != held) {
        Array<Byte> body = *held;
        delete held;
        text = TextOf(body, count);
    }
    return text;
}

/** The length of what a collector has collected. */
Integer CollectedLength(
    /* [in] */ IByteArrayOutputStream* collector)
{
    Integer length = -1;
    EXPECT_EQ(NOERROR, collector->GetSize(length));
    return length;
}

/**
 * A file of its own, holding the given bytes, made where the system puts
 * temporary files, and taken away again when the case is done with it.
 */
class SomeFile
{
public:
    explicit SomeFile(
        /* [in] */ const Array<Byte>& body)
    {
        char path[] = "/tmp/comoStreamsTestXXXXXX";
        int fd = mkstemp(path);
        if (fd < 0) {
            return;
        }
        if (body.GetLength() > 0 &&
                (size_t)write(fd, body.GetPayload(), (size_t)body.GetLength()) !=
                        (size_t)body.GetLength()) {
            close(fd);
            return;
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

    SomeFile(const SomeFile&) = delete;

    SomeFile& operator=(const SomeFile&) = delete;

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

} // namespace

/**
 * A byte read one at a time comes back as a number from 0 to 255, and an end of
 * the stream comes back as -1 - never as one of those numbers, which is why the
 * byte is taken apart from the count.
 */
TEST(StreamsTest, TestASingleByteComesBackAsAnUnsignedNumber)
{
    Array<Byte> body(4);
    body.Set(0, (Byte)0x00);
    body.Set(1, (Byte)0x7f);
    body.Set(2, (Byte)0x80);
    body.Set(3, (Byte)0xff);
    AutoPtr<IInputStream> in = AnInputOf(body);
    ASSERT_TRUE(in != nullptr);

    Integer value = -2;
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(0, value);
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(127, value);
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(128, value);
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(255, value);
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(-1, value);
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(-1, value);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadSingleByte(in, nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadSingleByte(nullptr, &value));
}

/**
 * A byte written one at a time is the lowest eight bits of what was given: the
 * rest of the number is not a byte and is not written anywhere.
 */
TEST(StreamsTest, TestASingleByteIsWrittenAsItsLowestEightBits)
{
    AutoPtr<IByteArrayOutputStream> collector;
    AutoPtr<IOutputStream> out = ACollector(collector);
    ASSERT_TRUE(out != nullptr);

    EXPECT_EQ(NOERROR, Streams::WriteSingleByte(out, 0x1ff));
    EXPECT_EQ(NOERROR, Streams::WriteSingleByte(out, -1));
    EXPECT_EQ(NOERROR, Streams::WriteSingleByte(out, 0x41));
    EXPECT_EQ(3, CollectedLength(collector));

    Array<Byte>* held = nullptr;
    ASSERT_EQ(NOERROR, collector->ToByteArray(&held));
    ASSERT_TRUE(held != nullptr);
    Array<Byte> body = *held;
    delete held;
    ASSERT_EQ(3, body.GetLength());
    EXPECT_EQ(0xff, (Integer)body[0] & 0xff);
    EXPECT_EQ(0xff, (Integer)body[1] & 0xff);
    EXPECT_EQ(0x41, (Integer)body[2] & 0xff);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::WriteSingleByte(nullptr, 0x41));
}

/**
 * A reading of a window fills the whole window, and a stream that ends before
 * the window is filled is answered as an end: what was there has been written
 * into the beginning of the window, and the caller is told the reading stopped
 * short.
 */
TEST(StreamsTest, TestAWindowIsFilledOrTheStreamIsSaidToHaveEnded)
{
    AutoPtr<IInputStream> in = AnInputOfText("abcdef");
    ASSERT_TRUE(in != nullptr);

    Array<Byte> window(4);
    EXPECT_EQ(NOERROR, Streams::ReadFully(in, window));
    EXPECT_STREQ("abcd", TextOf(window, 4).string());

    Array<Byte> shortOne(4);
    EXPECT_EQ(E_EOF_EXCEPTION, Streams::ReadFully(in, shortOne));
    EXPECT_STREQ("ef", TextOf(shortOne, 2).string());

    AutoPtr<IInputStream> empty = AnInputOfText("");
    ASSERT_TRUE(empty != nullptr);
    Array<Byte> nothing(2);
    EXPECT_EQ(E_EOF_EXCEPTION, Streams::ReadFully(empty, nothing));

    // A window in the middle of the body is filled from where the stream
    // stands, and the bytes around it are left alone.
    AutoPtr<IInputStream> middle = AnInputOfText("abcdef");
    ASSERT_TRUE(middle != nullptr);
    Array<Byte> page(6);
    page.Set(0, (Byte)'X');
    page.Set(5, (Byte)'Y');
    EXPECT_EQ(NOERROR, Streams::ReadFully(middle, page, 1, 4));
    EXPECT_STREQ("XabcdY", TextOf(page, 6).string());
}

/**
 * A window that is not over the body of bytes is refused as a window, and
 * nothing is taken out of the stream to find that out: the stream still holds
 * everything it held before.
 */
TEST(StreamsTest, TestAWindowOutsideTheBodyIsRefusedAndNothingIsRead)
{
    AutoPtr<IInputStream> in = AnInputOfText("abcdef");
    ASSERT_TRUE(in != nullptr);

    Array<Byte> window(4);
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Streams::ReadFully(in, window, 3, 2));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Streams::ReadFully(in, window, -1, 2));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Streams::ReadFully(in, window, 0, -2));

    Array<Byte> all(6);
    EXPECT_EQ(NOERROR, Streams::ReadFully(in, all));
    EXPECT_STREQ("abcdef", TextOf(all, 6).string());
}

/**
 * A reading of no bytes asks the stream nothing at all - not even whether it is
 * there - which is the order java.io asks in; a body that is not there is
 * refused as soon as there is something to read.
 */
TEST(StreamsTest, TestAReadingOfNoBytesAsksNothing)
{
    AutoPtr<IInputStream> in = AnInputOfText("abc");
    ASSERT_TRUE(in != nullptr);

    Array<Byte> window(2);
    EXPECT_EQ(NOERROR, Streams::ReadFully(in, window, 0, 0));
    EXPECT_EQ(NOERROR, Streams::ReadFully(in, window, 2, 0));

    // The stream is still standing at its first byte.
    Integer value = -2;
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ('a', value);

    // No stream at all, but nothing to read either: nothing is asked of it.
    EXPECT_EQ(NOERROR, Streams::ReadFully(nullptr, window, 0, 0));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(nullptr, window, 0, 1));

    // A body that is not there is refused, whether it is the whole body or a
    // window over it; an empty body is a body all the same, and a window past
    // its end is refused as the window it is.
    Array<Byte> none;
    EXPECT_TRUE(none.IsNull());
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(in, none));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(in, none, 0, 1));
    Array<Byte> empty(0);
    EXPECT_EQ(NOERROR, Streams::ReadFully(in, empty));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Streams::ReadFully(in, empty, 0, 1));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(in, (Array<Byte>**)nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(nullptr, (Array<Byte>**)nullptr));
}

/**
 * The reading that answers what is left of a stream takes everything to the end
 * and then closes the stream; the one that says it closes nothing really does
 * leave the stream open, and the stream says which of the two happened.
 */
TEST(StreamsTest, TestTheRestOfAStreamIsAnsweredAsAnArray)
{
    SomeFile file(BodyOf("abcdef"));
    ASSERT_TRUE(file.IsMade());

    AutoPtr<IInputStream> closing = AnInputOfAFile(file.Path());
    ASSERT_TRUE(closing != nullptr);
    Array<Byte>* held = nullptr;
    ASSERT_EQ(NOERROR, Streams::ReadFully(closing, &held));
    ASSERT_TRUE(held != nullptr);
    Array<Byte> body = *held;
    delete held;
    ASSERT_EQ(6, body.GetLength());
    EXPECT_STREQ("abcdef", TextOf(body, 6).string());

    // It was closed, and says so: a reading of a closed stream is refused.
    Integer value = 0;
    EXPECT_TRUE(FAILED(closing->Read(value)));

    AutoPtr<IInputStream> open = AnInputOfAFile(file.Path());
    ASSERT_TRUE(open != nullptr);
    Array<Byte>* leftOpen = nullptr;
    ASSERT_EQ(NOERROR, Streams::ReadFullyNoClose(open, &leftOpen));
    ASSERT_TRUE(leftOpen != nullptr);
    Array<Byte> also = *leftOpen;
    delete leftOpen;
    ASSERT_EQ(6, also.GetLength());
    EXPECT_STREQ("abcdef", TextOf(also, 6).string());

    // It was not closed: the stream is open and standing at its end.
    EXPECT_EQ(NOERROR, open->Read(value));
    EXPECT_EQ(-1, value);

    SomeFile empty(BodyOf(""));
    ASSERT_TRUE(empty.IsMade());
    AutoPtr<IInputStream> nothing = AnInputOfAFile(empty.Path());
    ASSERT_TRUE(nothing != nullptr);
    Array<Byte>* nothingHeld = nullptr;
    ASSERT_EQ(NOERROR, Streams::ReadFully(nothing, &nothingHeld));
    ASSERT_TRUE(nothingHeld != nullptr);
    EXPECT_EQ(0, nothingHeld->GetLength());
    delete nothingHeld;

    // A reading that is refused hands nothing back: the caller is not left with
    // an array it has to remember to give away.
    Array<Byte>* untouched = nullptr;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(nullptr, &untouched));
    EXPECT_TRUE(untouched == nullptr);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFullyNoClose(nullptr, &untouched));
    EXPECT_TRUE(untouched == nullptr);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(nullptr, (Array<Byte>**)nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFullyNoClose(nullptr, (Array<Byte>**)nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(closing, (Array<Byte>**)nullptr));
}

/**
 * What is left of a reader is answered as a string, and the reader is closed
 * afterwards.
 */
TEST(StreamsTest, TestTheRestOfAReaderIsAnsweredAsAString)
{
    AutoPtr<IReader> reader = AReaderOf(String("hello"));
    ASSERT_TRUE(reader != nullptr);

    String text;
    ASSERT_EQ(NOERROR, Streams::ReadFully(reader, &text));
    EXPECT_STREQ("hello", text.string());

    // It was closed, and says so: a reading of a closed reader is refused.
    Integer c = 0;
    EXPECT_TRUE(FAILED(reader->Read(c)));

    AutoPtr<IReader> empty = AReaderOf(String(""));
    ASSERT_TRUE(empty != nullptr);
    String nothing;
    EXPECT_EQ(NOERROR, Streams::ReadFully(empty, &nothing));
    EXPECT_EQ(0, nothing.GetByteLength());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(nullptr, &text));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadFully(reader, nullptr));
}

/**
 * Skipping by reading gives up at most the count it was asked for, answers how
 * far it really got, and leaves the stream standing where it got to.
 */
TEST(StreamsTest, TestSkippingByReading)
{
    AutoPtr<IInputStream> in = AnInputOfText("0123456789");
    ASSERT_TRUE(in != nullptr);

    Long skipped = -1;
    EXPECT_EQ(NOERROR, Streams::SkipByReading(in, 4, &skipped));
    EXPECT_EQ(4, skipped);

    Integer value = -2;
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ('4', value);

    // More was asked for than there is left, and what there is left is what it
    // answers, and it is at the end.
    EXPECT_EQ(NOERROR, Streams::SkipByReading(in, 100, &skipped));
    EXPECT_EQ(5, skipped);
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(-1, value);

    // Nothing asked for, and nothing skipped; a negative count is no count.
    EXPECT_EQ(NOERROR, Streams::SkipByReading(in, 0, &skipped));
    EXPECT_EQ(0, skipped);
    EXPECT_EQ(NOERROR, Streams::SkipByReading(in, -3, &skipped));
    EXPECT_EQ(0, skipped);

    // Over a body longer than the buffer it reads through, the skipping goes on
    // in whole buffers and lands exactly where it was asked to land.
    AutoPtr<IInputStream> longOne = AnInputOf(BodyOfLength(8192, (Byte)'z'));
    ASSERT_TRUE(longOne != nullptr);
    EXPECT_EQ(NOERROR, Streams::SkipByReading(longOne, 4096, &skipped));
    EXPECT_EQ(4096, skipped);
    EXPECT_EQ(NOERROR, Streams::SkipByReading(longOne, 4096, &skipped));
    EXPECT_EQ(4096, skipped);
    EXPECT_EQ(NOERROR, Streams::SkipByReading(longOne, 1, &skipped));
    EXPECT_EQ(0, skipped);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::SkipByReading(in, 1, nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::SkipByReading(nullptr, 1, &skipped));
}

/**
 * Everything is copied from one stream to the other, neither being closed, and
 * the count is what was copied.
 */
TEST(StreamsTest, TestCopyingEverythingAndCountingIt)
{
    AutoPtr<IInputStream> in = AnInputOfText("abcdef");
    ASSERT_TRUE(in != nullptr);
    AutoPtr<IByteArrayOutputStream> collector;
    AutoPtr<IOutputStream> out = ACollector(collector);
    ASSERT_TRUE(out != nullptr);

    Integer copied = -1;
    EXPECT_EQ(NOERROR, Streams::Copy(in, out, &copied));
    EXPECT_EQ(6, copied);
    EXPECT_EQ(6, CollectedLength(collector));
    EXPECT_STREQ("abcdef", CollectedAsText(collector, 6).string());

    // Neither stream was closed by the copying: both still answer.
    Integer value = -2;
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(-1, value);
    EXPECT_EQ(NOERROR, out->Write((Integer)'g'));
    EXPECT_EQ(7, CollectedLength(collector));

    AutoPtr<IInputStream> empty = AnInputOfText("");
    ASSERT_TRUE(empty != nullptr);
    AutoPtr<IByteArrayOutputStream> alsoCollector;
    AutoPtr<IOutputStream> alsoOut = ACollector(alsoCollector);
    ASSERT_TRUE(alsoOut != nullptr);
    EXPECT_EQ(NOERROR, Streams::Copy(empty, alsoOut, &copied));
    EXPECT_EQ(0, copied);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::Copy(nullptr, out, &copied));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::Copy(in, nullptr, &copied));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::Copy(in, out, nullptr));
}

/**
 * A line is the bytes up to a newline, without the newline and without a line
 * end that stands in front of it; a stream that ends before a newline is
 * answered as an end, which is how a caller tells a last line that was not
 * finished from one that was.
 */
TEST(StreamsTest, TestReadingALineOfAscii)
{
    AutoPtr<IInputStream> lineEnded = AnInputOfText("abc\r\n");
    ASSERT_TRUE(lineEnded != nullptr);
    String line;
    EXPECT_EQ(NOERROR, Streams::ReadAsciiLine(lineEnded, &line));
    EXPECT_STREQ("abc", line.string());

    AutoPtr<IInputStream> justNewline = AnInputOfText("abc\n");
    ASSERT_TRUE(justNewline != nullptr);
    EXPECT_EQ(NOERROR, Streams::ReadAsciiLine(justNewline, &line));
    EXPECT_STREQ("abc", line.string());

    // A line of no characters is a line all the same.
    AutoPtr<IInputStream> emptyLine = AnInputOfText("\r\n");
    ASSERT_TRUE(emptyLine != nullptr);
    EXPECT_EQ(NOERROR, Streams::ReadAsciiLine(emptyLine, &line));
    EXPECT_EQ(0, line.GetByteLength());

    AutoPtr<IInputStream> bareNewline = AnInputOfText("\n");
    ASSERT_TRUE(bareNewline != nullptr);
    EXPECT_EQ(NOERROR, Streams::ReadAsciiLine(bareNewline, &line));
    EXPECT_EQ(0, line.GetByteLength());

    // Only one line end is taken away; the one in front of it is a character of
    // the line.
    AutoPtr<IInputStream> twoOfThem = AnInputOfText("abc\r\r\n");
    ASSERT_TRUE(twoOfThem != nullptr);
    EXPECT_EQ(NOERROR, Streams::ReadAsciiLine(twoOfThem, &line));
    EXPECT_STREQ("abc\r", line.string());

    AutoPtr<IInputStream> unfinished = AnInputOfText("abc");
    ASSERT_TRUE(unfinished != nullptr);
    EXPECT_EQ(E_EOF_EXCEPTION, Streams::ReadAsciiLine(unfinished, &line));

    AutoPtr<IInputStream> nothing = AnInputOfText("");
    ASSERT_TRUE(nothing != nullptr);
    EXPECT_EQ(E_EOF_EXCEPTION, Streams::ReadAsciiLine(nothing, &line));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadAsciiLine(nullptr, &line));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::ReadAsciiLine(justNewline, nullptr));
}

/**
 * Skipping everything moves the stream to its end and answers nothing about how
 * far it went, so the caller asks by reading.
 */
TEST(StreamsTest, TestSkippingEverything)
{
    AutoPtr<IInputStream> in = AnInputOfText("0123456789");
    ASSERT_TRUE(in != nullptr);

    EXPECT_EQ(NOERROR, Streams::SkipAll(in));
    Integer value = -2;
    EXPECT_EQ(NOERROR, Streams::ReadSingleByte(in, &value));
    EXPECT_EQ(-1, value);

    AutoPtr<IInputStream> empty = AnInputOfText("");
    ASSERT_TRUE(empty != nullptr);
    EXPECT_EQ(NOERROR, Streams::SkipAll(empty));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Streams::SkipAll(nullptr));
}
