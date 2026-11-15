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
// ported from the java.io piped classes of libcore/ojluni. What is answered
// was measured against the JVM (see §6.199): the states of a pipe that was
// never tied, the orders of the checks, the end of the stream after the
// writing half was closed, and the dead ends a thread that went away
// without closing leaves behind.
//=========================================================================

#include <future>
#include <gtest/gtest.h>
#include <functional>
#include <thread>
#include "como/core/Thread.h"
#include "como.io.CPipedInputStream.h"
#include "como.io.CPipedOutputStream.h"
#include "como.io.CPipedReader.h"
#include "como.io.CPipedWriter.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IPipedInputStream.h"
#include "como.io.IPipedOutputStream.h"
#include "como.io.IPipedReader.h"
#include "como.io.IPipedWriter.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Byte;
using como::Char;
using como::IInterface;
using como::Integer;
using como::String;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IThread;
using como::core::Thread;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::io::CPipedInputStream;
using como::io::CPipedOutputStream;
using como::io::CPipedReader;
using como::io::CPipedWriter;
using como::io::E_IO_EXCEPTION;
using como::io::ICloseable;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IPipedReader;
using como::io::IID_IPipedInputStream;
using como::io::IID_IPipedOutputStream;
using como::io::IID_IPipedWriter;
using como::io::IID_IReader;
using como::io::IID_IWriter;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IPipedReader;
using como::io::IPipedInputStream;
using como::io::IPipedOutputStream;
using como::io::IPipedWriter;
using como::io::IReader;
using como::io::IWriter;

namespace {

/** A pipe of bytes of the size given, tied and handed out by its two faces. */
void TieBytes(
    /* [in] */ Integer pipeSize,
    /* [out] */ AutoPtr<IInputStream>& in,
    /* [out] */ AutoPtr<IOutputStream>& out)
{
    AutoPtr<IInterface> obj;
    ECode ec = (pipeSize > 0)
        ? CPipedInputStream::New(pipeSize, IID_IInputStream, (IInterface**)&obj)
        : CPipedInputStream::New(IID_IInputStream, (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    in = IInputStream::Probe(obj.Get());
    AutoPtr<IPipedInputStream> sink = IPipedInputStream::Probe(obj.Get());
    obj = nullptr;
    ec = CPipedOutputStream::New(sink.Get(), IID_IOutputStream,
            (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    out = IOutputStream::Probe(obj.Get());
}

/** A pipe of chars of the size given, tied and handed out by its two faces. */
void TieChars(
    /* [in] */ Integer pipeSize,
    /* [out] */ AutoPtr<IReader>& in,
    /* [out] */ AutoPtr<IWriter>& out)
{
    AutoPtr<IInterface> obj;
    ECode ec = (pipeSize > 0)
        ? CPipedReader::New(pipeSize, IID_IReader, (IInterface**)&obj)
        : CPipedReader::New(IID_IReader, (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    in = IReader::Probe(obj.Get());
    AutoPtr<IPipedReader> sink = IPipedReader::Probe(obj.Get());
    obj = nullptr;
    ec = CPipedWriter::New(sink.Get(), IID_IWriter, (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    out = IWriter::Probe(obj.Get());
}

/** A fresh reading half of bytes that is tied to nothing. */
AutoPtr<IInputStream> ALooseByteReader()
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, CPipedInputStream::New(IID_IInputStream,
            (IInterface**)&obj));
    return IInputStream::Probe(obj.Get());
}

/** A fresh writing half of bytes that is tied to nothing. */
AutoPtr<IOutputStream> ALooseByteWriter()
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, CPipedOutputStream::New(IID_IOutputStream,
            (IInterface**)&obj));
    return IOutputStream::Probe(obj.Get());
}

/** A fresh reading half of chars that is tied to nothing. */
AutoPtr<IReader> ALooseCharReader()
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, CPipedReader::New(IID_IReader, (IInterface**)&obj));
    return IReader::Probe(obj.Get());
}

/** A fresh writing half of chars that is tied to nothing. */
AutoPtr<IWriter> ALooseCharWriter()
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, CPipedWriter::New(IID_IWriter, (IInterface**)&obj));
    return IWriter::Probe(obj.Get());
}

/** A writing half that puts count bytes in and closes it behind. */
class ByteWriter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < mCount; i++) {
            FAIL_RETURN(mOut->Write(mFirst + i));
        }
        return mOut->Close();
    }

    AutoPtr<IOutputStream> mOut;
    Integer mFirst = 0;
    Integer mCount = 0;
};

COMO_INTERFACE_IMPL_1(ByteWriter, Thread, IThread);

/**
 * A writing half that puts one byte in and goes away without closing,
 * which is the "write end dead" of java.io.
 */
class ByteWriterThatLeaves
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        return mOut->Write(mWhat);
    }

    AutoPtr<IOutputStream> mOut;
    Integer mWhat = 0;
};

COMO_INTERFACE_IMPL_1(ByteWriterThatLeaves, Thread, IThread);

/**
 * A reading half that takes one byte and goes away without closing,
 * which is the "read end dead" of java.io.
 */
class ByteReaderThatLeaves
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        return mIn->Read(mGot);
    }

    AutoPtr<IInputStream> mIn;
    Integer mGot = -1;
};

COMO_INTERFACE_IMPL_1(ByteReaderThatLeaves, Thread, IThread);

/**
 * A writing half that puts one byte in, lingers a while, and goes away
 * without closing: the reading half that waits beside it must not wait
 * forever, which is what java.io answers "Pipe broken" for.
 */
class ByteWriterThatLingers
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        FAIL_RETURN(mOut->Write(mWhat));
        Thread::Sleep(mLinger);
        return NOERROR;
    }

    AutoPtr<IOutputStream> mOut;
    Integer mWhat = 0;
    Integer mLinger = 0;
};

COMO_INTERFACE_IMPL_1(ByteWriterThatLingers, Thread, IThread);

/** A reading half that waits for one byte and answers what it got. */
class ByteWaiter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        return mIn->Read(mGot);
    }

    AutoPtr<IInputStream> mIn;
    Integer mGot = -1;
};

COMO_INTERFACE_IMPL_1(ByteWaiter, Thread, IThread);

/** A writing half that puts a text in and closes it behind. */
class CharWriter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        FAIL_RETURN(mOut->Write(mText));
        return mOut->Close();
    }

    AutoPtr<IWriter> mOut;
    String mText;
};

COMO_INTERFACE_IMPL_1(CharWriter, Thread, IThread);

TEST(PipedTest, WhatIsAnsweredOfAPipeThatWasNeverTied)
{
    AutoPtr<IInputStream> in = ALooseByteReader();
    AutoPtr<IOutputStream> out = ALooseByteWriter();

    Integer one = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(one));
    Array<Byte> room(3);
    Integer got = 7;
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(room, 0, 3, got));
    // java.io answers the window of nothing before the state: 0, not an
    // exception.
    got = 7;
    EXPECT_EQ(NOERROR, in->Read(room, 0, 0, got));
    EXPECT_EQ(0, got);
    Integer count = -1;
    EXPECT_EQ(NOERROR, in->Available(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, in->Close());
    // An unconnected pipe stays unconnected, so the closing changed
    // nothing: "Pipe not connected", not "Pipe closed".
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(one));

    EXPECT_EQ(E_IO_EXCEPTION, out->Write(1));
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(room, 0, 3));
    // The writing half looks at its tying before the window: even a
    // window of nothing is refused here, where the reading half answers 0.
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(room, 0, 0));
    EXPECT_EQ(NOERROR, out->Flush());
    EXPECT_EQ(NOERROR, out->Close());
}

TEST(PipedTest, WhatIsRefusedAtTheDoor)
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              CPipedInputStream::New(0, IID_IInputStream, (IInterface**)&obj));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              CPipedInputStream::New(-1, IID_IInputStream, (IInterface**)&obj));
    obj = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              CPipedReader::New(0, IID_IReader, (IInterface**)&obj));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              CPipedReader::New(-1, IID_IReader, (IInterface**)&obj));
}

TEST(PipedTest, ATyingThatCannotBeMade)
{
    AutoPtr<IInterface> obj;
    AutoPtr<IPipedInputStream> r1;
    ASSERT_EQ(NOERROR, CPipedInputStream::New(IID_IPipedInputStream,
            (IInterface**)&obj));
    r1 = IPipedInputStream::Probe(obj.Get());
    AutoPtr<IPipedOutputStream> w1;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedOutputStream::New(IID_IPipedOutputStream,
            (IInterface**)&obj));
    w1 = IPipedOutputStream::Probe(obj.Get());
    AutoPtr<IPipedOutputStream> w2;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedOutputStream::New(IID_IPipedOutputStream,
            (IInterface**)&obj));
    w2 = IPipedOutputStream::Probe(obj.Get());
    AutoPtr<IPipedInputStream> r2;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedInputStream::New(IID_IPipedInputStream,
            (IInterface**)&obj));
    r2 = IPipedInputStream::Probe(obj.Get());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, r1->Connect(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, w1->Connect(nullptr));
    EXPECT_EQ(NOERROR, r1->Connect(w1.Get()));
    EXPECT_EQ(E_IO_EXCEPTION, w2->Connect(r1.Get()));
    EXPECT_EQ(E_IO_EXCEPTION, r2->Connect(w1.Get()));
    // The writing half that is tied already is refused as well, on either
    // direction of the tying.
    EXPECT_EQ(E_IO_EXCEPTION, w1->Connect(r2.Get()));
    EXPECT_EQ(E_IO_EXCEPTION, r1->Connect(w2.Get()));
}

TEST(PipedTest, ATyingOfTheCharPairAndItsClosings)
{
    AutoPtr<IInterface> obj;
    AutoPtr<IPipedReader> r1;
    ASSERT_EQ(NOERROR, CPipedReader::New(IID_IPipedReader, (IInterface**)&obj));
    r1 = IPipedReader::Probe(obj.Get());
    AutoPtr<IPipedWriter> w1;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedWriter::New(IID_IPipedWriter, (IInterface**)&obj));
    w1 = IPipedWriter::Probe(obj.Get());
    AutoPtr<IPipedWriter> w2;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedWriter::New(IID_IPipedWriter, (IInterface**)&obj));
    w2 = IPipedWriter::Probe(obj.Get());
    AutoPtr<IPipedReader> r2;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedReader::New(IID_IPipedReader, (IInterface**)&obj));
    r2 = IPipedReader::Probe(obj.Get());

    EXPECT_EQ(NOERROR, r1->Connect(w1.Get()));
    EXPECT_EQ(E_IO_EXCEPTION, w2->Connect(r1.Get()));
    EXPECT_EQ(E_IO_EXCEPTION, r2->Connect(w1.Get()));

    // A reading half that was closed is refused, which is where the pair
    // of chars differs from the pair of bytes.
    AutoPtr<IPipedReader> closedReader;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedReader::New(IID_IPipedReader, (IInterface**)&obj));
    closedReader = IPipedReader::Probe(obj.Get());
    AutoPtr<ICloseable> closedReaderFace = ICloseable::Probe(obj.Get());
    EXPECT_EQ(NOERROR, closedReaderFace->Close());
    AutoPtr<IPipedWriter> w3;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedWriter::New(IID_IPipedWriter, (IInterface**)&obj));
    w3 = IPipedWriter::Probe(obj.Get());
    EXPECT_EQ(E_IO_EXCEPTION, w3->Connect(closedReader.Get()));

    // A writing half that was closed already is refused too.
    AutoPtr<IPipedWriter> closedWriter;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedWriter::New(IID_IPipedWriter, (IInterface**)&obj));
    closedWriter = IPipedWriter::Probe(obj.Get());
    AutoPtr<ICloseable> closedWriterFace = ICloseable::Probe(obj.Get());
    EXPECT_EQ(NOERROR, closedWriterFace->Close());
    EXPECT_EQ(E_IO_EXCEPTION, closedWriter->Connect(r2.Get()));
}

TEST(PipedTest, AByteReaderThatWasClosedIsStillTied)
{
    // java.io's PipedOutputStream ties a reading half that was closed as
    // well: the closing is found by the first write, not by the tying.
    AutoPtr<IInterface> obj;
    AutoPtr<IPipedInputStream> r1;
    ASSERT_EQ(NOERROR, CPipedInputStream::New(IID_IPipedInputStream,
            (IInterface**)&obj));
    r1 = IPipedInputStream::Probe(obj.Get());
    AutoPtr<ICloseable> r1Face = ICloseable::Probe(obj.Get());
    EXPECT_EQ(NOERROR, r1Face->Close());
    AutoPtr<IPipedOutputStream> w1;
    obj = nullptr;
    ASSERT_EQ(NOERROR, CPipedOutputStream::New(IID_IPipedOutputStream,
            (IInterface**)&obj));
    w1 = IPipedOutputStream::Probe(obj.Get());
    EXPECT_EQ(NOERROR, w1->Connect(r1.Get()));
    AutoPtr<IOutputStream> w1Face = IOutputStream::Probe(obj.Get());
    EXPECT_EQ(E_IO_EXCEPTION, w1Face->Write(1));
}

TEST(PipedTest, WhatIsWrittenComesBackInTheOrderItWasWritten)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));

    for (Integer i = 1; i <= 5; i++) {
        EXPECT_EQ(NOERROR, out->Write(i));
    }
    Integer count = 0;
    EXPECT_EQ(NOERROR, in->Available(count));
    EXPECT_EQ(5, count);
    Integer one = 0;
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(1, one);

    Array<Byte> room(4);
    Integer got = 0;
    EXPECT_EQ(NOERROR, in->Read(room, 0, 4, got));
    EXPECT_EQ(4, got);
    EXPECT_EQ(2, room[0]);
    EXPECT_EQ(5, room[3]);

    // A window longer than what is inside takes what is inside and
    // answers with that many.
    EXPECT_EQ(NOERROR, out->Write(6));
    EXPECT_EQ(NOERROR, out->Write(7));
    EXPECT_EQ(NOERROR, out->Write(8));
    Array<Byte> wide(10);
    got = 0;
    EXPECT_EQ(NOERROR, in->Read(wide, 0, 10, got));
    EXPECT_EQ(3, got);
    EXPECT_EQ(6, wide[0]);

    // The writing half is closed: what is inside is answered first, and
    // then the end of the stream, again and again.
    EXPECT_EQ(NOERROR, out->Close());
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(-1, one);
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(-1, one);
    got = 5;
    EXPECT_EQ(NOERROR, in->Read(room, 0, 3, got));
    EXPECT_EQ(-1, got);
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(1));
    EXPECT_EQ(NOERROR, out->Close());
    EXPECT_EQ(NOERROR, in->Available(count));
    EXPECT_EQ(0, count);
}

TEST(PipedTest, WhatAReadingHalfThatWasClosedLeavesBehind)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));
    EXPECT_EQ(NOERROR, out->Write(7));
    Integer count = 0;
    EXPECT_EQ(NOERROR, in->Available(count));
    EXPECT_EQ(1, count);

    EXPECT_EQ(NOERROR, in->Close());
    Integer one = 0;
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(1));
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(one));
    Array<Byte> room(3);
    Integer got = 7;
    // The window of nothing is answered before the state, which is what
    // the JVM was measured to do.
    EXPECT_EQ(NOERROR, in->Read(room, 0, 0, got));
    EXPECT_EQ(0, got);
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(room, 0, 3, got));
    EXPECT_EQ(NOERROR, in->Close());
    EXPECT_EQ(NOERROR, out->Flush());
}

TEST(PipedTest, WindowsThatLieOutsideAreRefused)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));
    EXPECT_EQ(NOERROR, out->Write(1));
    EXPECT_EQ(NOERROR, out->Write(2));
    EXPECT_EQ(NOERROR, out->Write(3));

    Array<Byte> room(3);
    Integer got = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(room, -1, 2, got));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(room, 0, -1, got));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(room, 2, 2, got));
    EXPECT_EQ(NOERROR, in->Read(room, 3, 0, got));
    EXPECT_EQ(0, got);
    EXPECT_EQ(NOERROR, out->Write(room, 3, 0));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(room, -1, 2));

    // The pair of chars refuses a window that lies outside as well.
    AutoPtr<IReader> rin;
    AutoPtr<IWriter> wout;
    ASSERT_NO_FATAL_FAILURE(TieChars(0, rin, wout));
    Array<Char> chars(3);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, rin->Read(chars, -1, 2, got));
    // A buffer that is not there is refused, which is what java.io
    // answers as a NullPointerException.
    Array<Char> nothing;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, wout->Write(nothing, 0, 3));
    EXPECT_EQ(NOERROR, wout->Write(chars, 3, 0));
}

TEST(PipedTest, TheCharPairAnswersTheSameThingsInItsOwnWay)
{
    // A reader that was never tied refuses before the window: a read of a
    // zero-length window is "Pipe not connected" here, where the pair of
    // bytes answers 0.
    AutoPtr<IReader> looseIn = ALooseCharReader();
    Array<Char> room(3);
    Integer got = 7;
    EXPECT_EQ(E_IO_EXCEPTION, looseIn->Read(room, 0, 0, got));

    // The round trip.
    AutoPtr<IReader> in;
    AutoPtr<IWriter> out;
    ASSERT_NO_FATAL_FAILURE(TieChars(0, in, out));
    EXPECT_EQ(NOERROR, out->Write(String("abcd")));
    Boolean ready = false;
    EXPECT_EQ(NOERROR, in->IsReady(ready));
    EXPECT_EQ(true, ready);
    Integer one = 0;
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ('a', one);
    EXPECT_EQ(NOERROR, in->Read(room, 0, 3, got));
    EXPECT_EQ(3, got);
    EXPECT_EQ('b', room[0]);
    EXPECT_EQ('d', room[2]);
    EXPECT_EQ(NOERROR, in->IsReady(ready));
    EXPECT_EQ(false, ready);

    // The writing half is closed.
    EXPECT_EQ(NOERROR, out->Close());
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(-1, one);
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(1));
    // This is where the writer of chars differs from the stream of bytes:
    // its Flush refuses a pipe that was closed.
    EXPECT_EQ(E_IO_EXCEPTION, out->Flush());

    // The reading half is closed.
    AutoPtr<IReader> rin;
    AutoPtr<IWriter> wout;
    ASSERT_NO_FATAL_FAILURE(TieChars(0, rin, wout));
    EXPECT_EQ(NOERROR, wout->Write('q'));
    EXPECT_EQ(NOERROR, rin->Close());
    EXPECT_EQ(E_IO_EXCEPTION, wout->Write('a'));
    EXPECT_EQ(E_IO_EXCEPTION, rin->Read(one));
    EXPECT_EQ(E_IO_EXCEPTION, rin->IsReady(ready));
    EXPECT_EQ(E_IO_EXCEPTION, wout->Flush());
}

TEST(PipedTest, AWriterThatWentAwayWithoutClosingIsFound)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));
    AutoPtr<ByteWriterThatLeaves> writer = new ByteWriterThatLeaves();
    writer->Constructor();
    writer->mOut = out;
    writer->mWhat = 42;
    ASSERT_EQ(NOERROR, writer->Start());
    ASSERT_EQ(NOERROR, writer->Join());

    // What the dead writer left inside is answered as usual.
    Integer one = 0;
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(42, one);
    // And then the writing end is known to be dead: "Write end dead".
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(one));
}

TEST(PipedTest, AReaderThatWentAwayWithoutClosingIsFound)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));
    EXPECT_EQ(NOERROR, out->Write(1));

    AutoPtr<ByteReaderThatLeaves> reader = new ByteReaderThatLeaves();
    reader->Constructor();
    reader->mIn = in;
    ASSERT_EQ(NOERROR, reader->Start());
    ASSERT_EQ(NOERROR, reader->Join());
    EXPECT_EQ(1, reader->mGot);

    // The reading half is known to be gone: "Read end dead".
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(2));
}

TEST(PipedTest, AReaderWaitingBesideAWriterThatDiesIsLetOut)
{
    // The writing half is alive when the reader comes, and dies while the
    // reader waits: the reader must not wait forever beside it. java.io
    // answers "Pipe broken" after two full seconds of waiting.
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));
    AutoPtr<ByteWriterThatLingers> writer = new ByteWriterThatLingers();
    writer->Constructor();
    writer->mOut = out;
    writer->mWhat = 7;
    writer->mLinger = 1000;
    ASSERT_EQ(NOERROR, writer->Start());

    // The first byte is taken while the writer still stands, so the next
    // read may only be let out by the death of the writer.
    Integer one = 0;
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(7, one);
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(one));
    ASSERT_EQ(NOERROR, writer->Join());
}

TEST(PipedTest, AWriterThatWaitsForRoomIsWokenByAReader)
{
    // A pipe of four bytes takes three; the fourth write waits for the
    // reader to come, and the ten bytes come out in the order they went
    // in, over the wrap of the circular buffer.
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(4, in, out));
    AutoPtr<ByteWriter> writer = new ByteWriter();
    writer->Constructor();
    writer->mOut = out;
    writer->mFirst = 0;
    writer->mCount = 10;
    ASSERT_EQ(NOERROR, writer->Start());

    Array<Byte> room(4);
    Integer got = 0;
    for (Integer taken = 0; taken < 10; taken += got) {
        EXPECT_EQ(NOERROR, in->Read(room, 0, 4, got));
        ASSERT_GT(got, 0);
        for (Integer i = 0; i < got; i++) {
            EXPECT_EQ(taken + i, room[i]);
        }
    }
    ASSERT_EQ(NOERROR, writer->Join());
    Integer one = 0;
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(-1, one);
}

TEST(PipedTest, AReaderThatWaitsForBytesIsWokenByAWriter)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));
    AutoPtr<ByteWaiter> waiter = new ByteWaiter();
    waiter->Constructor();
    waiter->mIn = in;
    ASSERT_EQ(NOERROR, waiter->Start());

    // The reader stands in its wait while this byte is written, so the
    // handover can only have gone through the pipe.
    Thread::Sleep(50);
    EXPECT_EQ(NOERROR, out->Write(97));
    ASSERT_EQ(NOERROR, waiter->Join());
    EXPECT_EQ(97, waiter->mGot);
}

TEST(PipedTest, ManyBytesGoThroughASmallPipeInTheOrderTheyWereWritten)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(128, in, out));
    AutoPtr<ByteWriter> writer = new ByteWriter();
    writer->Constructor();
    writer->mOut = out;
    writer->mFirst = 0;
    writer->mCount = 5000;
    ASSERT_EQ(NOERROR, writer->Start());

    Array<Byte> room(300);
    Integer got = 0;
    for (Integer taken = 0; taken < 5000; taken += got) {
        EXPECT_EQ(NOERROR, in->Read(room, 0, 300, got));
        ASSERT_GT(got, 0);
        for (Integer i = 0; i < got; i++) {
            EXPECT_EQ((Byte)((taken + i) & 0xFF), room[i]);
        }
    }
    ASSERT_EQ(NOERROR, writer->Join());
}

TEST(PipedTest, CharsGoFromOneThreadIntoAnother)
{
    AutoPtr<IReader> in;
    AutoPtr<IWriter> out;
    ASSERT_NO_FATAL_FAILURE(TieChars(0, in, out));
    AutoPtr<CharWriter> writer = new CharWriter();
    writer->Constructor();
    writer->mOut = out;
    writer->mText = String("hello");
    ASSERT_EQ(NOERROR, writer->Start());

    Integer one = 0;
    const char* text = "hello";
    for (Integer i = 0; i < 5; i++) {
        EXPECT_EQ(NOERROR, in->Read(one));
        EXPECT_EQ((Integer)text[i], one);
    }
    ASSERT_EQ(NOERROR, writer->Join());
    EXPECT_EQ(NOERROR, in->Read(one));
    EXPECT_EQ(-1, one);
}

}  // namespace

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}


namespace {

/**
 * Runs the two sides of a pipe, each on a thread of its own, and says whether
 * both were done within the time given.
 *
 * What is looked for is a deadlock: one side holding what the other one wants
 * and the other way round. A deadlock cannot be seen any other way - the two
 * threads simply never come back - so the two of them stand in a thread that is
 * let go of, and the case waits on a promise instead of joining them: a case
 * that hangs would hang the whole binary.
 */
Boolean BothSidesFinish(
    /* [in] */ std::function<void()> reading,
    /* [in] */ std::function<void()> writing,
    /* [in] */ Integer seconds)
{
    auto done = std::make_shared<std::promise<void>>();
    auto signal = done->get_future();
    std::thread([reading, writing, done] {
        std::thread here(reading);
        std::thread there(writing);
        here.join();
        there.join();
        done->set_value();
    }).detach();
    return (std::future_status::ready == signal.wait_for(std::chrono::seconds(seconds)));
}

}  // namespace

/**
 * The writing side is slow and the reading side stands waiting for bytes: what
 * the reader waits on and what the writer holds are the same two things the
 * other way round in the next case, and a handover that holds one while asking
 * for the other is a deadlock (the sanitizer's lock-order graph says so: the
 * pipe's mutex and the one inside its condition variable are taken in both
 * orders).
 *
 * Both sides must come back. What is measured is only that they do - the
 * interleaving that would deadlock is not something a case can be made to
 * happen on purpose, so this is a guard and not a proof.
 */
TEST(PipedTest, NeitherSideWaitsForTheOtherForeverWhenBytesComeSlowly)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(0, in, out));

    const Integer COUNT = 200;
    Boolean finished = BothSidesFinish(
        [&]() {                       // the reading side
            Array<Byte> room(8);
            Integer got = 0;
            Integer taken = 0;
            while (taken < COUNT) {
                if (FAILED(in->Read(room, 0, 8, got)) || (got <= 0)) {
                    break;
                }
                taken += got;
            }
        },
        [&]() {                       // the writing side, one byte at a time
            for (Integer i = 0;  i < COUNT;  i++) {
                if (FAILED(out->Write((Byte)(i & 0x7F)))) {
                    break;
                }
                if (0 == (i % 7)) {
                    std::this_thread::sleep_for(std::chrono::microseconds(200));
                }
            }
            AutoPtr<ICloseable> end = ICloseable::Probe(out.Get());
            if (end != nullptr) {
                end->Close();
            }
        }, 30);

    EXPECT_TRUE(finished) << "the two sides waited for each other and did not come back";
}

/**
 * The other way round: the writing side is fast and has to wait for room, the
 * reading side takes its time. Same guard, opposite direction.
 */
TEST(PipedTest, NeitherSideWaitsForTheOtherForeverWhenRoomComesSlowly)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    ASSERT_NO_FATAL_FAILURE(TieBytes(8, in, out));

    const Integer COUNT = 400;
    Boolean finished = BothSidesFinish(
        [&]() {                       // the reading side, taking its time
            Array<Byte> room(4);
            Integer got = 0;
            Integer taken = 0;
            while (taken < COUNT) {
                if (FAILED(in->Read(room, 0, 4, got)) || (got <= 0)) {
                    break;
                }
                taken += got;
                std::this_thread::sleep_for(std::chrono::microseconds(150));
            }
        },
        [&]() {                       // the writing side, never waiting by itself
            for (Integer i = 0;  i < COUNT;  i++) {
                if (FAILED(out->Write((Byte)(i & 0x7F)))) {
                    break;
                }
            }
            AutoPtr<ICloseable> end = ICloseable::Probe(out.Get());
            if (end != nullptr) {
                end->Close();
            }
        }, 30);

    EXPECT_TRUE(finished) << "the two sides waited for each other and did not come back";
}
