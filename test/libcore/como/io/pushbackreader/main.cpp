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
// ported from harmony's PushbackReaderTest: what is put back comes out before
// what the reader behind holds, and what was put back last comes out first.
//=========================================================================

#include <gtest/gtest.h>
#include "como.io.CPushbackReader.h"
#include "como.io.CStringReader.h"
#include "como.io.IPushbackReader.h"
#include "como.io.IReader.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Char;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::CPushbackReader;
using como::io::CStringReader;
using como::io::IPushbackReader;
using como::io::IID_IPushbackReader;
using como::io::IReader;
using como::io::IID_IReader;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace {

/** A reader over the text given, with room for the number of chars given. */
AutoPtr<IPushbackReader> AReaderOf(
    /* [in] */ const String& text,
    /* [in] */ Integer room = 4)
{
    AutoPtr<IReader> source;
    EXPECT_EQ(NOERROR, CStringReader::New(text, IID_IReader, (IInterface**)&source));
    AutoPtr<IPushbackReader> reader;
    EXPECT_EQ(NOERROR, CPushbackReader::New(source.Get(), room, IID_IPushbackReader,
            (IInterface**)&reader));
    return reader;
}

/** Reads one char, answering it as a plain value. */
Integer ReadOne(
    /* [in] */ IReader* reader)
{
    Integer one = -2;
    EXPECT_EQ(NOERROR, reader->Read(one));
    return one;
}

}  // namespace

TEST(PushbackReaderTest, WhatIsPutBackComesOutFirst)
{
    AutoPtr<IPushbackReader> reader = AReaderOf(String("abc"));
    ASSERT_TRUE(reader != nullptr);
    AutoPtr<IReader> in = IReader::Probe(reader.Get());

    EXPECT_EQ((Integer)U'a', ReadOne(in.Get()));

    // What was read and put back is what the next read answers.
    ASSERT_EQ(NOERROR, reader->Unread(U'a'));
    EXPECT_EQ((Integer)U'a', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'b', ReadOne(in.Get()));

    // And what stands behind is still there after the put back.
    ASSERT_EQ(NOERROR, reader->Unread(U'b'));
    EXPECT_EQ((Integer)U'b', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'c', ReadOne(in.Get()));
    EXPECT_EQ(-1, ReadOne(in.Get()));
}

TEST(PushbackReaderTest, WhatIsPutBackLastComesOutFirst)
{
    AutoPtr<IPushbackReader> reader = AReaderOf(String("z"), 8);
    AutoPtr<IReader> in = IReader::Probe(reader.Get());

    Array<Char> run(2);
    run[0] = U'x';
    run[1] = U'y';
    ASSERT_EQ(NOERROR, reader->Unread(run));

    // What was put back as a run comes out in the order it was written.
    EXPECT_EQ((Integer)U'x', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'y', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'z', ReadOne(in.Get()));

    // And what is put back one at a time comes out the other way round: the
    // last put back is the first read.
    ASSERT_EQ(NOERROR, reader->Unread(U'1'));
    ASSERT_EQ(NOERROR, reader->Unread(U'2'));
    EXPECT_EQ((Integer)U'2', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'1', ReadOne(in.Get()));
}

TEST(PushbackReaderTest, TheRoomForWhatIsPutBackIsLimited)
{
    AutoPtr<IPushbackReader> reader = AReaderOf(String("abc"), 2);
    ASSERT_TRUE(reader != nullptr);

    // What fits goes in; what does not fit is refused, and what was put back
    // stands as it was.
    ASSERT_EQ(NOERROR, reader->Unread(U'1'));
    ASSERT_EQ(NOERROR, reader->Unread(U'2'));
    EXPECT_EQ(E_IO_EXCEPTION, reader->Unread(U'3'));

    Array<Char> run(3);
    run[0] = U'a';
    run[1] = U'b';
    run[2] = U'c';
    EXPECT_EQ(E_IO_EXCEPTION, reader->Unread(run));
    EXPECT_EQ(E_IO_EXCEPTION, reader->Unread(run, 1, 2));

    AutoPtr<IReader> in = IReader::Probe(reader.Get());
    EXPECT_EQ((Integer)U'2', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'1', ReadOne(in.Get()));
    EXPECT_EQ((Integer)U'a', ReadOne(in.Get()));

    // A room of nothing is not a room.
    AutoPtr<IReader> source;
    ASSERT_EQ(NOERROR, CStringReader::New(String("x"), IID_IReader, (IInterface**)&source));
    AutoPtr<IPushbackReader> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CPushbackReader::New(source.Get(), 0, IID_IPushbackReader, (IInterface**)&none));
}

TEST(PushbackReaderTest, ARunIsFilledFromWhatStandsInFront)
{
    AutoPtr<IPushbackReader> reader = AReaderOf(String("cde"), 8);
    AutoPtr<IReader> in = IReader::Probe(reader.Get());

    Array<Char> back(2);
    back[0] = U'a';
    back[1] = U'b';
    ASSERT_EQ(NOERROR, reader->Unread(back));

    // A run takes what stands in front first and what the reader holds after.
    Array<Char> room(5);
    Integer number = -1;
    ASSERT_EQ(NOERROR, in->Read(room, 0, 5, number));
    EXPECT_EQ(5, number);
    EXPECT_EQ((Char)U'a', room[0]);
    EXPECT_EQ((Char)U'b', room[1]);
    EXPECT_EQ((Char)U'c', room[2]);
    EXPECT_EQ((Char)U'd', room[3]);
    EXPECT_EQ((Char)U'e', room[4]);

    // What is passed over is passed over in the same order: in front first.
    ASSERT_EQ(NOERROR, reader->Unread(U'q'));
    Long skipped = -1;
    ASSERT_EQ(NOERROR, in->Skip(1, skipped));
    EXPECT_EQ(1L, skipped);
    EXPECT_EQ(-1, ReadOne(in.Get()));
}

TEST(PushbackReaderTest, WhatIsMarkedIsNotSupportedAndWhatIsClosedIsClosed)
{
    AutoPtr<IPushbackReader> reader = AReaderOf(String("abc"));
    AutoPtr<IReader> in = IReader::Probe(reader.Get());

    Boolean supported = true;
    ASSERT_EQ(NOERROR, in->IsMarkSupported(supported));
    EXPECT_FALSE(supported);
    // What stands in front is not the reader's to mark.
    EXPECT_EQ(E_IO_EXCEPTION, in->Mark(4));
    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());

    // What is put back is there to be had.
    ASSERT_EQ(NOERROR, reader->Unread(U'z'));
    Boolean ready = false;
    ASSERT_EQ(NOERROR, in->IsReady(ready));
    EXPECT_TRUE(ready);
    EXPECT_EQ((Integer)U'z', ReadOne(in.Get()));

    // And closing it closes what it reads from, and answers nothing more.
    ASSERT_EQ(NOERROR, in->Close());
    Integer one = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(one));
    EXPECT_EQ(E_IO_EXCEPTION, reader->Unread(U'q'));
    // Closing it again is no error.
    EXPECT_EQ(NOERROR, in->Close());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
