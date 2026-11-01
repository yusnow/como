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

#ifndef COMO_IO_CHANNELS_H_
#define COMO_IO_CHANNELS_H_

#include "como.io.channels.IReadableByteChannel.h"
#include "como.io.channels.IWritableByteChannel.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.ICharsetEncoder.h"

namespace como {
namespace io {

using como::io::channels::IReadableByteChannel;
using como::io::channels::IWritableByteChannel;
using como::io::charset::ICharsetDecoder;
using como::io::charset::ICharsetEncoder;

/**
 * The ways between the channels and the streams of this tree, the counterpart
 * of java.nio.channels.Channels, see libcore/luni
 * java/nio/channels/Channels.java: a stream can be asked for the channel over
 * it, and a channel for the stream that reads from it or writes to it.
 *
 * What is answered is a view, not a copy: what goes through the stream goes
 * through the channel it was made over, and closing one closes the other.
 */
class COM_PUBLIC Channels
{
public:
    /**
     * Answers a stream that reads what the channel reads, waiting when the
     * channel waits and answering -1 when nothing more is coming.
     *
     * Returns E_NULL_POINTER_EXCEPTION when channel is not there.
     */
    static ECode NewInputStream(
        /* [in] */ IReadableByteChannel* channel,
        /* [out] */ AutoPtr<IInputStream>& stream);

    /**
     * Answers a stream that writes what the channel writes.
     *
     * Returns E_NULL_POINTER_EXCEPTION when channel is not there.
     */
    static ECode NewOutputStream(
        /* [in] */ IWritableByteChannel* channel,
        /* [out] */ AutoPtr<IOutputStream>& stream);

    /**
     * Answers the channel that reads the stream given.
     *
     * Returns E_NULL_POINTER_EXCEPTION when stream is not there.
     */
    static ECode NewChannel(
        /* [in] */ IInputStream* stream,
        /* [out] */ AutoPtr<IReadableByteChannel>& channel);

    /**
     * Answers the channel that writes the stream given.
     *
     * Returns E_NULL_POINTER_EXCEPTION when stream is not there.
     */
    static ECode NewChannel(
        /* [in] */ IOutputStream* stream,
        /* [out] */ AutoPtr<IWritableByteChannel>& channel);

    /**
     * Answers a reader of the text the channel carries, decoded by the
     * decoder given. The capacity asked for is how much room the reader is
     * told it may hold; the readers of this tree read what the text needs,
     * so the number is taken as an answer that there may be one.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the channel or the decoder is
     * not there, and E_ILLEGAL_ARGUMENT_EXCEPTION when the capacity is
     * negative.
     */
    static ECode NewReader(
        /* [in] */ IReadableByteChannel* channel,
        /* [in] */ ICharsetDecoder* decoder,
        /* [in] */ Integer minBufferCapacity,
        /* [out] */ AutoPtr<IReader>& reader);

    /**
     * Answers a writer of the text the channel carries, encoded by the
     * encoder given.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the channel or the encoder is
     * not there, and E_ILLEGAL_ARGUMENT_EXCEPTION when the capacity is
     * negative.
     */
    static ECode NewWriter(
        /* [in] */ IWritableByteChannel* channel,
        /* [in] */ ICharsetEncoder* encoder,
        /* [in] */ Integer minBufferCapacity,
        /* [out] */ AutoPtr<IWriter>& writer);
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHANNELS_H_
