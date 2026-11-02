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

#include "como/io/CServerSocketChannel.h"
#include "como/io/CSocketChannel.h"
#include "como.net.IInetAddress.h"
#include "libcore/io/Libcore.h"
#include "libcore/io/IoBridge.h"
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

using como::io::channels::IID_ISelectableChannel;
using libcore::io::Libcore;
using libcore::io::IoBridge;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::SocketChannel;
using como::io::IByteBuffer;
using como::net::IInetAddress;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(ServerSocketChannel, SyncObject, IServerSocketChannel, ISelectableChannel);
COMO_OBJECT_IMPL(CServerSocketChannel);

ECode ServerSocketChannel::Constructor()
{
    IFileDescriptor* fd = nullptr;
    ECode ec = IoBridge::Socket(AF_INET, SOCK_STREAM, 0, &fd);
    if (FAILED(ec) || nullptr == fd) {
        return E_IO_EXCEPTION;
    }
    mFd = fd;
    fd->Release();
    mOpen = true;
    mBound = false;
    return NOERROR;
}

ECode ServerSocketChannel::CheckOpen()
{
    if (!mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode ServerSocketChannel::Bind(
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
    // java's bind lets the socket wait as well: what is bound is bound to be
    // connected to.
    FAIL_RETURN(Libcore::GetOs()->Listen(mFd, 50));
    mBound = true;
    return NOERROR;
}

ECode ServerSocketChannel::Accept(
    /* [out] */ AutoPtr<ISocketChannel>& channel)
{
    channel = nullptr;
    FAIL_RETURN(CheckOpen());
    if (!mBound) {
        // java's NotYetBoundException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    IFileDescriptor* taken = nullptr;
    ECode ec = Libcore::GetOs()->Accept(mFd, nullptr, &taken);
    if (FAILED(ec)) {
        if (!mBlocking && GET_LIBC_ECODE_ERRNO(ec) == EAGAIN) {
            // Nothing to take and this channel does not wait: java answers a
            // channel that is not there rather than waiting for one.
            channel = nullptr;
            return NOERROR;
        }
        return E_IO_EXCEPTION;
    }
    if (nullptr == taken) {
        return E_IO_EXCEPTION;
    }
    AutoPtr<SocketChannel> made = new SocketChannel();
    ec = made->Adopt(taken, true);
    taken->Release();
    if (FAILED(ec)) {
        return ec;
    }
    channel = (ISocketChannel*)(SocketChannel*)made.Get();
    return NOERROR;
}

ECode ServerSocketChannel::GetLocalSocketAddress(
    /* [out] */ AutoPtr<IInetSocketAddress>& address)
{
    address = nullptr;
    FAIL_RETURN(CheckOpen());
    if (!mBound) {
        // A socket that stands nowhere answers nowhere, which is what java
        // answers with null for a channel that is not bound.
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

ECode ServerSocketChannel::SetWaiting(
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

ECode ServerSocketChannel::ConfigureBlocking(
    /* [in] */ Boolean block)
{
    FAIL_RETURN(CheckOpen());
    if (mBlocking == block) {
        return NOERROR;
    }
    return SetWaiting(block);
}

ECode ServerSocketChannel::IsBlocking(
    /* [out] */ Boolean& blocking)
{
    // java answers this whether the channel is open or not.
    blocking = mBlocking;
    return NOERROR;
}

ECode ServerSocketChannel::ValidOps(
    /* [out] */ Integer& ops)
{
    // what a socket that waits for connections is watched for: taking one.
    ops = 16;
    return NOERROR;
}

ECode ServerSocketChannel::GetFileDescriptor(
    /* [out] */ AutoPtr<IFileDescriptor>& fd)
{
    // The descriptor itself, which is what a multiplexer watches; a channel
    // that stands nowhere answers nothing rather than a descriptor of its own.
    fd = mFd;
    return NOERROR;
}

ECode ServerSocketChannel::Close()
{
    if (!mOpen) {
        return NOERROR;
    }
    mOpen = false;
    mBound = false;
    Integer number = -1;
    if (mFd != nullptr && SUCCEEDED(mFd->GetInt(number)) && number >= 0) {
        close(number);
    }
    mFd = nullptr;
    return NOERROR;
}

ECode ServerSocketChannel::IsOpen(
    /* [out] */ Boolean& open)
{
    open = mOpen;
    return NOERROR;
}

}  // namespace io
}  // namespace como
