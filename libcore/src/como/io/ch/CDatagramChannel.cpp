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

#include "como/io/CDatagramChannel.h"
#include "como.io.IBuffer.h"
#include "como/core/CoreUtils.h"
#include "como.io.channels.ISocketChannel.h"
#include "como/net/CInetSocketAddress.h"
#include "como.net.IDatagramPacket.h"
#include "como.net.IInetAddress.h"
#include "libcore/io/IoBridge.h"
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

using como::io::channels::IID_ISelectableChannel;
using libcore::io::IoBridge;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::net::E_SOCKET_TIMEOUT_EXCEPTION;
using como::net::CInetSocketAddress;
using como::net::IID_IDatagramPacket;
using como::net::IID_IInetSocketAddress;
using como::net::IDatagramPacket;
using como::net::IInetAddress;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(DatagramChannel, SyncObject, IDatagramChannel, ISelectableChannel);
COMO_OBJECT_IMPL(CDatagramChannel);

/**
 * What the bridge hands a datagram back in: the place it came from. It is a
 * working of this file's own rather than something a caller makes - java's
 * receive answers a SocketAddress, not a packet, so nothing else ever sees it.
 */
class APacket
    : public SyncObject
    , public IDatagramPacket
{
public:
    COMO_INTERFACE_DECL();

    ECode GetAddress(
        /* [out] */ IInetAddress** address) override
    {
        if (nullptr == address) {
            return E_NULL_POINTER_EXCEPTION;
        }
        *address = mAddress;
        if (nullptr != *address) {
            (*address)->AddRef();
        }
        return NOERROR;
    }

    ECode SetAddress(
        /* [in] */ IInetAddress* address) override
    {
        mAddress = address;
        return NOERROR;
    }

    ECode GetPort(
        /* [out] */ Integer* port) override
    {
        if (nullptr == port) {
            return E_NULL_POINTER_EXCEPTION;
        }
        *port = mPort;
        return NOERROR;
    }

    ECode SetPort(
        /* [in] */ Integer port) override
    {
        mPort = port;
        return NOERROR;
    }

    ECode SetReceivedLength(
        /* [in] */ Integer length) override
    {
        mReceivedLength = length;
        return NOERROR;
    }

    Integer GetReceivedLength()
    {
        return mReceivedLength;
    }

private:
    AutoPtr<IInetAddress> mAddress;
    Integer mPort = 0;
    Integer mReceivedLength = 0;
};

COMO_INTERFACE_IMPL_1(APacket, SyncObject, IDatagramPacket);

ECode DatagramChannel::Constructor()
{
    IFileDescriptor* fd = nullptr;
    ECode ec = IoBridge::Socket(AF_INET, SOCK_DGRAM, 0, &fd);
    if (FAILED(ec) || nullptr == fd) {
        return E_IO_EXCEPTION;
    }
    mFd = fd;
    fd->Release();
    mOpen = true;
    mBound = false;
    mConnected = false;
    return NOERROR;
}

ECode DatagramChannel::CheckOpen()
{
    if (!mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode DatagramChannel::Bind(
    /* [in] */ IInetSocketAddress* address)
{
    FAIL_RETURN(CheckOpen());
    if (nullptr == address) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (mBound) {
        // java's AlreadyBoundException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    AutoPtr<IInetAddress> where;
    FAIL_RETURN(address->GetAddress(where));
    if (nullptr == where) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer port = 0;
    FAIL_RETURN(address->GetPort(port));
    FAIL_RETURN(IoBridge::Bind(mFd, where.Get(), port));
    mBound = true;
    return NOERROR;
}

ECode DatagramChannel::Connect(
    /* [in] */ IInetSocketAddress* address)
{
    FAIL_RETURN(CheckOpen());
    if (nullptr == address) {
        return E_NULL_POINTER_EXCEPTION;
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

ECode DatagramChannel::IsConnected(
    /* [out] */ Boolean& connected)
{
    connected = mOpen && mConnected;
    return NOERROR;
}

ECode DatagramChannel::Send(
    /* [in] */ IByteBuffer* src,
    /* [in] */ IInetSocketAddress* target,
    /* [out] */ Integer& sent)
{
    sent = 0;
    // What is not there is refused before the state is asked about, the way
    // java's send does it.
    if (nullptr == src || nullptr == target) {
        return E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckOpen());
    AutoPtr<IInetAddress> where;
    FAIL_RETURN(target->GetAddress(where));
    Integer port = 0;
    FAIL_RETURN(target->GetPort(port));
    if (nullptr == where || port <= 0) {
        // java's UnresolvedAddressException for a place that names nothing.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // What is sent goes through a row of bytes rather than straight out of the
    // buffer: the system's sendto wants the bytes where it can reach them, and
    // this tree's buffers are not all laid out that way (a heap buffer is not).
    // java's channel does the same - it copies a buffer it cannot hand over.
    Integer left = 0;
    FAIL_RETURN(IBuffer::Probe(src)->Remaining(left));
    if (0 == left) {
        // A datagram of nothing is still a datagram, and java sends it.
        Array<Byte> nothing(0);
        FAIL_RETURN(IoBridge::Sendto(mFd, nothing, 0, 0, 0, where.Get(), port, &sent));
        return NOERROR;
    }
    // Taking the bytes out of the buffer moves its place by itself, which is
    // what java's send leaves behind as well: a datagram goes whole or not at
    // all, so what was taken out is what went over.
    Array<Byte> run(left);
    FAIL_RETURN(src->Get(run));
    ECode ec = IoBridge::Sendto(mFd, run, 0, left, 0, where.Get(), port, &sent);
    if (FAILED(ec)) {
        if (!mBlocking && E_SOCKET_TIMEOUT_EXCEPTION == ec) {
            // The bridge names a send that found no room after a wait; a
            // channel that does not wait answers 0 rather than waiting, which
            // is what java answers as well.
            sent = 0;
            return NOERROR;
        }
        return ec;
    }
    return NOERROR;
}

ECode DatagramChannel::Receive(
    /* [in] */ IByteBuffer* dst,
    /* [out] */ AutoPtr<IInetSocketAddress>& from,
    /* [out] */ Integer& received)
{
    from = nullptr;
    received = 0;
    if (nullptr == dst) {
        return E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckOpen());
    Integer room = 0;
    FAIL_RETURN(IBuffer::Probe(dst)->Remaining(room));
    if (0 == room) {
        // java answers 0 and nobody for a buffer with no room, without
        // touching the socket at all.
        return NOERROR;
    }

    AutoPtr<APacket> packet = new APacket();
    Integer got = 0;
    // What comes in comes through a row of bytes, for the same reason what
    // goes out does: the system writes where it can reach, and a buffer of
    // this tree is not always laid out that way. What the row holds is put
    // into the buffer after the fact, and its place moves by that much.
    Array<Byte> run(room);
    // What goes wrong at a datagram socket is not the end of a run: there is
    // no end, and what a refused call means is answered by the bridge.
    ECode took = IoBridge::Recvfrom(false, mFd, run, 0, room, 0, packet.Get(), mConnected, &got);
    if (FAILED(took)) {
        if (!mBlocking && E_SOCKET_TIMEOUT_EXCEPTION == took) {
            // The bridge names a datagram socket with nothing to give after a
            // wait; a channel that does not wait answers nothing at once,
            // which is what java's receive answers with null.
            received = 0;
            from = nullptr;
            return NOERROR;
        }
        return took;
    }
    received = got;
    if (got <= 0) {
        // A datagram of nothing has no sender to name, which is what java
        // answers as well.
        return NOERROR;
    }
    Array<Byte> taken(got);
    for (Integer i = 0; i < got; i++) {
        taken[i] = run[i];
    }
    FAIL_RETURN(dst->Put(taken, 0, got));
    IInetAddress* where = nullptr;
    FAIL_RETURN(packet->GetAddress(&where));
    Integer port = 0;
    FAIL_RETURN(packet->GetPort(&port));
    AutoPtr<IInetSocketAddress> sender;
    ECode ec = CInetSocketAddress::New(where, port, IID_IInetSocketAddress,
                                       (IInterface**)&sender);
    if (nullptr != where) {
        // The packet's own hold on the address is let go of here; what the
        // place was made with is a hold of its own.
        where->Release();
    }
    if (FAILED(ec)) {
        return ec;
    }
    from = sender;
    return NOERROR;
}

ECode DatagramChannel::GetLocalSocketAddress(
    /* [out] */ AutoPtr<IInetSocketAddress>& address)
{
    address = nullptr;
    FAIL_RETURN(CheckOpen());
    if (!mBound) {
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

ECode DatagramChannel::SetWaiting(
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

ECode DatagramChannel::ConfigureBlocking(
    /* [in] */ Boolean block)
{
    FAIL_RETURN(CheckOpen());
    if (mBlocking == block) {
        return NOERROR;
    }
    return SetWaiting(block);
}

ECode DatagramChannel::IsBlocking(
    /* [out] */ Boolean& blocking)
{
    // java answers this whether the channel is open or not.
    blocking = mBlocking;
    return NOERROR;
}

ECode DatagramChannel::ValidOps(
    /* [out] */ Integer& ops)
{
    // what a datagram channel is watched for: read and write.
    ops = 5;
    return NOERROR;
}

ECode DatagramChannel::Close()
{
    if (!mOpen) {
        return NOERROR;
    }
    mOpen = false;
    mBound = false;
    mConnected = false;
    Integer number = -1;
    if (mFd != nullptr && SUCCEEDED(mFd->GetInt(number)) && number >= 0) {
        close(number);
    }
    mFd = nullptr;
    return NOERROR;
}

ECode DatagramChannel::IsOpen(
    /* [out] */ Boolean& open)
{
    open = mOpen;
    return NOERROR;
}

}  // namespace io
}  // namespace como
