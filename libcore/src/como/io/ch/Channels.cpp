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

#include "como/io/Channels.h"
#include "como/io/CInputStreamReader.h"
#include "como/io/COutputStreamWriter.h"
#include "como/io/ByteBufferFactory.h"
#include "como.io.IBuffer.h"

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::ByteBufferFactory;
using como::io::CInputStreamReader;
using como::io::COutputStreamWriter;
using como::io::IByteBuffer;
using como::io::IBuffer;
using como::io::channels::IID_IReadableByteChannel;
using como::io::channels::IID_IWritableByteChannel;
using como::io::IID_IReader;
using como::io::IID_IWriter;
using como::io::IOutputStream;
using como::io::IReader;
using como::io::IWriter;

namespace como {
namespace io {

/** A buffer of the capacity given, which the caller lets go of. */
static AutoPtr<IByteBuffer> ABufferOf(
    /* [in] */ Integer capacity)
{
    IByteBuffer* made = nullptr;
    if (FAILED(ByteBufferFactory::Allocate(capacity, &made)) || nullptr == made) {
        return nullptr;
    }
    AutoPtr<IByteBuffer> buffer = made;
    made->Release();
    return buffer;
}

/** A stream that reads what the channel it holds reads. */
class ChannelInputStream
    : public SyncObject
    , public IInputStream
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IReadableByteChannel* channel)
    {
        mChannel = channel;
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Integer& value) override
    {
        Array<Byte> one(1);

        if (one.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        Integer got = 0;
        FAIL_RETURN(Read(one, 0, 1, got));
        value = (got <= 0) ? got : (Integer)(unsigned char)one[0];
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override
    {
        return Read(buffer, 0, buffer.GetLength(), number);
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override
    {
        number = 0;
        /**
         * The window is asked of what is left rather than of a sum: a place
         * and a size that are each within an Integer can add up to one that is
         * not, and the sum of the two widest there are comes out negative -
         * which answers that a window that is not in the array is in it, and
         * the room it asks for is then asked of the system. A buffer that is
         * not there is not an array of no bytes either: java answers it, and
         * answers it before anything is read.
         */
        if (buffer.IsNull()) {
            return E_NULL_POINTER_EXCEPTION;
        }
        Integer length = (Integer)buffer.GetLength();
        if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
            return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == size) {
            return NOERROR;
        }
        // The channel is asked through a buffer of the room wanted, and what
        // came in is handed over: a stream hands out bytes, a channel hands
        // out what it read from a buffer.
        AutoPtr<IByteBuffer> through = ABufferOf(size);
        if (nullptr == through) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Integer got = 0;
        FAIL_RETURN(mChannel->Read(through.Get(), got));
        if (got <= 0) {
            number = got;
            return NOERROR;
        }
        // What is read is taken from the start of the buffer, one byte at a
        // time: the read moved the buffer's place to its end, and a bulk get
        // from where it stands would find nothing.
        for (Integer i = 0; i < got; i++) {
            Byte b = 0;
            FAIL_RETURN(through->Get(i, b));
            buffer[offset + i] = b;
        }
        number = got;
        return NOERROR;
    }

    ECode Available(
        /* [out] */ Integer& number) override
    {
        // A channel says nothing about how much is there before it is asked;
        // java's channel-backed stream answers 0 as well.
        number = 0;
        return NOERROR;
    }

    ECode Close() override
    {
        return mChannel->Close();
    }

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override
    {
        supported = false;
        return NOERROR;
    }

    ECode Mark(
        /* [in] */ Integer readLimit) override
    {
        return NOERROR;
    }

    ECode Reset() override
    {
        return AStreamThatCannotGoBack();
    }

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& skipped) override
    {
        skipped = 0;
        AutoPtr<IByteBuffer> through;
        Integer room = (Integer)((count > 4096) ? 4096 : count);
        if (room <= 0) {
            return NOERROR;
        }
        through = ABufferOf(room);
        if (nullptr == through) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Integer got = 0;
        FAIL_RETURN(mChannel->Read(through.Get(), got));
        skipped = (got < 0) ? 0 : got;
        return NOERROR;
    }

private:
    ECode AStreamThatCannotGoBack()
    {
        // java's mark/reset over a channel is not supported either.
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    AutoPtr<IReadableByteChannel> mChannel;
};

COMO_INTERFACE_IMPL_1(ChannelInputStream, SyncObject, IInputStream);

/** A stream that writes what the channel it holds writes. */
class ChannelOutputStream
    : public SyncObject
    , public IOutputStream
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IWritableByteChannel* channel)
    {
        mChannel = channel;
        return NOERROR;
    }

    ECode Write(
        /* [in] */ Integer byte) override
    {
        Array<Byte> one(1);

        if (one.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        one[0] = (Byte)byte;
        return Write(one, 0, 1);
    }

    ECode Write(
        /* [in] */ const Array<Byte>& buffer) override
    {
        return Write(buffer, 0, buffer.GetLength());
    }

    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override
    {
        // Asked the same way as the reading half above, for the same reason.
        if (buffer.IsNull()) {
            return E_NULL_POINTER_EXCEPTION;
        }
        Integer length = (Integer)buffer.GetLength();
        if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
            return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (0 == size) {
            return NOERROR;
        }
        AutoPtr<IByteBuffer> through = ABufferOf(size);
        if (nullptr == through) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        FAIL_RETURN(through->Put(buffer, offset, size));
        FAIL_RETURN(IBuffer::Probe(through.Get())->Flip());
        Integer sent = 0;
        return mChannel->Write(through.Get(), sent);
    }

    ECode Flush() override
    {
        // Nothing is held back here: what was written went over already.
        return NOERROR;
    }

    ECode Close() override
    {
        return mChannel->Close();
    }

private:
    AutoPtr<IWritableByteChannel> mChannel;
};

COMO_INTERFACE_IMPL_1(ChannelOutputStream, SyncObject, IOutputStream);

/** A channel that reads what the stream it holds reads. */
class StreamReadableChannel
    : public SyncObject
    , public IReadableByteChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IInputStream* stream)
    {
        mStream = stream;
        return NOERROR;
    }

    ECode Read(
        /* [in] */ IByteBuffer* dst,
        /* [out] */ Integer& bytesRead) override
    {
        bytesRead = 0;
        if (nullptr == dst) {
            return E_NULL_POINTER_EXCEPTION;
        }
        Integer room = 0;
        FAIL_RETURN(IBuffer::Probe(dst)->Remaining(room));
        if (0 == room) {
            return NOERROR;
        }
        AutoPtr<IByteBuffer> through = ABufferOf(room);
        if (nullptr == through) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Array<Byte> taken(room);
        Integer got = 0;
        FAIL_RETURN(mStream->Read(taken, 0, room, got));
        if (got <= 0) {
            bytesRead = got;
            return NOERROR;
        }
        for (Integer i = 0; i < got; i++) {
            FAIL_RETURN(through->Put(taken[i]));
        }
        FAIL_RETURN(IBuffer::Probe(through.Get())->Flip());
        Array<Byte> out(got);
        FAIL_RETURN(through->Get(out, 0, got));
        FAIL_RETURN(dst->Put(out, 0, got));
        bytesRead = got;
        return NOERROR;
    }

    ECode IsBlocking(
        /* [out] */ Boolean& blocking) override
    {
        blocking = true;
        return NOERROR;
    }

    ECode IsOpen(
        /* [out] */ Boolean& open) override
    {
        // The streams of this tree answer no such question; a channel over one
        // is open until it is closed, which is tracked here.
        open = mOpen;
        return NOERROR;
    }

    ECode Close() override
    {
        if (!mOpen) {
            return NOERROR;
        }
        mOpen = false;
        return mStream->Close();
    }

private:
    AutoPtr<IInputStream> mStream;
    Boolean mOpen = true;
};

COMO_INTERFACE_IMPL_1(StreamReadableChannel, SyncObject, IReadableByteChannel);

/** A channel that writes what the stream it holds writes. */
class StreamWritableChannel
    : public SyncObject
    , public IWritableByteChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IOutputStream* stream)
    {
        mStream = stream;
        return NOERROR;
    }

    ECode Write(
        /* [in] */ IByteBuffer* src,
        /* [out] */ Integer& bytesWritten) override
    {
        bytesWritten = 0;
        if (nullptr == src) {
            return E_NULL_POINTER_EXCEPTION;
        }
        Integer left = 0;
        FAIL_RETURN(IBuffer::Probe(src)->Remaining(left));
        if (0 == left) {
            return NOERROR;
        }
        Array<Byte> taken(left);
        FAIL_RETURN(src->Get(taken));
        FAIL_RETURN(mStream->Write(taken, 0, left));
        bytesWritten = left;
        return NOERROR;
    }

    ECode IsBlocking(
        /* [out] */ Boolean& blocking) override
    {
        blocking = true;
        return NOERROR;
    }

    ECode IsOpen(
        /* [out] */ Boolean& open) override
    {
        open = mOpen;
        return NOERROR;
    }

    ECode Close() override
    {
        if (!mOpen) {
            return NOERROR;
        }
        mOpen = false;
        return mStream->Close();
    }

private:
    AutoPtr<IOutputStream> mStream;
    Boolean mOpen = true;
};

COMO_INTERFACE_IMPL_1(StreamWritableChannel, SyncObject, IWritableByteChannel);

ECode Channels::NewInputStream(
    /* [in] */ IReadableByteChannel* channel,
    /* [out] */ AutoPtr<IInputStream>& stream)
{
    stream = nullptr;
    if (nullptr == channel) {
        return E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<ChannelInputStream> made = new ChannelInputStream();
    FAIL_RETURN(made->Constructor(channel));
    stream = (IInputStream*)made.Get();
    return NOERROR;
}

ECode Channels::NewOutputStream(
    /* [in] */ IWritableByteChannel* channel,
    /* [out] */ AutoPtr<IOutputStream>& stream)
{
    stream = nullptr;
    if (nullptr == channel) {
        return E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<ChannelOutputStream> made = new ChannelOutputStream();
    FAIL_RETURN(made->Constructor(channel));
    stream = (IOutputStream*)made.Get();
    return NOERROR;
}

ECode Channels::NewChannel(
    /* [in] */ IInputStream* stream,
    /* [out] */ AutoPtr<IReadableByteChannel>& channel)
{
    channel = nullptr;
    if (nullptr == stream) {
        return E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<StreamReadableChannel> made = new StreamReadableChannel();
    FAIL_RETURN(made->Constructor(stream));
    channel = (IReadableByteChannel*)made.Get();
    return NOERROR;
}

ECode Channels::NewChannel(
    /* [in] */ IOutputStream* stream,
    /* [out] */ AutoPtr<IWritableByteChannel>& channel)
{
    channel = nullptr;
    if (nullptr == stream) {
        return E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<StreamWritableChannel> made = new StreamWritableChannel();
    FAIL_RETURN(made->Constructor(stream));
    channel = (IWritableByteChannel*)made.Get();
    return NOERROR;
}

ECode Channels::NewReader(
    /* [in] */ IReadableByteChannel* channel,
    /* [in] */ ICharsetDecoder* decoder,
    /* [in] */ Integer minBufferCapacity,
    /* [out] */ AutoPtr<IReader>& reader)
{
    reader = nullptr;
    if (nullptr == channel) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == decoder) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (minBufferCapacity < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<IInputStream> stream;
    FAIL_RETURN(NewInputStream(channel, stream));
    // The readers of this tree read what the text needs; the capacity asked
    // for is taken as a hint, which java's reader takes as a floor.
    return CInputStreamReader::New(stream, decoder, IID_IReader, (IInterface**)&reader);
}

ECode Channels::NewWriter(
    /* [in] */ IWritableByteChannel* channel,
    /* [in] */ ICharsetEncoder* encoder,
    /* [in] */ Integer minBufferCapacity,
    /* [out] */ AutoPtr<IWriter>& writer)
{
    writer = nullptr;
    if (nullptr == channel) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == encoder) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (minBufferCapacity < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<IOutputStream> stream;
    FAIL_RETURN(NewOutputStream(channel, stream));
    return COutputStreamWriter::New(stream, encoder, IID_IWriter, (IInterface**)&writer);
}

}  // namespace io
}  // namespace como
