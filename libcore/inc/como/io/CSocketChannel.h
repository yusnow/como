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

#ifndef COMO_IO_CSOCKETCHANNEL_H_
#define COMO_IO_CSOCKETCHANNEL_H_

#include "como/core/SyncObject.h"
#include "como.io.channels.ISelectableChannel.h"
#include "como.io.channels.ISocketChannel.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include "como.net.IInetSocketAddress.h"
#include "_como_io_CSocketChannel.h"

namespace como {
namespace io {

using como::core::SyncObject;
using como::io::channels::ISelectableChannel;
using como::io::channels::ISocketChannel;
using como::io::channels::IID_ISocketChannel;
using como::net::IInetSocketAddress;

/**
 * A channel over a socket of the stream kind, the counterpart of java's
 * SocketChannel, see libcore/luni java/nio/channels/SocketChannel.java. The
 * socket stands nowhere until the channel is connected; what goes over it is
 * read and written through a byte buffer, the same way the channel over a
 * file does it, and the waiting is the socket's own.
 */
class COM_PUBLIC SocketChannel
    : public SyncObject
    , public ISocketChannel
    , public ISelectableChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    /** Takes over a socket that is already connected, which is what the
     * channel that waits for connections answers one of its own with. */
    ECode Adopt(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Boolean connected);

    ECode Connect(
        /* [in] */ IInetSocketAddress* address) override;

    ECode Connect(
        /* [in] */ IInetSocketAddress* address,
        /* [out] */ Boolean& connected) override;

    ECode FinishConnect(
        /* [out] */ Boolean& done) override;

    ECode IsConnectionPending(
        /* [out] */ Boolean& pending) override;

    ECode IsConnected(
        /* [out] */ Boolean& connected) override;

    ECode GetLocalSocketAddress(
        /* [out] */ AutoPtr<IInetSocketAddress>& address) override;

    ECode Read(
        /* [in] */ IByteBuffer* dst,
        /* [out] */ Integer& bytesRead) override;

    ECode Write(
        /* [in] */ IByteBuffer* src,
        /* [out] */ Integer& bytesWritten) override;

    ECode GetTcpNoDelay(
        /* [out] */ Boolean& on) override;

    ECode SetTcpNoDelay(
        /* [in] */ Boolean on) override;

    ECode GetKeepAlive(
        /* [out] */ Boolean& on) override;

    ECode SetKeepAlive(
        /* [in] */ Boolean on) override;

    ECode GetReceiveBufferSize(
        /* [out] */ Integer& size) override;

    ECode SetReceiveBufferSize(
        /* [in] */ Integer size) override;

    ECode GetSendBufferSize(
        /* [out] */ Integer& size) override;

    ECode SetSendBufferSize(
        /* [in] */ Integer size) override;

    ECode Read(
        /* [in] */ const Array<IByteBuffer*>& dsts,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ Integer& bytesRead) override;

    ECode Write(
        /* [in] */ const Array<IByteBuffer*>& srcs,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ Integer& bytesWritten) override;

    ECode ShutdownInput() override;

    ECode ShutdownOutput() override;

    ECode Close() override;

    ECode ConfigureBlocking(
        /* [in] */ Boolean block) override;

    ECode IsBlocking(
        /* [out] */ Boolean& blocking) override;

    ECode ValidOps(
        /* [out] */ Integer& ops) override;

    ECode GetFileDescriptor(
        /* [out] */ AutoPtr<IFileDescriptor>& fd) override;

    ECode IsOpen(
        /* [out] */ Boolean& open) override;

private:
    ECode CheckOpen();

    ECode CheckConnected();

    AutoPtr<IFileDescriptor> mFd;
    Boolean mOpen = true;
    Boolean mBlocking = true;

    /** Tells the descriptor whether to wait. */
    ECode SetWaiting(
        /* [in] */ Boolean block);
    Boolean mConnected = false;
    Boolean mPending = false;
    Boolean mInputShut = false;
    Boolean mOutputShut = false;
};

Coclass(CSocketChannel), public SocketChannel {
public:
    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CSOCKETCHANNEL_H_
