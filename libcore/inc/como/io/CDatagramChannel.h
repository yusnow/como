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

#ifndef COMO_IO_CDATAGRAMCHANNEL_H_
#define COMO_IO_CDATAGRAMCHANNEL_H_

#include "como/core/SyncObject.h"
#include "como.io.channels.ISelectableChannel.h"
#include "como.io.channels.IDatagramChannel.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include "como.net.IInetSocketAddress.h"
#include "_como_io_CDatagramChannel.h"

namespace como {
namespace io {

using como::core::SyncObject;
using como::io::channels::ISelectableChannel;
using como::io::channels::IDatagramChannel;
using como::io::channels::IID_IDatagramChannel;
using como::net::IInetSocketAddress;

/**
 * A channel over a socket of the datagram kind, the counterpart of java's
 * DatagramChannel, see libcore/luni java/nio/channels/DatagramChannel.java:
 * what goes over it goes one datagram at a time, each with the place it is
 * going to or came from, and a datagram that does not fit is cut down rather
 * than refused.
 */
class COM_PUBLIC DatagramChannel
    : public SyncObject
    , public IDatagramChannel
    , public ISelectableChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Bind(
        /* [in] */ IInetSocketAddress* address) override;

    ECode Connect(
        /* [in] */ IInetSocketAddress* address) override;

    ECode IsConnected(
        /* [out] */ Boolean& connected) override;

    ECode Send(
        /* [in] */ IByteBuffer* src,
        /* [in] */ IInetSocketAddress* target,
        /* [out] */ Integer& sent) override;

    ECode Receive(
        /* [in] */ IByteBuffer* dst,
        /* [out] */ AutoPtr<IInetSocketAddress>& from,
        /* [out] */ Integer& received) override;

    ECode GetLocalSocketAddress(
        /* [out] */ AutoPtr<IInetSocketAddress>& address) override;

    ECode Close() override;

    ECode ConfigureBlocking(
        /* [in] */ Boolean block) override;

    ECode IsBlocking(
        /* [out] */ Boolean& blocking) override;

    ECode ValidOps(
        /* [out] */ Integer& ops) override;

    ECode IsOpen(
        /* [out] */ Boolean& open) override;

private:
    ECode CheckOpen();

    AutoPtr<IFileDescriptor> mFd;
    Boolean mOpen = true;
    Boolean mBlocking = true;

    /** Tells the descriptor whether to wait. */
    ECode SetWaiting(
        /* [in] */ Boolean block);
    Boolean mBound = false;
    Boolean mConnected = false;
};

Coclass(CDatagramChannel), public DatagramChannel {
public:
    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CDATAGRAMCHANNEL_H_
