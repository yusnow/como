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
// ported from harmony's CharArrayWriterTest: what is written is handed out as
// chars and as a text without being taken, and what is reset is not answered
// any more.
//=========================================================================

#include <gtest/gtest.h>
#include "como.io.CCharArrayWriter.h"
#include "como.io.ICharArrayWriter.h"
#include "como.io.IWriter.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Char;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::CCharArrayWriter;
using como::io::ICharArrayWriter;
using como::io::IID_ICharArrayWriter;
using como::io::IWriter;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;

namespace {

/** A writer with room for the number of chars given. */
AutoPtr<ICharArrayWriter> AWriterWithRoom(
    /* [in] */ Integer room)
{
    AutoPtr<ICharArrayWriter> writer;
    EXPECT_EQ(NOERROR, CCharArrayWriter::New(room, IID_ICharArrayWriter,
            (IInterface**)&writer));
    return writer;
}

/** The chars that stand in the array given. */
String TextOf(
    /* [in] */ Array<Char>* chars)
{
    std::string text;
    for (Integer i = 0; i < chars->GetLength(); i++) {
        text += (char)(int)(*chars)[i];
    }
    return String(text.c_str());
}

}  // namespace

TEST(CharArrayWriterTest, WhatIsWrittenComesOutAsCharsAndAsText)
{
    AutoPtr<ICharArrayWriter> writer = AWriterWithRoom(4);
    ASSERT_TRUE(writer != nullptr);
    AutoPtr<IWriter> out = IWriter::Probe(writer.Get());
    ASSERT_TRUE(out != nullptr);

    // What is written a char at a time stands, and so does a run.
    ASSERT_EQ(NOERROR, out->Write((Integer)U'a'));
    ASSERT_EQ(NOERROR, out->Write((Integer)U'b'));
    Array<Char> run(3);
    run[0] = U'c';
    run[1] = U'd';
    run[2] = U'e';
    ASSERT_EQ(NOERROR, out->Write(run, 0, 3));

    Integer size = -1;
    ASSERT_EQ(NOERROR, writer->Size(size));
    EXPECT_EQ(5, size);

    // What is handed out as chars is what was written, and so is the text.
    Array<Char>* chars = nullptr;
    ASSERT_EQ(NOERROR, writer->ToCharArray(&chars));
    ASSERT_TRUE(chars != nullptr);
    EXPECT_EQ(5, chars->GetLength());
    EXPECT_STREQ("abcde", TextOf(chars).string());
    delete chars;

    String text;
    ASSERT_EQ(NOERROR, writer->ToString(text));
    EXPECT_STREQ("abcde", text.string());
}

TEST(CharArrayWriterTest, WhatIsHandedOutIsACopy)
{
    AutoPtr<ICharArrayWriter> writer = AWriterWithRoom(2);
    AutoPtr<IWriter> out = IWriter::Probe(writer.Get());
    ASSERT_EQ(NOERROR, out->Write((Integer)U'x'));

    Array<Char>* taken = nullptr;
    ASSERT_EQ(NOERROR, writer->ToCharArray(&taken));
    ASSERT_TRUE(taken != nullptr);
    EXPECT_EQ(1, taken->GetLength());

    // What is written afterwards does not change what was handed out.
    ASSERT_EQ(NOERROR, out->Write((Integer)U'y'));
    EXPECT_EQ(1, taken->GetLength());
    EXPECT_STREQ("x", TextOf(taken).string());
    delete taken;

    // And what is written after a reset stands on its own.
    ASSERT_EQ(NOERROR, writer->Reset());
    Integer size = -1;
    ASSERT_EQ(NOERROR, writer->Size(size));
    EXPECT_EQ(0, size);
    String text;
    ASSERT_EQ(NOERROR, writer->ToString(text));
    EXPECT_STREQ("", text.string());

    ASSERT_EQ(NOERROR, out->Write((Integer)U'z'));
    ASSERT_EQ(NOERROR, writer->ToString(text));
    EXPECT_STREQ("z", text.string());
}

TEST(CharArrayWriterTest, WhatIsWrittenPastTheRoomIsKept)
{
    // What is written past the room it began with is kept whole, whether it
    // comes a char at a time or in one run.
    AutoPtr<ICharArrayWriter> writer = AWriterWithRoom(2);
    AutoPtr<IWriter> out = IWriter::Probe(writer.Get());
    ASSERT_TRUE(writer != nullptr);

    for (Integer i = 0; i < 100; i++) {
        ASSERT_EQ(NOERROR, out->Write((Integer)U'a'));
    }
    Integer size = -1;
    ASSERT_EQ(NOERROR, writer->Size(size));
    EXPECT_EQ(100, size);
    String text;
    ASSERT_EQ(NOERROR, writer->ToString(text));
    EXPECT_EQ(100, text.GetLength());

    // A run longer than what stands also grows it.
    Array<Char> run(50);
    for (Integer i = 0; i < 50; i++) {
        run[i] = U'b';
    }
    ASSERT_EQ(NOERROR, out->Write(run, 0, 50));
    ASSERT_EQ(NOERROR, writer->Size(size));
    EXPECT_EQ(150, size);
}

TEST(CharArrayWriterTest, WhatIsNotInsideTheRunIsRefused)
{
    AutoPtr<ICharArrayWriter> writer = AWriterWithRoom(8);
    AutoPtr<IWriter> out = IWriter::Probe(writer.Get());
    Array<Char> run(4);
    for (Integer i = 0; i < 4; i++) {
        run[i] = U'q';
    }

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(run, -1, 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(run, 0, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(run, 3, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(String("abcd"), 2, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(String("abcd"), -1, 1));

    // A run of nothing is not a write at all, and the room of less than
    // nothing is not a room.
    Integer size = -1;
    ASSERT_EQ(NOERROR, out->Write(run, 0, 0));
    ASSERT_EQ(NOERROR, writer->Size(size));
    EXPECT_EQ(0, size);
    AutoPtr<ICharArrayWriter> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CCharArrayWriter::New(-1, IID_ICharArrayWriter, (IInterface**)&none));
}

TEST(CharArrayWriterTest, WhatIsFlushedOrClosedIsStillThere)
{
    AutoPtr<ICharArrayWriter> writer = AWriterWithRoom(2);
    AutoPtr<IWriter> out = IWriter::Probe(writer.Get());
    ASSERT_EQ(NOERROR, out->Write((Integer)U'k'));

    // There is nothing behind it to push what is written to, and nothing to
    // close: what was written stays where it is, before and after.
    EXPECT_EQ(NOERROR, out->Flush());
    EXPECT_EQ(NOERROR, out->Close());
    String text;
    ASSERT_EQ(NOERROR, writer->ToString(text));
    EXPECT_STREQ("k", text.string());

    // And writing after a close still stands, which is what java answers for
    // a writer whose chars are in hand.
    ASSERT_EQ(NOERROR, out->Write((Integer)U'l'));
    ASSERT_EQ(NOERROR, writer->ToString(text));
    EXPECT_STREQ("kl", text.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
