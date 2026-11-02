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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
