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

#include "como/io/CSocketChannel.h"
#include "como.io.IBuffer.h"
#include "como.net.IInetAddress.h"
#include "libcore/io/IoBridge.h"
#include "libcore/io/Libcore.h"

using como::net::E_CONNECT_EXCEPTION;
using como::io::channels::IID_ISelectableChannel;
using libcore::io::IoBridge;
using libcore::io::Libcore;
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::net::IInetAddress;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(SocketChannel, SyncObject, ISocketChannel, ISelectableChannel);
COMO_OBJECT_IMPL(CSocketChannel);

ECode SocketChannel::Constructor()
{
    // java's SocketChannel.open() makes a socket of the stream kind over the
    // internet protocol; the place it stands is the system's business.
    IFileDescriptor* fd = nullptr;
    ECode ec = IoBridge::Socket(AF_INET, SOCK_STREAM, 0, &fd);
    if (FAILED(ec) || nullptr == fd) {
        return E_IO_EXCEPTION;
    }
    mFd = fd;
    fd->Release();
    mOpen = true;
    mConnected = false;
    return NOERROR;
}

ECode SocketChannel::Adopt(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Boolean connected)
{
    if (nullptr == fd) {
        return E_NULL_POINTER_EXCEPTION;
    }
    mFd = fd;
    mOpen = true;
    mConnected = connected;
    return NOERROR;
}

ECode SocketChannel::CheckOpen()
{
    if (!mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode SocketChannel::CheckConnected()
{
    if (!mConnected) {
        // java's NotYetConnectedException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode SocketChannel::Connect(
    /* [in] */ IInetSocketAddress* address)
{
    FAIL_RETURN(CheckOpen());
    if (nullptr == address) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (mConnected) {
        // java's AlreadyConnectedException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    AutoPtr<IInetAddress> where;
    FAIL_RETURN(address->GetAddress(where));
    if (nullptr == where) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer port = 0;
    FAIL_RETURN(address->GetPort(port));
    FAIL_RETURN(IoBridge::Connect(mFd, where.Get(), port));
    mConnected = true;
    return NOERROR;
}

ECode SocketChannel::Connect(
    /* [in] */ IInetSocketAddress* address,
    /* [out] */ Boolean& connected)
{
    connected = false;
    FAIL_RETURN(CheckOpen());
    if (nullptr == address) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (mConnected || mPending) {
        // java's AlreadyConnectedException, and the same answer for a
        // connection that is still being made.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    AutoPtr<IInetAddress> where;
    FAIL_RETURN(address->GetAddress(where));
    if (nullptr == where) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer port = 0;
    FAIL_RETURN(address->GetPort(port));
    ECode ec = Libcore::GetOs()->Connect(mFd, where.Get(), port);
    if (SUCCEEDED(ec)) {
        mConnected = true;
        connected = true;
        return NOERROR;
    }
    if (!mBlocking && GET_LIBC_ECODE_ERRNO(ec) == EINPROGRESS) {
        // What a system says of a connection it has begun but not made: java
        // answers false here and leaves the rest to finishConnect.
        mPending = true;
        connected = false;
        return NOERROR;
    }
    return E_CONNECT_EXCEPTION;
}

ECode SocketChannel::FinishConnect(
    /* [out] */ Boolean& done)
{
    done = false;
    FAIL_RETURN(CheckOpen());
    if (!mPending) {
        // java's NoConnectionPendingException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    // What became of a connection being made is what the socket says of what
    // went wrong at it: nothing gone wrong is a connection made.
    Integer wrong = 0;
    FAIL_RETURN(Libcore::GetOs()->GetsockoptInt(mFd, SOL_SOCKET, SO_ERROR, &wrong));
    if (0 == wrong) {
        mPending = false;
        mConnected = true;
        done = true;
        return NOERROR;
    }
    if (EINPROGRESS == wrong || EALREADY == wrong) {
        // Still being made: java answers false and is asked again later.
        done = false;
        return NOERROR;
    }
    mPending = false;
    return E_CONNECT_EXCEPTION;
}

ECode SocketChannel::IsConnectionPending(
    /* [out] */ Boolean& pending)
{
    pending = mOpen && mPending;
    return NOERROR;
}

ECode SocketChannel::IsConnected(
    /* [out] */ Boolean& connected)
{
    connected = mOpen && mConnected;
    return NOERROR;
}

ECode SocketChannel::GetLocalSocketAddress(
    /* [out] */ AutoPtr<IInetSocketAddress>& address)
{
    address = nullptr;
    FAIL_RETURN(CheckOpen());
    /**
     * A channel that has neither been connected nor has a connection on its way
     * has no local address to answer: java answers null there, and the socket
     * this one stands behind is not bound until one of the two happened (the
     * address the system would give for it now is 0.0.0.0:0, which is a place
     * nobody asked to be at).
     */
    if (!mConnected && !mPending) {
        return NOERROR;
    }
    IInetSocketAddress* local = nullptr;
    FAIL_RETURN(IoBridge::GetLocalInetSocketAddress(mFd, &local));
    address = local;
    if (local != nullptr) {
        local->Release();
    }
    return NOERROR;
}

ECode SocketChannel::Read(
    /* [in] */ const Array<IByteBuffer*>& dsts,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ Integer& bytesRead)
{
    bytesRead = 0;
    /**
     * The window is asked of what is left rather than of a sum: a place and a
     * number of buffers that are each within an Integer can add up to one that
     * is not, and the sum of the two widest there are comes out negative -
     * which answers that a run that is not in the array is inside it, and the
     * run is then taken as one that reached the end and read nothing, so an
     * out of range question is answered as though nothing was asked. An array
     * of buffers that is not there is refused as well, which java does before
     * it looks at the place at all.
     */
    if (dsts.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer total = (Integer)dsts.GetLength();
    if ((offset < 0) || (offset > total) || (length < 0) || (length > total - offset)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer end = offset + length;
    // One buffer after another: what comes in fills the first before the
    // second is touched, and a read that answers nothing at all ends the run
    // (java's scattering read answers the same way). The system's own gather
    // read takes only the direct buffers, and what a caller hands over need
    // not be one.
    for (Integer i = offset; i < end; i++) {
        IByteBuffer* one = dsts[i];
        if (nullptr == one) {
            return E_NULL_POINTER_EXCEPTION;
        }
        Integer got = 0;
        ECode ec = Read(one, got);
        if (FAILED(ec)) {
            return ec;
        }
        if (got <= 0) {
            if (0 == bytesRead) {
                bytesRead = got;
            }
            return NOERROR;
        }
        bytesRead += got;
    }
    return NOERROR;
}

ECode SocketChannel::Write(
    /* [in] */ const Array<IByteBuffer*>& srcs,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ Integer& bytesWritten)
{
    bytesWritten = 0;
    // Asked the same way as the scattering read above, for the same reason.
    if (srcs.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer total = (Integer)srcs.GetLength();
    if ((offset < 0) || (offset > total) || (length < 0) || (length > total - offset)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer end = offset + length;
    for (Integer i = offset; i < end; i++) {
        IByteBuffer* one = srcs[i];
        if (nullptr == one) {
            return E_NULL_POINTER_EXCEPTION;
        }
        Integer sent = 0;
        ECode ec = Write(one, sent);
        if (FAILED(ec)) {
            return ec;
        }
        bytesWritten += sent;
        if (0 == sent) {
            return NOERROR;
        }
    }
    return NOERROR;
}

ECode SocketChannel::ShutdownInput()
{
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckConnected());
    if (mInputShut) {
        return NOERROR;
    }
    FAIL_RETURN(Libcore::GetOs()->Shutdown(mFd, SHUT_RD));
    mInputShut = true;
    return NOERROR;
}

ECode SocketChannel::ShutdownOutput()
{
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckConnected());
    if (mOutputShut) {
        return NOERROR;
    }
    FAIL_RETURN(Libcore::GetOs()->Shutdown(mFd, SHUT_WR));
    mOutputShut = true;
    return NOERROR;
}

ECode SocketChannel::GetTcpNoDelay(
    /* [out] */ Boolean& on)
{
    on = false;
    FAIL_RETURN(CheckOpen());
    Integer value = 0;
    FAIL_RETURN(Libcore::GetOs()->GetsockoptInt(mFd, IPPROTO_TCP, TCP_NODELAY, &value));
    on = (0 != value);
    return NOERROR;
}

ECode SocketChannel::SetTcpNoDelay(
    /* [in] */ Boolean on)
{
    FAIL_RETURN(CheckOpen());
    return Libcore::GetOs()->SetsockoptInt(mFd, IPPROTO_TCP, TCP_NODELAY, on ? 1 : 0);
}

ECode SocketChannel::GetKeepAlive(
    /* [out] */ Boolean& on)
{
    on = false;
    FAIL_RETURN(CheckOpen());
    Integer value = 0;
    FAIL_RETURN(Libcore::GetOs()->GetsockoptInt(mFd, SOL_SOCKET, SO_KEEPALIVE, &value));
    on = (0 != value);
    return NOERROR;
}

ECode SocketChannel::SetKeepAlive(
    /* [in] */ Boolean on)
{
    FAIL_RETURN(CheckOpen());
    return Libcore::GetOs()->SetsockoptInt(mFd, SOL_SOCKET, SO_KEEPALIVE, on ? 1 : 0);
}

ECode SocketChannel::GetReceiveBufferSize(
    /* [out] */ Integer& size)
{
    size = 0;
    FAIL_RETURN(CheckOpen());
    return Libcore::GetOs()->GetsockoptInt(mFd, SOL_SOCKET, SO_RCVBUF, &size);
}

ECode SocketChannel::SetReceiveBufferSize(
    /* [in] */ Integer size)
{
    FAIL_RETURN(CheckOpen());
    if (size <= 0) {
        // java answers IllegalArgumentException for a size of nothing.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return Libcore::GetOs()->SetsockoptInt(mFd, SOL_SOCKET, SO_RCVBUF, size);
}

ECode SocketChannel::GetSendBufferSize(
    /* [out] */ Integer& size)
{
    size = 0;
    FAIL_RETURN(CheckOpen());
    return Libcore::GetOs()->GetsockoptInt(mFd, SOL_SOCKET, SO_SNDBUF, &size);
}

ECode SocketChannel::SetSendBufferSize(
    /* [in] */ Integer size)
{
    FAIL_RETURN(CheckOpen());
    if (size <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return Libcore::GetOs()->SetsockoptInt(mFd, SOL_SOCKET, SO_SNDBUF, size);
}

ECode SocketChannel::Read(
    /* [in] */ IByteBuffer* dst,
    /* [out] */ Integer& bytesRead)
{
    bytesRead = 0;
    // What is not there is refused first, then the state: java's read asks
    // for the buffer before it asks whether the socket may be read from.
    if (nullptr == dst) {
        return E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckConnected());
    if (mInputShut) {
        // Nothing more is coming to us: java answers -1 for a socket whose
        // input has been shut down.
        bytesRead = -1;
        return NOERROR;
    }
    Integer room = 0;
    FAIL_RETURN(IBuffer::Probe(dst)->Remaining(room));
    if (0 == room) {
        return NOERROR;
    }
    Array<Byte> run(room);
    Integer got = 0;
    FAIL_RETURN(IoBridge::Read(mFd, run, 0, room, &got));
    if (got <= 0) {
        // What the bridge answers as -1 is the other end having let go, which
        // is what java's read answers as -1 as well.
        bytesRead = got;
        return NOERROR;
    }
    FAIL_RETURN(dst->Put(run, 0, got));
    bytesRead = got;
    return NOERROR;
}

ECode SocketChannel::Write(
    /* [in] */ IByteBuffer* src,
    /* [out] */ Integer& bytesWritten)
{
    bytesWritten = 0;
    if (nullptr == src) {
        return E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckConnected());
    if (mOutputShut) {
        // A socket whose output has been shut down takes no more writes, which
        // is what java answers a closed channel for.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    Integer left = 0;
    FAIL_RETURN(IBuffer::Probe(src)->Remaining(left));
    if (0 == left) {
        return NOERROR;
    }
    Array<Byte> run(left);
    FAIL_RETURN(src->Get(run));
    if (mBlocking) {
        // The bridge waits until the whole run has gone over, which is what a
        // channel that blocks answers.
        FAIL_RETURN(IoBridge::Write(mFd, run, 0, left));
        bytesWritten = left;
        return NOERROR;
    }
    // One try only: a channel that does not wait answers what went over, and
    // 0 when the socket could take nothing - which is what java answers too.
    Integer went = 0;
    ECode ec = Libcore::GetOs()->Write(mFd, run, 0, left, &went);
    if (FAILED(ec)) {
        if (GET_LIBC_ECODE_ERRNO(ec) == EAGAIN) {
            bytesWritten = 0;
            return NOERROR;
        }
        return E_IO_EXCEPTION;
    }
    bytesWritten = (went > 0) ? went : 0;
    return NOERROR;
}

ECode SocketChannel::SetWaiting(
    /* [in] */ Boolean block)
{
    Integer number = -1;
    if (mFd != nullptr) {
        mFd->GetInt(number);
    }
    if (number < 0) {
        return NOERROR;
    }
    // The descriptor itself is told: what a system call answers when nothing
    // is there yet is the system's own answer, not one this tree can invent.
    Integer flags = fcntl(number, F_GETFL);
    if (flags < 0) {
        return E_IO_EXCEPTION;
    }
    Integer wanted = block ? (flags & ~O_NONBLOCK) : (flags | O_NONBLOCK);
    if (wanted != flags && fcntl(number, F_SETFL, wanted) < 0) {
        return E_IO_EXCEPTION;
    }
    mBlocking = block;
    return NOERROR;
}

ECode SocketChannel::ConfigureBlocking(
    /* [in] */ Boolean block)
{
    FAIL_RETURN(CheckOpen());
    if (mBlocking == block) {
        return NOERROR;
    }
    return SetWaiting(block);
}

ECode SocketChannel::IsBlocking(
    /* [out] */ Boolean& blocking)
{
    // java answers this whether the channel is open or not.
    blocking = mBlocking;
    return NOERROR;
}

ECode SocketChannel::ValidOps(
    /* [out] */ Integer& ops)
{
    // what a socket of the stream kind is watched for: read, write, connect.
    ops = 13;
    return NOERROR;
}

ECode SocketChannel::GetFileDescriptor(
    /* [out] */ AutoPtr<IFileDescriptor>& fd)
{
    // The descriptor itself, which is what a multiplexer watches; a channel
    // that stands nowhere answers nothing rather than a descriptor of its own.
    fd = mFd;
    return NOERROR;
}

ECode SocketChannel::Close()
{
    if (!mOpen) {
        return NOERROR;
    }
    mOpen = false;
    mConnected = false;
    Integer number = -1;
    if (mFd != nullptr && SUCCEEDED(mFd->GetInt(number)) && number >= 0) {
        close(number);
    }
    mFd = nullptr;
    return NOERROR;
}

ECode SocketChannel::IsOpen(
    /* [out] */ Boolean& open)
{
    open = mOpen;
    return NOERROR;
}

}  // namespace io
}  // namespace como
