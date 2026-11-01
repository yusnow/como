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
#include <sys/socket.h>
#include <unistd.h>

using libcore::io::Libcore;
using libcore::io::IoBridge;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::SocketChannel;
using como::io::IByteBuffer;
using como::net::IInetAddress;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(ServerSocketChannel, SyncObject, IServerSocketChannel);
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
