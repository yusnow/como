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
//
// ported from harmony's RandomAccessFileTest: the bytes of a file read and
// written where the caller says, with a place of its own that moves as they
// are.
//=========================================================================

#include <gtest/gtest.h>
#include <string>
#include <unistd.h>
#include "como.io.CRandomAccessFile.h"
#include "como.io.IRandomAccessFile.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Byte;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::CRandomAccessFile;
using como::io::IRandomAccessFile;
using como::io::IID_IRandomAccessFile;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::io::E_EOF_EXCEPTION;
using como::io::E_IO_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;

namespace {

/** A file of its own for a case. */
String APathFor(
    /* [in] */ const char* name)
{
    std::string path = "/tmp/como_raf_";
    path += std::to_string((long)getpid());
    path += "_";
    path += name;
    return String(path.c_str());
}

/** The file at the path given, opened in the mode given. */
AutoPtr<IRandomAccessFile> AFileAt(
    /* [in] */ const String& path,
    /* [in] */ const char* mode)
{
    AutoPtr<IRandomAccessFile> file;
    EXPECT_EQ(NOERROR, CRandomAccessFile::New(path, String(mode), IID_IRandomAccessFile,
            (IInterface**)&file));
    return file;
}

/** The bytes of the text given. */
Array<Byte> BytesOf(
    /* [in] */ const char* text)
{
    Integer length = 0;
    while (text[length] != '\0') {
        length++;
    }
    Array<Byte> bytes(length);
    for (Integer i = 0; i < length; i++) {
        bytes[i] = (Byte)text[i];
    }
    return bytes;
}

}  // namespace

TEST(RandomAccessFileTest, WhatIsWrittenWhereThePlaceSaysIsThere)
{
    String path = APathFor("write");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    // What is written goes in where the place stands, and the place moves
    // past it.
    ASSERT_EQ(NOERROR, file->Write(BytesOf("hello")));
    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(5L, where);
    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(5L, length);

    // And it is what is read back from the start.
    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> room(5);
    Integer number = -1;
    ASSERT_EQ(NOERROR, file->Read(room, 0, 5, number));
    EXPECT_EQ(5, number);
    EXPECT_EQ((Byte)'h', room[0]);
    EXPECT_EQ((Byte)'o', room[4]);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, ThePlaceMovesAsItIsReadAndWritten)
{
    String path = APathFor("place");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_EQ(NOERROR, file->Write(BytesOf("abcdef")));

    // Where the place is put is where what is read comes from.
    ASSERT_EQ(NOERROR, file->Seek(2));
    Integer one = -1;
    ASSERT_EQ(NOERROR, file->Read(one));
    EXPECT_EQ((Integer)'c', one);
    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(3L, where);

    // Writing where it stands changes what stands there and nothing else.
    ASSERT_EQ(NOERROR, file->Seek(1));
    ASSERT_EQ(NOERROR, file->Write((Integer)'Z'));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> room(6);
    Integer number = -1;
    ASSERT_EQ(NOERROR, file->Read(room, 0, 6, number));
    EXPECT_EQ(6, number);
    EXPECT_EQ((Byte)'a', room[0]);
    EXPECT_EQ((Byte)'Z', room[1]);
    EXPECT_EQ((Byte)'c', room[2]);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsReadPastTheEndIsTheEnd)
{
    String path = APathFor("end");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_EQ(NOERROR, file->Write(BytesOf("abc")));

    // A place past the end is a place: what is read there is the end.
    ASSERT_EQ(NOERROR, file->Seek(10));
    Integer one = 0;
    ASSERT_EQ(NOERROR, file->Read(one));
    EXPECT_EQ(-1, one);

    // What is asked for whole is not answered short: the end coming first is
    // its own answer. What it did read before the end came is read all the
    // same - the place stands at the end afterwards, which is what java does
    // with a run that ends short as well.
    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> room(10);
    EXPECT_EQ(E_EOF_EXCEPTION, file->ReadFully(room, 0, 10));
    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(3L, where);
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->ReadFully(room, 0, 3));
    EXPECT_EQ((Byte)'a', room[0]);
    EXPECT_EQ((Byte)'c', room[2]);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsCutAwayIsGoneAndWhatIsFilledIsNothing)
{
    String path = APathFor("length");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_EQ(NOERROR, file->Write(BytesOf("hello")));

    // What is past the length given is cut away.
    ASSERT_EQ(NOERROR, file->SetLength(2));
    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(2L, length);
    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(2L, where);

    // What is short of it is filled with nothing.
    ASSERT_EQ(NOERROR, file->SetLength(5));
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(5L, length);
    ASSERT_EQ(NOERROR, file->Seek(2));
    Array<Byte> room(3);
    Integer number = -1;
    ASSERT_EQ(NOERROR, file->Read(room, 0, 3, number));
    EXPECT_EQ(3, number);
    EXPECT_EQ((Byte)0, room[0]);
    EXPECT_EQ((Byte)0, room[2]);

    // A length of less than nothing is not a length.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, file->SetLength(-1));

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsOpenedToBeReadOnlyDoesNotTakeWrites)
{
    String path = APathFor("readonly");
    {
        AutoPtr<IRandomAccessFile> made = AFileAt(path, "rw");
        ASSERT_EQ(NOERROR, made->Write(BytesOf("abc")));
        ASSERT_EQ(NOERROR, made->Close());
    }

    AutoPtr<IRandomAccessFile> file = AFileAt(path, "r");
    ASSERT_TRUE(file != nullptr);
    Integer one = 0;
    ASSERT_EQ(NOERROR, file->Read(one));
    EXPECT_EQ((Integer)'a', one);

    // What stands open to be read only takes nothing that would change it.
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, file->Write((Integer)'z'));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, file->Write(BytesOf("yz")));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, file->SetLength(1));

    // What is not one of the two modes is not a mode.
    AutoPtr<IRandomAccessFile> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CRandomAccessFile::New(path, String("x"), IID_IRandomAccessFile, (IInterface**)&none));

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsPassedOverStopsAtTheEndAndWhatIsClosedIsClosed)
{
    String path = APathFor("skip");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_EQ(NOERROR, file->Write(BytesOf("abcd")));
    ASSERT_EQ(NOERROR, file->Seek(0));

    // What is passed over stops at the end of the file.
    Integer skipped = -1;
    ASSERT_EQ(NOERROR, file->SkipBytes(2, skipped));
    EXPECT_EQ(2, skipped);
    Integer one = -1;
    ASSERT_EQ(NOERROR, file->Read(one));
    EXPECT_EQ((Integer)'c', one);
    ASSERT_EQ(NOERROR, file->SkipBytes(100, skipped));
    EXPECT_EQ(1, skipped);
    ASSERT_EQ(NOERROR, file->SkipBytes(1, skipped));
    EXPECT_EQ(0, skipped);

    // What is not a place and what is not a number of bytes are refused.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, file->Seek(-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, file->SkipBytes(-1, skipped));

    // And a file that is closed answers nothing more, but closes without
    // complaining however often it is asked.
    ASSERT_EQ(NOERROR, file->Close());
    Long where = -1;
    EXPECT_EQ(E_IO_EXCEPTION, file->GetFilePointer(where));
    Integer one2 = 0;
    EXPECT_EQ(E_IO_EXCEPTION, file->Read(one2));
    EXPECT_EQ(E_IO_EXCEPTION, file->Seek(0));
    EXPECT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

//-------------------------------------------------------------------------
// The primitive-typed family: what is written as a whole value is read back
// as one, and what stands in the file is the bytes java stands them in.
//-------------------------------------------------------------------------

TEST(RandomAccessFileTest, WhatIsWrittenAsAValueIsReadBackAsOne)
{
    String path = APathFor("values");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    ASSERT_EQ(NOERROR, file->WriteInt(0x01020304));
    ASSERT_EQ(NOERROR, file->WriteLong(0x1122334455667788L));
    ASSERT_EQ(NOERROR, file->WriteShort(0x0A0B));
    ASSERT_EQ(NOERROR, file->WriteChar((Integer)U'Z'));
    ASSERT_EQ(NOERROR, file->WriteBoolean(true));
    ASSERT_EQ(NOERROR, file->WriteDouble(2.5));
    ASSERT_EQ(NOERROR, file->WriteFloat((Float)0.5));

    // What stands in the file is the bytes the value is made of, the high one
    // first.
    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> room(4);
    Integer number = -1;
    ASSERT_EQ(NOERROR, file->Read(room, 0, 4, number));
    EXPECT_EQ(4, number);
    EXPECT_EQ((Byte)0x01, room[0]);
    EXPECT_EQ((Byte)0x02, room[1]);
    EXPECT_EQ((Byte)0x03, room[2]);
    EXPECT_EQ((Byte)0x04, room[3]);

    // And each value is read back as the value it was.
    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer asInt = 0;
    ASSERT_EQ(NOERROR, file->ReadInt(asInt));
    EXPECT_EQ(0x01020304, asInt);
    Long asLong = 0;
    ASSERT_EQ(NOERROR, file->ReadLong(asLong));
    EXPECT_EQ(0x1122334455667788L, asLong);
    Short asShort = 0;
    ASSERT_EQ(NOERROR, file->ReadShort(asShort));
    EXPECT_EQ((Short)0x0A0B, asShort);
    Char asChar = 0;
    ASSERT_EQ(NOERROR, file->ReadChar(asChar));
    EXPECT_EQ((Char)U'Z', asChar);
    Boolean asBool = false;
    ASSERT_EQ(NOERROR, file->ReadBoolean(asBool));
    EXPECT_TRUE(asBool);
    Double asDouble = 0;
    ASSERT_EQ(NOERROR, file->ReadDouble(asDouble));
    EXPECT_EQ(2.5, asDouble);
    Float asFloat = 0;
    ASSERT_EQ(NOERROR, file->ReadFloat(asFloat));
    EXPECT_EQ((Float)0.5, asFloat);

    // What is written unsigned is read back without a sign.
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteByte(0xFF));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer asUnsigned = 0;
    ASSERT_EQ(NOERROR, file->ReadUnsignedByte(asUnsigned));
    EXPECT_EQ(255, asUnsigned);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsWrittenAsATextIsReadBackAsOne)
{
    String path = APathFor("utf");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    // What a text is made of takes more than one byte a char, and the count in
    // front of it is the count of the bytes.
    ASSERT_EQ(NOERROR, file->WriteUTF(String("hallo")));
    ASSERT_EQ(NOERROR, file->WriteUTF(String("")));
    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(2 + 5 + 2, length);

    ASSERT_EQ(NOERROR, file->Seek(0));
    String read;
    ASSERT_EQ(NOERROR, file->ReadUTF(read));
    EXPECT_STREQ("hallo", read.string());
    ASSERT_EQ(NOERROR, file->ReadUTF(read));
    EXPECT_STREQ("", read.string());

    // What is not whole is the end.
    ASSERT_EQ(NOERROR, file->Seek(2));
    EXPECT_EQ(E_EOF_EXCEPTION, file->ReadUTF(read));

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsWrittenAsBytesAndCharsIsWhatStandsThere)
{
    String path = APathFor("byteschars");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    ASSERT_EQ(NOERROR, file->WriteBytes(BytesOf("AB")));
    Array<Char> chars(2);
    chars[0] = U'C';
    chars[1] = U'D';
    ASSERT_EQ(NOERROR, file->WriteChars(chars));

    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(6L, length);

    // A char is two bytes, the high one first, which is what java stands one
    // in a file as.
    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> room(6);
    Integer number = -1;
    ASSERT_EQ(NOERROR, file->Read(room, 0, 6, number));
    EXPECT_EQ(6, number);
    EXPECT_EQ((Byte)'A', room[0]);
    EXPECT_EQ((Byte)'B', room[1]);
    EXPECT_EQ((Byte)0, room[2]);
    EXPECT_EQ((Byte)'C', room[3]);
    EXPECT_EQ((Byte)0, room[4]);
    EXPECT_EQ((Byte)'D', room[5]);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

TEST(RandomAccessFileTest, WhatIsNotWholeIsTheEndOfWhatIsAWholeValue)
{
    String path = APathFor("short");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    // Three bytes do not make the four an int is made of.
    ASSERT_EQ(NOERROR, file->WriteByte(1));
    ASSERT_EQ(NOERROR, file->WriteByte(2));
    ASSERT_EQ(NOERROR, file->WriteByte(3));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer asInt = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, file->ReadInt(asInt));

    // What was read before the end came stands: the place is at the end.
    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(3L, where);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

//-------------------------------------------------------------------------
// One scripted run, answered the way java answers it
// (/home/xilong/hd8t/tmp/jprobe/RAF.java prints the right hand side).
//-------------------------------------------------------------------------

/** What java answered of the same run, one row to a line. */
static const char* WHAT_JAVA_ANSWERS_OF_A_RUN[] = {
    "open.length|0",
    "write.ABC|-",
    "write.pointer|3",
    "length.after|3",
    "read.at1|66",
    "read.at.eof|-1",
    "read.empty.at.eof|0",
    "read.two|2:AB",
    "setLength.1.length|1",
    "read.after.shrink|-1",
    "setLength.5.length|5",
    "read.grown.byte|0",
    "readInt.after.grow|1090519040",
    "readInt|16909060",
    "readUnsignedShort|258",
    "readUnsignedByte|255",
    "readByte|-1",
    "readFloat|1.5",
    "readDouble|2.5",
    "readChar|65",
    "readBoolean|true",
    "readBytes|88:89",
    "readChars|65:90",
    "writeUTF.pointer|8",
    "readUTF|h\u00e9llo",
    "skip.past.end|8:8",
    "readFully.past.end|!EOFException",
    "readFully.more.than.room|!IndexOutOfBoundsException",
    "pointer.after.readFully|8",
    "read.after.close|!IOException",
};

/**
 * Everything from where the file starts to where it is written behind its end,
 * read back, skipped over and asked again after the close: a file at a place
 * answers what java answers, and this run is the one RAF.java printed.
 */
TEST(RandomAccessFileTest, WhatJavaAnswersOfARunOverAFileAtAPlace)
{
    String path = APathFor("script");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    String out("");
    Long length = -1;
    Long where = -1;
    Integer number = -1;
    Integer one = -1;

    ASSERT_EQ(NOERROR, file->Length(length));
    out += String::Format("open.length|%lld\n", length);

    ASSERT_EQ(NOERROR, file->Write(BytesOf("ABC")));
    out += String("write.ABC|-\n");

    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    out += String::Format("write.pointer|%lld\n", where);

    ASSERT_EQ(NOERROR, file->Length(length));
    out += String::Format("length.after|%lld\n", length);

    ASSERT_EQ(NOERROR, file->Seek(1));
    ASSERT_EQ(NOERROR, file->Read(one));
    out += String::Format("read.at1|%d\n", one);

    // Reading at the end answers that there is nothing there; reading nothing
    // at all there answers that nothing was read.
    ASSERT_EQ(NOERROR, file->Seek(3));
    ASSERT_EQ(NOERROR, file->Read(one));
    out += String::Format("read.at.eof|%d\n", one);

    Array<Byte> room(4);
    ASSERT_EQ(NOERROR, file->Read(room, 0, 0, number));
    out += String::Format("read.empty.at.eof|%d\n", number);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->Read(room, 0, 2, number));
    out += String::Format("read.two|%d:%c%c\n", number, (char)room[0], (char)room[1]);

    // Behind the end and in front of it: what the length says is what stands
    // there, and what was cut off is not there any more.
    ASSERT_EQ(NOERROR, file->SetLength(1));
    ASSERT_EQ(NOERROR, file->Length(length));
    out += String::Format("setLength.1.length|%lld\n", length);

    ASSERT_EQ(NOERROR, file->Seek(1));
    ASSERT_EQ(NOERROR, file->Read(one));
    out += String::Format("read.after.shrink|%d\n", one);

    ASSERT_EQ(NOERROR, file->SetLength(5));
    ASSERT_EQ(NOERROR, file->Length(length));
    out += String::Format("setLength.5.length|%lld\n", length);

    ASSERT_EQ(NOERROR, file->Seek(2));
    ASSERT_EQ(NOERROR, file->Read(one));
    out += String::Format("read.grown.byte|%d\n", one);

    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer asInt = -1;
    ASSERT_EQ(NOERROR, file->ReadInt(asInt));
    out += String::Format("readInt.after.grow|%d\n", asInt);

    // The values java writes are big endian, two's complement and the width of
    // the type, and each is read back as the same value.
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteInt(0x01020304));
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->ReadInt(asInt));
    out += String::Format("readInt|%d\n", asInt);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteShort(0x0102));
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->ReadUnsignedShort(asInt));
    out += String::Format("readUnsignedShort|%d\n", asInt);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteByte(0xFF));
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->ReadUnsignedByte(asInt));
    out += String::Format("readUnsignedByte|%d\n", asInt);
    ASSERT_EQ(NOERROR, file->Seek(0));
    Byte asByte = 0;
    ASSERT_EQ(NOERROR, file->ReadByte(asByte));
    out += String::Format("readByte|%d\n", (Integer)asByte);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteFloat(1.5f));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Float asFloat = 0;
    ASSERT_EQ(NOERROR, file->ReadFloat(asFloat));
    out += String::Format("readFloat|%.1f\n", (Double)asFloat);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteDouble(2.5));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Double asDouble = 0;
    ASSERT_EQ(NOERROR, file->ReadDouble(asDouble));
    out += String::Format("readDouble|%.1f\n", asDouble);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteChar(U'A'));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Char asChar = 0;
    ASSERT_EQ(NOERROR, file->ReadChar(asChar));
    out += String::Format("readChar|%d\n", (Integer)asChar);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteBoolean(true));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Boolean asBoolean = false;
    ASSERT_EQ(NOERROR, file->ReadBoolean(asBoolean));
    out += String::Format("readBoolean|%s\n", asBoolean ? "true" : "false");

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteBytes(BytesOf("XY")));
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->Read(one));
    Integer second = -1;
    ASSERT_EQ(NOERROR, file->Read(second));
    out += String::Format("readBytes|%d:%d\n", one, second);

    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Char> letters = { U'A', U'Z' };
    ASSERT_EQ(NOERROR, file->WriteChars(letters));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Char first = 0;
    ASSERT_EQ(NOERROR, file->ReadChar(first));
    ASSERT_EQ(NOERROR, file->ReadChar(asChar));
    out += String::Format("readChars|%d:%d\n", (Integer)first, (Integer)asChar);

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteUTF(String("h\u00e9llo")));
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    out += String::Format("writeUTF.pointer|%lld\n", where);
    ASSERT_EQ(NOERROR, file->Seek(0));
    String text;
    ASSERT_EQ(NOERROR, file->ReadUTF(text));
    out += String("readUTF|") + text + String("\n");

    // Skipping is answered by how far it got, and a step past the end stops at
    // the end.
    //
    // A step backwards is the one thing that is not the same on the two sides:
    // java's DataInput.skipBytes skips nothing for a negative count and
    // answers 0, while IFile's contract refuses it outright. That is the side
    // this one takes, and it is asked here rather than put into the table,
    // which is what java answered.
    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer backwards = -1;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, file->SkipBytes(-1, backwards))
            << "a step backwards is refused here, where java answers 0";
    Long stillThere = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(stillThere));
    EXPECT_EQ(0L, stillThere) << "and refused means nothing was moved";

    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer skipped = -1;
    ASSERT_EQ(NOERROR, file->SkipBytes(1000, skipped));
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    out += String::Format("skip.past.end|%d:%lld\n", skipped, where);

    // Reading a whole run of them where there is not that much: the end of the
    // file is what it answers, and where it stands is the end.
    Array<Byte> big(100000);
    ASSERT_EQ(NOERROR, file->Seek(0));
    out += String("readFully.past.end|");
    out += (file->ReadFully(big, 0, 100000) == E_EOF_EXCEPTION)
            ? String("!EOFException\n") : String("-\n");
    // A run longer than the room it is to be read into is asked for something
    // that cannot be: java answers IndexOutOfBoundsException.
    ECode tooLong = file->ReadFully(room, 0, 5);
    out += String("readFully.more.than.room|");
    out += (tooLong == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION ||
            tooLong == E_ILLEGAL_ARGUMENT_EXCEPTION)
            ? String("!IndexOutOfBoundsException\n") : String("-\n");

    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    out += String::Format("pointer.after.readFully|%lld\n", where);

    // After the close the file answers that it is closed, as java does.
    ASSERT_EQ(NOERROR, file->Close());
    ECode afterClose = file->Read(one);
    out += String("read.after.close|");
    out += (afterClose == E_IO_EXCEPTION) ? String("!IOException\n") : String("-\n");

    // A line at a time, so that a run of answers says which one is not the
    // one java gave.
    Integer from = 0;
    for (size_t i = 0;  i < sizeof(WHAT_JAVA_ANSWERS_OF_A_RUN) /
                              sizeof(WHAT_JAVA_ANSWERS_OF_A_RUN[0]);  i++) {
        String want(WHAT_JAVA_ANSWERS_OF_A_RUN[i]);
        Integer end = out.IndexOf("\n", from);
        String got = (end < 0) ? out.Substring(from)
                               : out.Substring(from, end);
        EXPECT_STREQ(want.string(), got.string())
                << "the answer to: " << WHAT_JAVA_ANSWERS_OF_A_RUN[i];
        if (end < 0) {
            break;
        }
        from = end + 1;
    }

    unlink(path.string());
}

/** What java answered of the same edges, one row to a line. */
static const char* WHAT_JAVA_ANSWERS_OF_THE_EDGES[] = {
    "read.offset.negative|!IndexOutOfBoundsException",
    "read.length.negative|!IndexOutOfBoundsException",
    "read.past.room|!IndexOutOfBoundsException",
    "write.offset.negative|!IndexOutOfBoundsException",
    "readFully.offset.negative|!IndexOutOfBoundsException",
    "boolean.from.two|true",
    "boolean.from.zero|false",
    "length.after.write.past.end|4",
    "bytes.before.the.Z|0:0:0:90",
    "writeUTF.too.long|!UTFDataFormatException",
    "close.twice|-",
};

/** A run of the array that is not inside it, said the way the table says it. */
static String NameOfARunThatIsNotInside(ECode ec)
{
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION ||
        ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    if (ec == NOERROR) {
        return String("-");
    }
    return String::Format("!%d", ec);
}

/**
 * The edges of a file at a place: a run that is not inside the array it is to
 * be read into, a byte that is neither 0 nor 1 read as a boolean, a byte
 * written past the end with the room in front of it left as zeros, a text too
 * long to be written with two bytes of length in front of it, and a second
 * close. RAF2.java printed what java answers.
 *
 * Two things are not asked here because the two sides are known to answer
 * differently, and the contract records this side's answer: a place before the
 * start and a length before nothing are E_ILLEGAL_ARGUMENT_EXCEPTION here
 * (java answers IOException). They are asked on their own below.
 */
TEST(RandomAccessFileTest, WhatJavaAnswersOfTheEdgesOfAFileAtAPlace)
{
    String path = APathFor("edges");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);
    ASSERT_EQ(NOERROR, file->Write(BytesOf("ABCD")));

    String out("");
    Array<Byte> room(4);

    ASSERT_EQ(NOERROR, file->Seek(0));
    out += String("read.offset.negative|");
    Integer number = -1;
    out += NameOfARunThatIsNotInside(file->Read(room, -1, 2, number)) + "\n";

    ASSERT_EQ(NOERROR, file->Seek(0));
    out += String("read.length.negative|");
    out += NameOfARunThatIsNotInside(file->Read(room, 0, -1, number)) + "\n";

    ASSERT_EQ(NOERROR, file->Seek(0));
    out += String("read.past.room|");
    out += NameOfARunThatIsNotInside(file->Read(room, 1, 4, number)) + "\n";

    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> four = { 1, 2, 3, 4 };
    out += String("write.offset.negative|");
    out += NameOfARunThatIsNotInside(file->Write(four, -1, 2)) + "\n";

    ASSERT_EQ(NOERROR, file->Seek(0));
    out += String("readFully.offset.negative|");
    out += NameOfARunThatIsNotInside(file->ReadFully(room, -1, 2)) + "\n";

    // A boolean is a byte, and any byte but zero is true.
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteByte(2));
    ASSERT_EQ(NOERROR, file->Seek(0));
    Boolean asBoolean = false;
    ASSERT_EQ(NOERROR, file->ReadBoolean(asBoolean));
    out += String("boolean.from.two|") + String(asBoolean ? "true" : "false") + String("\n");

    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->WriteByte(0));
    ASSERT_EQ(NOERROR, file->Seek(0));
    ASSERT_EQ(NOERROR, file->ReadBoolean(asBoolean));
    out += String("boolean.from.zero|") + String(asBoolean ? "true" : "false") + String("\n");

    // Writing past the end leaves the room in front of it as zeros.
    ASSERT_EQ(NOERROR, file->SetLength(0));
    ASSERT_EQ(NOERROR, file->Seek(3));
    ASSERT_EQ(NOERROR, file->WriteByte('Z'));
    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    out += String::Format("length.after.write.past.end|%lld\n", length);

    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer first = -1, second = -1, third = -1, fourth = -1;
    ASSERT_EQ(NOERROR, file->Read(first));
    ASSERT_EQ(NOERROR, file->Read(second));
    ASSERT_EQ(NOERROR, file->Read(third));
    ASSERT_EQ(NOERROR, file->Read(fourth));
    out += String::Format("bytes.before.the.Z|%d:%d:%d:%d\n", first, second, third, fourth);

    // A text too long for two bytes of length in front of it.
    String huge("");
    for (Integer i = 0; i < 70000; i++) {
        huge += String("a");
    }
    ASSERT_EQ(NOERROR, file->SetLength(0));
    ASSERT_EQ(NOERROR, file->Seek(0));
    out += String("writeUTF.too.long|");
    ECode tooLong = file->WriteUTF(huge);
    out += (tooLong == como::io::E_UTF_DATA_FORMAT_EXCEPTION)
            ? String("!UTFDataFormatException\n")
            : String::Format("!%d\n", tooLong);

    // And a run that cannot be written is not half written: nothing is there
    // and the place has not moved.
    Long afterRefusal = -1;
    Long placeAfterRefusal = -1;
    ASSERT_EQ(NOERROR, file->Length(afterRefusal));
    ASSERT_EQ(NOERROR, file->GetFilePointer(placeAfterRefusal));
    EXPECT_EQ(0L, afterRefusal) << "a refused text left something behind";
    EXPECT_EQ(0L, placeAfterRefusal) << "a refused text moved the place";

    // The longest run that fits is 65535 bytes, and it is written whole.
    String longest("");
    for (Integer i = 0; i < 65535; i++) {
        longest += String("a");
    }
    ASSERT_EQ(NOERROR, file->Seek(0));
    EXPECT_EQ(NOERROR, file->WriteUTF(longest)) << "65535 is what two bytes can say";
    ASSERT_EQ(NOERROR, file->Length(afterRefusal));
    EXPECT_EQ(65537L, afterRefusal);
    ASSERT_EQ(NOERROR, file->Seek(0));
    String back;
    ASSERT_EQ(NOERROR, file->ReadUTF(back));
    EXPECT_EQ(65535, back.GetLength()) << "what was written is what is read back";

    // Closing it twice is no error.
    ASSERT_EQ(NOERROR, file->Close());
    out += String("close.twice|");
    out += (file->Close() == NOERROR) ? String("-\n") : String("!IOException\n");

    Integer from = 0;
    for (size_t i = 0;  i < sizeof(WHAT_JAVA_ANSWERS_OF_THE_EDGES) /
                              sizeof(WHAT_JAVA_ANSWERS_OF_THE_EDGES[0]);  i++) {
        String want(WHAT_JAVA_ANSWERS_OF_THE_EDGES[i]);
        Integer end = out.IndexOf("\n", from);
        String got = (end < 0) ? out.Substring(from) : out.Substring(from, end);
        EXPECT_STREQ(want.string(), got.string())
                << "the answer to: " << WHAT_JAVA_ANSWERS_OF_THE_EDGES[i];
        if (end < 0) {
            break;
        }
        from = end + 1;
    }

    unlink(path.string());
}

/**
 * A place before the start and a length before nothing: java answers
 * IOException for both, this side refuses them as bad arguments, which is
 * what the contract says. Asked here so that the difference is written down
 * and the refusal is at least the one promised.
 */
TEST(RandomAccessFileTest, APlaceOrALengthBeforeTheStartIsRefused)
{
    String path = APathFor("before");
    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);
    ASSERT_EQ(NOERROR, file->Write(BytesOf("ABCD")));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, file->Seek(-1))
            << "java answers IOException here, the contract says IllegalArgument";

    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(4L, where) << "a refused place leaves the place where it stood";

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, file->SetLength(-1))
            << "java answers IOException here, the contract says IllegalArgument";

    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(4L, length) << "a refused length leaves the file as it was";

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * A place behind the end is a place: what is written there is there, and what
 * stands between the old end and it is nothing. java answers the same - the
 * gap is filled with zeros and the length is the place the write ended at.
 */
TEST(RandomAccessFileTest, WhatIsWrittenBehindTheEndLeavesNothingBetween)
{
    String path = APathFor("beyond");
    unlink(path.string());

    AutoPtr<IRandomAccessFile> file = AFileAt(path, "rw");
    ASSERT_TRUE(file != nullptr);

    // An empty file, a place four bytes past its end, and one byte written.
    ASSERT_EQ(NOERROR, file->Seek(4));
    ASSERT_EQ(NOERROR, file->Write((Integer)'x'));

    Long length = -1;
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(5L, length);

    Long where = -1;
    ASSERT_EQ(NOERROR, file->GetFilePointer(where));
    EXPECT_EQ(5L, where);

    ASSERT_EQ(NOERROR, file->Seek(0));
    Array<Byte> all(5);
    ASSERT_EQ(NOERROR, file->ReadFully(all, 0, 5));
    EXPECT_EQ((Byte)0, all[0]);
    EXPECT_EQ((Byte)0, all[3]);
    EXPECT_EQ((Byte)'x', all[4]);

    // And a run that begins inside the file and ends past it grows it to the
    // place the run ended at, one byte of it standing before the old end.
    ASSERT_EQ(NOERROR, file->SetLength(0));
    ASSERT_EQ(NOERROR, file->Seek(1));
    Array<Byte> abc = BytesOf("abc");
    ASSERT_EQ(NOERROR, file->Write(abc));
    ASSERT_EQ(NOERROR, file->Length(length));
    EXPECT_EQ(4L, length);

    ASSERT_EQ(NOERROR, file->Seek(0));
    Integer first = -1;
    ASSERT_EQ(NOERROR, file->Read(first));
    EXPECT_EQ(0, first);

    ASSERT_EQ(NOERROR, file->Close());
    unlink(path.string());
}
