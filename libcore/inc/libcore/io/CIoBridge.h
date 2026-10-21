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

#ifndef LIBCORE_IO_CIOBRIDGE_H_
#define LIBCORE_IO_CIOBRIDGE_H_

#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include "como.net.IDatagramPacket.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
#include "libcore.io.IIoBridge.h"
#include "_libcore_io_CIoBridge.h"
#include <comoobj.h>

using como::io::IByteBuffer;
using como::io::IFileDescriptor;
using como::net::IDatagramPacket;
using como::net::IInetAddress;
using como::net::IInetSocketAddress;

namespace libcore {
namespace io {

Coclass(CIoBridge), public Object, public IIoBridge {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Available(
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ Integer* number) override;

    ECode Bind(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* address,
        /* [in] */ Integer port) override;

    ECode Connect(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port) override;

    ECode Connect(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [in] */ Integer timeoutMs) override;

    ECode CloseAndSignalBlockedThreads(
        /* [in] */ IFileDescriptor* fd) override;

    ECode IsConnected(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [in] */ Integer timeoutMs,
        /* [in] */ Integer remainingTimeoutMs,
        /* [out] */ Boolean& connected) override;

    ECode GetLocalInetSocketAddress(
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ IInetSocketAddress** socket) override;

    ECode GetSocketOption(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Integer option,
        /* [out] */ IInterface** socket) override;

    ECode Open(
        /* [in] */ const String& path,
        /* [in] */ Integer flags,
        /* [out] */ IFileDescriptor** fd) override;

    ECode Poll(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Integer events,
        /* [in] */ Integer timeout) override;

    ECode Read(
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount,
        /* [out] */ Integer* number) override;

    ECode Recvfrom(
        /* [in] */ Boolean isRead,
        /* [in] */ IFileDescriptor* fd,
        /* [out] */ Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount,
        /* [in] */ Integer flags,
        /* [in] */ IDatagramPacket* packet,
        /* [in] */ Boolean isConnected,
        /* [out] */ Integer* number) override;

    ECode Recvfrom(
        /* [in] */ Boolean isRead,
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IByteBuffer* buffer,
        /* [in] */ Integer flags,
        /* [in] */ IDatagramPacket* packet,
        /* [in] */ Boolean isConnected,
        /* [out] */ Integer* number) override;

    ECode Sendto(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount,
        /* [in] */ Integer flags,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [out] */ Integer* number) override;

    ECode Sendto(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ IByteBuffer* buffer,
        /* [in] */ Integer flags,
        /* [in] */ IInetAddress* inetAddress,
        /* [in] */ Integer port,
        /* [out] */ Integer* number) override;

    ECode SetSocketOption(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Integer option,
        /* [in] */ IInterface* value) override;

    ECode Socket(
        /* [in] */ Integer domain,
        /* [in] */ Integer type,
        /* [in] */ Integer protocol,
        /* [out] */ IFileDescriptor** fd) override;

    ECode Write(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer byteOffset,
        /* [in] */ Integer byteCount) override;
};

}  // namespace io
}  // namespace libcore

#endif  // LIBCORE_IO_CIOBRIDGE_H_
