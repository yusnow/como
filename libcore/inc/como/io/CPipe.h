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

#ifndef COMO_IO_CPIPE_H_
#define COMO_IO_CPIPE_H_

#include "como/core/SyncObject.h"
#include "como.io.channels.IPipe.h"
#include "como.io.channels.IReadableByteChannel.h"
#include "como.io.channels.IWritableByteChannel.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include "_como_io_CPipe.h"

namespace como {
namespace io {

using como::core::SyncObject;
using como::io::channels::IPipe;
using como::io::channels::IID_IPipe;
using como::io::channels::IReadableByteChannel;
using como::io::channels::IID_IReadableByteChannel;
using como::io::channels::IWritableByteChannel;
using como::io::channels::IID_IWritableByteChannel;

/**
 * A pair of channels that carry bytes from one end to the other, the
 * counterpart of java's Pipe, see libcore/luni java/nio/channels/Pipe.java.
 * The two ends answer their own faces only: the source end is read from, the
 * sink end is written to, and either may be closed on its own - closing the
 * sink is how the reader is told that nothing more is coming.
 */
class COM_PUBLIC Pipe
    : public SyncObject
    , public IPipe
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode GetSource(
        /* [out] */ AutoPtr<IReadableByteChannel>& source) override;

    ECode GetSink(
        /* [out] */ AutoPtr<IWritableByteChannel>& sink) override;

private:
    friend class PipeSource;
    friend class PipeSink;

    AutoPtr<IFileDescriptor> mReadFd;
    AutoPtr<IFileDescriptor> mWriteFd;
    AutoPtr<IReadableByteChannel> mSource;
    AutoPtr<IWritableByteChannel> mSink;
};

Coclass(CPipe), public Pipe {
public:
    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CPIPE_H_
