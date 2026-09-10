//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#ifndef __LIBCORE_IO_IOBRIDGE_H__
#define __LIBCORE_IO_IOBRIDGE_H__

#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include "como.net.IDatagramPacket.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"

using como::io::IByteBuffer;
using como::io::IFileDescriptor;
using como::net::IDatagramPacket;
using como::net::IInetAddress;
using como::net::IInetSocketAddress;

namespace libcore {
namespace io {

class IoBridge
{
public:
    static ECode CloseAndSignalBlockedThreads(
        /* [in] */ IFileDescriptor* fd);

    static ECode Available(
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ Integer* number);

    static ECode Bind(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* address,
        /* [in] */ Integer port);

    static ECode Connect(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port);

    static ECode Connect(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [in] */ Integer timeoutMs);

    static ECode GetLocalInetSocketAddress(
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ IInetSocketAddress** socket);

    static ECode GetSocketOption(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Integer option,
        /* [out] */ IInterface** socket);

    static ECode IsConnected(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [in] */ Integer timeoutMs,
        /* [in] */ Integer remainingTimeoutMs,
        /* [out] */ Boolean* connected);

    static ECode Open(
        /* [in] */ const String& path,
        /* [in] */ Integer flags,
        /* [out] */ IFileDescriptor** fd);

    static ECode Poll(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Integer events,
        /* [in] */ Integer timeout);

    static ECode Read(
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount,
        /* [out] */ Integer* number);

    static ECode Recvfrom(
        /* [in] */ Boolean isRead,
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount,
        /* [in] */ Integer flags,
        /* [in] */ IDatagramPacket* packet,
        /* [in] */ Boolean isConnected,
        /* [out] */ Integer* number);

    static ECode Recvfrom(
        /* [in] */ Boolean isRead,
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IByteBuffer* buffer,
        /* [in] */ Integer flags,
        /* [in] */ IDatagramPacket* packet,
        /* [in] */ Boolean isConnected,
        /* [out] */ Integer* number);

    static ECode Sendto(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount,
        /* [in] */ Integer flags,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [out] */ Integer* number);

    static ECode Sendto(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IByteBuffer* buffer,
        /* [in] */ Integer flags,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [out] */ Integer* number);

    static ECode SetSocketOption(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Integer option,
        /* [in] */ IInterface* value);

    static ECode Socket(
        /* [in] */ Integer domain,
        /* [in] */ Integer type,
        /* [in] */ Integer protocol,
        /* [out] */ IFileDescriptor** fd);

    static ECode Write(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount);

private:
    IoBridge();
};

} // namespace io
} // namespace libcore

#endif // __LIBCORE_IO_IOBRIDGE_H__
