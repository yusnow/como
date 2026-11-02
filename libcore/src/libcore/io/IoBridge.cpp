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

#include "como/io/CFileDescriptor.h"
#include "como/core/CoreUtils.h"
#include "como/net/CInetSocketAddress.h"
#include "como/util/Arrays.h"
#include "jing/system/CStructGroupReq.h"
#include "jing/system/CStructGroupSourceReq.h"
#include "jing/system/CStructLinger.h"
#include "jing/system/CStructPollfd.h"
#include "jing/system/CStructTimeval.h"
#include "jing/system/OsConstants.h"
#include "jing.system.IStructStat.h"
#include "libcore.io.ISocketOptions.h"
#include "libcore/io/AsynchronousCloseMonitor.h"
#include "libcore/io/CIoBridge.h"
#include "libcore/io/IoBridge.h"
#include "libcore/io/IoUtils.h"
#include "libcore/io/Libcore.h"
#include "como.core.IBoolean.h"
#include "como.core.IInteger.h"
#include "como.io.IBuffer.h"
#include "como.net.ISocketAddress.h"
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>

using como::core::CoreUtils;
using como::core::IBoolean;
using como::core::IInteger;
using como::io::CFileDescriptor;
using como::io::E_FILE_NOT_FOUND_EXCEPTION;
using como::io::E_IO_EXCEPTION;
using como::io::IBuffer;
using como::io::IID_IFileDescriptor;
using como::net::CInetSocketAddress;
using como::net::E_BIND_EXCEPTION;
using como::net::E_CONNECT_EXCEPTION;
using como::net::E_NO_ROUTE_TO_HOST_EXCEPTION;
using como::net::E_PORT_UNREACHABLE_EXCEPTION;
using como::net::E_SOCKET_EXCEPTION;
using como::net::E_SOCKET_TIMEOUT_EXCEPTION;
using como::net::IID_IInetSocketAddress;
using como::net::ISocketAddress;
using como::util::Arrays;
using jing::system::CStructLinger;
using jing::system::CStructPollfd;
using jing::system::CStructTimeval;
using jing::system::IID_IStructLinger;
using jing::system::IID_IStructPollfd;
using jing::system::IID_IStructTimeval;
using jing::system::IStructGroupReq;
using jing::system::IStructGroupSourceReq;
using jing::system::IStructLinger;
using jing::system::IStructPollfd;
using jing::system::IStructStat;
using jing::system::IStructTimeval;
using jing::system::OsConstants;

namespace libcore {
namespace io {

//--------------------------------------------------------------------------
// Internal helpers
//--------------------------------------------------------------------------

/**
 * Monotonic clock in nanoseconds, used to implement connect() timeouts.
 */
static Long NanoTime()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (Long)ts.tv_sec * 1000000000LL + (Long)ts.tv_nsec;
}

/**
 * Tells whether the given ECode is one of the como::net socket exceptions,
 * as opposed to an errno based failure reported by the kernel. The como::net
 * exception namespace occupies the second byte of an ECode, see
 * cdl/como/net/Exceptions.cdl.
 */
static Boolean IsSocketException(
    /* [in] */ ECode ec)
{
    return ((ec >> 8) & 0xff) == 0x04;
}

/**
 * Takes back the descriptor a caller was about to be given: the descriptor is
 * closed, the reference that was to be handed over is let go of, and the caller
 * is left with nothing where a descriptor would have stood. A caller told that
 * an open failed has nothing to close, so nothing else is going to close it.
 */
static void TakeBackTheDescriptor(
    /* [in, out] */ IFileDescriptor** fd)
{
    if (nullptr == fd) {
        return;
    }
    IFileDescriptor* doomed = *fd;
    *fd = nullptr;
    if (nullptr == doomed) {
        return;
    }
    IoUtils::CloseQuietly(doomed);
    doomed->Release();
}

/**
 * Reports the sender address and the real datagram length back to the caller
 * when a datagram was received.
 */
static ECode PostRecvfrom(
    /* [in] */ Boolean isRead,
    /* [in] */ IDatagramPacket* packet,
    /* [in] */ IInetSocketAddress* srcAddress,
    /* [in] */ Integer byteCount,
    /* [out] */ Integer* number)
{
    if (isRead && byteCount == 0) {
        *number = -1;
        return NOERROR;
    }
    if (nullptr != packet && nullptr != srcAddress) {
        packet->SetReceivedLength(byteCount);

        // A sender that will not say where it is leaves that part of the packet
        // as it was, rather than being told a port no one named.
        Integer port = 0;
        FAIL_RETURN(srcAddress->GetPort(port));
        packet->SetPort(port);

        AutoPtr<IInetAddress> address;
        FAIL_RETURN(srcAddress->GetAddress(address));
        packet->SetAddress(address);
    }
    *number = byteCount;
    return NOERROR;
}

/**
 * Maps an errno based failure of recvfrom(2) onto the exception the reference
 * implementation would have thrown.
 */
static ECode MaybeThrowAfterRecvfrom(
    /* [in] */ Boolean isRead,
    /* [in] */ Boolean isConnected,
    /* [in] */ ECode cause,
    /* [out] */ Integer* number)
{
    Integer errnoValue = GET_LIBC_ECODE_ERRNO(cause);
    *number = -1;

    if (isRead) {
        if (errnoValue == EAGAIN) {
            *number = 0;
            return NOERROR;
        }
        return E_SOCKET_EXCEPTION;
    }

    if (isConnected && errnoValue == ECONNREFUSED) {
        return E_PORT_UNREACHABLE_EXCEPTION;
    }
    if (errnoValue == EAGAIN) {
        return E_SOCKET_TIMEOUT_EXCEPTION;
    }
    return E_SOCKET_EXCEPTION;
}

/**
 * Maps an errno based failure of sendto(2) onto the exception the reference
 * implementation would have thrown.
 */
static ECode MaybeThrowAfterSendto(
    /* [in] */ Boolean isDatagram,
    /* [in] */ ECode cause,
    /* [out] */ Integer* number)
{
    Integer errnoValue = GET_LIBC_ECODE_ERRNO(cause);
    *number = -1;

    if (isDatagram) {
        if (errnoValue == ECONNREFUSED) {
            return E_PORT_UNREACHABLE_EXCEPTION;
        }
    } else {
        if (errnoValue == EAGAIN) {
            // We were asked to write to a non-blocking socket, but were told
            // it would block, so report "no bytes written".
            *number = 0;
            return NOERROR;
        }
    }
    return E_SOCKET_EXCEPTION;
}

/**
 * Connects socket 'fd' to 'inetAddress' on 'port' and reports failures in a
 * way the callers can distinguish. On failure the returned ECode is either an
 * errno based ECode (see GET_LIBC_ECODE_ERRNO), one of the como::net socket
 * exceptions, or E_SOCKET_TIMEOUT_EXCEPTION.
 */
static ECode ConnectErrno(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [in] */ Integer timeoutMs)
{
    AutoPtr<IOs> os = Libcore::GetOs();

    // With no timeout, just call connect(2) directly.
    if (timeoutMs <= 0) {
        return os->Connect(fd, inetAddress, port);
    }

    // For connect with a timeout, we:
    //   1. set the socket to non-blocking,
    //   2. connect(2),
    //   3. loop using poll(2) to decide whether we're connected, whether we
    //      should keep waiting, or whether we've seen a permanent failure and
    //      should give up,
    //   4. set the socket back to blocking.

    // 1. set the socket to non-blocking.
    ECode ec = IoUtils::SetBlocking(fd, false);
    if (FAILED(ec)) {
        return ec;
    }

    // 2. call connect(2) non-blocking.
    Long finishTimeNanos = NanoTime() + (Long)timeoutMs * 1000000LL;
    ec = os->Connect(fd, inetAddress, port);
    if (SUCCEEDED(ec)) {
        // 4. set the socket back to blocking.
        FAIL_RETURN(IoUtils::SetBlocking(fd, true));
        return NOERROR;                  // We connected immediately.
    }
    if (GET_LIBC_ECODE_ERRNO(ec) != EINPROGRESS) {
        return ec;
    }
    // EINPROGRESS means we should keep trying...

    // 3. loop using poll(2).
    while (true) {
        Integer remainingTimeoutMs = (Integer)((finishTimeNanos - NanoTime()) / 1000000LL);
        if (remainingTimeoutMs <= 0) {
            return E_SOCKET_TIMEOUT_EXCEPTION;
        }
        Boolean connected = false;
        ec =
            IoBridge::IsConnected(fd, inetAddress, port, timeoutMs, remainingTimeoutMs, &connected);
        if (FAILED(ec)) {
            return ec;
        }
        if (connected) {
            break;
        }
    }
    // 4. set the socket back to blocking.
    FAIL_RETURN(IoUtils::SetBlocking(fd, true));
    return NOERROR;
}

/**
 * Unboxes an IBoolean, tolerating a value which is not boxed at all.
 */
static Boolean BooleanValueOf(
    /* [in] */ IInterface* value)
{
    IBoolean* boxed = IBoolean::Probe(value);
    return (nullptr != boxed) && CoreUtils::Unbox(boxed);
}

/**
 * Unboxes an IInteger, tolerating a value which is not boxed at all.
 */
static Integer IntegerValueOf(
    /* [in] */ IInterface* value)
{
    IInteger* boxed = IInteger::Probe(value);
    return (nullptr != boxed) ? CoreUtils::Unbox(boxed) : 0;
}

/**
 * Tells whether the given address is an IPv4 one. java.net uses this to pick
 * the protocol level of the multicast options.
 */
static Boolean IsInet4Address(
    /* [in] */ IInetAddress* address)
{
    if (nullptr == address) {
        return false;
    }
    Integer family = 0;
    address->GetFamily(family);
    return family == AF_INET;
}

/**
 * Maps a java.net multicast option onto the matching setsockopt(2) operation.
 */
static Integer GetGroupSourceReqOp(
    /* [in] */ Integer javaValue)
{
    switch (javaValue) {
        case ISocketOptions::JAVA_MCAST_JOIN_SOURCE_GROUP_:
            return MCAST_JOIN_SOURCE_GROUP;
        case ISocketOptions::JAVA_MCAST_LEAVE_SOURCE_GROUP_:
            return MCAST_LEAVE_SOURCE_GROUP;
        case ISocketOptions::JAVA_MCAST_BLOCK_SOURCE_:
            return MCAST_BLOCK_SOURCE;
        case ISocketOptions::JAVA_MCAST_UNBLOCK_SOURCE_:
            return MCAST_UNBLOCK_SOURCE;
        default:
            return 0;
    }
}

//--------------------------------------------------------------------------
// Public API
//--------------------------------------------------------------------------

ECode IoBridge::CloseAndSignalBlockedThreads(
    /* [in] */ IFileDescriptor* fd)
{
    if (nullptr == fd) {
        return NOERROR;
    }
    Boolean valid = false;
    FAIL_RETURN(fd->Valid(valid));
    if (!valid) {
        return NOERROR;
    }

    Integer intFd = -1;
    FAIL_RETURN(fd->GetInt(intFd));
    // The descriptor is cleared before close(2) is asked to close it, so that a
    // failing close(2) does not leave a number behind for a second close to
    // close again.
    FAIL_RETURN(fd->SetInt(-1));

    AutoPtr<IFileDescriptor> oldFd;
    ECode ec = CFileDescriptor::New(intFd, IID_IFileDescriptor, (IInterface**)&oldFd);
    if (FAILED(ec)) {
        return E_IO_EXCEPTION;
    }

    AsynchronousCloseMonitor::SignalBlockedThreads(intFd);
    ec = Libcore::GetOs()->Close(oldFd);
    // There's nothing we can usefully do if close(2) fails.
    return SUCCEEDED(ec) ? NOERROR : ec;
}

ECode IoBridge::Available(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    Integer available = 0;
    Integer result;
    ECode ec = Libcore::GetOs()->IoctlInt(fd, FIONREAD, &available, &result);
    if (FAILED(ec)) {
        if (GET_LIBC_ECODE_ERRNO(ec) == ENOTTY) {
            // The fd is unwilling to opine about its read buffer.
            *number = 0;
            return NOERROR;
        }
        *number = -1;
        return E_IO_EXCEPTION;
    }

    if (available < 0) {
        // If the fd refers to a regular file, the result is the difference
        // between the file size and the file position. This may be negative if
        // the position is past the end of the file. If the fd refers to a
        // special file masquerading as a regular file, the result may be
        // negative because the special file may appear to have zero size and
        // yet a previous read call may have read some amount of data and
        // caused the file position to be advanced.
        available = 0;
    }
    *number = available;
    return NOERROR;
}

ECode IoBridge::Bind(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port)
{
    // NOTE: the reference implementation fixes up the scope-id of a link-local
    //       IPv6 address here (Inet6Address.getScopeId() plus
    //       NetworkInterface.getByInetAddress()). COMO has no NetworkInterface
    //       yet, so the address is passed through unchanged.
    ECode ec = Libcore::GetOs()->Bind(fd, address, port);
    if (FAILED(ec)) {
        Integer errnoValue = GET_LIBC_ECODE_ERRNO(ec);
        if (errnoValue == EADDRINUSE || errnoValue == EADDRNOTAVAIL || errnoValue == EPERM ||
            errnoValue == EACCES) {
            return E_BIND_EXCEPTION;
        }
        return E_SOCKET_EXCEPTION;
    }
    return NOERROR;
}

ECode IoBridge::Connect(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port)
{
    // A connect without a timeout can never time out.
    return Connect(fd, inetAddress, port, 0);
}

ECode IoBridge::Connect(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [in] */ Integer timeoutMs)
{
    ECode ec = ConnectErrno(fd, inetAddress, port, timeoutMs);
    if (SUCCEEDED(ec)) {
        return NOERROR;
    }

    if (IsSocketException(ec)) {
        // We don't want to doubly wrap these.
        return ec;
    }

    Integer errnoValue = GET_LIBC_ECODE_ERRNO(ec);
    if (errnoValue == EHOSTUNREACH) {
        return E_NO_ROUTE_TO_HOST_EXCEPTION;
    }
    if (errnoValue == EADDRNOTAVAIL) {
        return E_NO_ROUTE_TO_HOST_EXCEPTION;
    }
    return E_CONNECT_EXCEPTION;
}

ECode IoBridge::GetLocalInetSocketAddress(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ IInetSocketAddress** socket)
{
    VALIDATE_NOT_NULL(socket);
    *socket = nullptr;

    AutoPtr<ISocketAddress> localAddress;
    ECode ec = Libcore::GetOs()->Getsockname(fd, (ISocketAddress**)&localAddress);
    if (FAILED(ec) || nullptr == localAddress) {
        return E_SOCKET_EXCEPTION;
    }

    IInetSocketAddress* inetSocketAddress = IInetSocketAddress::Probe(localAddress);
    if (nullptr == inetSocketAddress) {
        return E_SOCKET_EXCEPTION;
    }

    AutoPtr<IInetAddress> address;
    FAIL_RETURN(inetSocketAddress->GetAddress(address));
    Integer port = 0;
    FAIL_RETURN(inetSocketAddress->GetPort(port));
    return CInetSocketAddress::New(address, port, IID_IInetSocketAddress, (IInterface**)socket);
}

ECode IoBridge::GetSocketOption(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer option,
    /* [out] */ IInterface** socket)
{
    VALIDATE_NOT_NULL(socket);
    *socket = nullptr;

    AutoPtr<IOs> os = Libcore::GetOs();
    ECode ec = NOERROR;
    Integer intValue = 0;
    Boolean isBoolean = false;

    switch (option) {
        case ISocketOptions::IP_MULTICAST_IF_:
        case ISocketOptions::IP_MULTICAST_IF2_:
            // Since setting this from java.net always sets IPv4 and IPv6 to the
            // same value, it doesn't matter which we return.
            ec = os->GetsockoptInt(fd, IPPROTO_IPV6, IPV6_MULTICAST_IF, &intValue);
            break;
        case ISocketOptions::IP_MULTICAST_LOOP_:
            // Since setting this from java.net always sets IPv4 and IPv6 to the
            // same value, it doesn't matter which we return.
            // NOTE: getsockopt's return value means "isEnabled", while java.net
            //       requires a value that means "isDisabled", so we NEGATE the
            //       system call value here.
            ec = os->GetsockoptInt(fd, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &intValue);
            intValue = (intValue == 0) ? 1 : 0;
            isBoolean = true;
            break;
        case ISocketOptions::JAVA_IP_MULTICAST_TTL_:
            ec = os->GetsockoptInt(fd, IPPROTO_IPV6, IPV6_MULTICAST_HOPS, &intValue);
            break;
        case ISocketOptions::JAVA_IP_TTL_:
            ec = os->GetsockoptInt(fd, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &intValue);
            break;
        case ISocketOptions::IP_TOS_:
            ec = os->GetsockoptInt(fd, IPPROTO_IPV6, IPV6_TCLASS, &intValue);
            break;
        case ISocketOptions::SO_BROADCAST_:
            ec = os->GetsockoptInt(fd, SOL_SOCKET, SO_BROADCAST, &intValue);
            isBoolean = true;
            break;
        case ISocketOptions::SO_KEEPALIVE_:
            ec = os->GetsockoptInt(fd, SOL_SOCKET, SO_KEEPALIVE, &intValue);
            isBoolean = true;
            break;
        case ISocketOptions::SO_LINGER_: {
            AutoPtr<IStructLinger> linger;
            ec = os->GetsockoptLinger(fd, SOL_SOCKET, SO_LINGER, &linger);
            if (FAILED(ec)) {
                break;
            }
            Boolean on = false;
            linger->IsOn(&on);
            if (on) {
                linger->GetLinger(&intValue);
            } else {
                // java.net reports a disabled linger as Boolean.FALSE rather
                // than as a linger time of zero.
                isBoolean = true;
            }
            break;
        }
        case ISocketOptions::SO_OOBINLINE_:
            ec = os->GetsockoptInt(fd, SOL_SOCKET, SO_OOBINLINE, &intValue);
            isBoolean = true;
            break;
        case ISocketOptions::SO_RCVBUF_:
            ec = os->GetsockoptInt(fd, SOL_SOCKET, SO_RCVBUF, &intValue);
            break;
        case ISocketOptions::SO_REUSEADDR_:
            ec = os->GetsockoptInt(fd, SOL_SOCKET, SO_REUSEADDR, &intValue);
            isBoolean = true;
            break;
        case ISocketOptions::SO_SNDBUF_:
            ec = os->GetsockoptInt(fd, SOL_SOCKET, SO_SNDBUF, &intValue);
            break;
        case ISocketOptions::SO_TIMEOUT_: {
            AutoPtr<IStructTimeval> timeval;
            ec = os->GetsockoptTimeval(fd, SOL_SOCKET, SO_RCVTIMEO, &timeval);
            if (FAILED(ec)) {
                break;
            }
            Long sec = 0;
            Long usec = 0;
            timeval->GetSec(&sec);
            timeval->GetUsec(&usec);
            intValue = (Integer)(sec * 1000 + usec / 1000);
            break;
        }
        case ISocketOptions::TCP_NODELAY_:
            ec = os->GetsockoptInt(fd, IPPROTO_TCP, TCP_NODELAY, &intValue);
            isBoolean = true;
            break;
        case ISocketOptions::SO_BINDADDR_: {
            AutoPtr<ISocketAddress> localAddress;
            ec = os->Getsockname(fd, (ISocketAddress**)&localAddress);
            if (FAILED(ec) || nullptr == localAddress) {
                return E_SOCKET_EXCEPTION;
            }
            IInetSocketAddress* inetSocketAddress = IInetSocketAddress::Probe(localAddress);
            if (nullptr == inetSocketAddress) {
                return E_SOCKET_EXCEPTION;
            }
            AutoPtr<IInetAddress> address;
            FAIL_RETURN(inetSocketAddress->GetAddress(address));
            *socket = (IInterface*)address.Get();
            REFCOUNT_ADD(*socket);
            return NOERROR;
        }
        default:
            // java.net throws "Unknown socket option: <option>" here.
            return E_SOCKET_EXCEPTION;
    }

    if (FAILED(ec)) {
        return E_SOCKET_EXCEPTION;
    }

    // The boxed value is held until the reference that is handed over has been
    // taken: a box that is let go of when the branch ends leaves nothing for the
    // reference to be taken of.
    AutoPtr<IBoolean> boxedBoolean;
    AutoPtr<IInteger> boxedInteger;
    if (isBoolean) {
        boxedBoolean = CoreUtils::Box(intValue != 0);
        *socket = (IInterface*)boxedBoolean.Get();
    } else {
        boxedInteger = CoreUtils::Box(intValue);
        *socket = (IInterface*)boxedInteger.Get();
    }
    REFCOUNT_ADD(*socket);
    return NOERROR;
}

ECode IoBridge::IsConnected(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [in] */ Integer timeoutMs,
    /* [in] */ Integer remainingTimeoutMs,
    /* [out] */ Boolean* connected)
{
    VALIDATE_NOT_NULL(connected);
    *connected = false;

    AutoPtr<IStructPollfd> pollFd;
    ECode ec = CStructPollfd::New(fd, (Short)POLLOUT, 0, IID_IStructPollfd, (IInterface**)&pollFd);
    if (FAILED(ec)) {
        return E_SOCKET_EXCEPTION;
    }
    Array<IStructPollfd*> pollFds(1);

    if (pollFds.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    // Set() takes the count of the slot it fills; a plain store would leave the
    // array letting go of a count it never took when it is destroyed.
    FAIL_RETURN(pollFds.Set(0, pollFd));

    Integer errnoValue = 0;
    Integer rc = 0;
    ec = Libcore::GetOs()->Poll(pollFds, remainingTimeoutMs, &rc);
    if (FAILED(ec)) {
        errnoValue = GET_LIBC_ECODE_ERRNO(ec);
    } else if (rc == 0) {
        return NOERROR;  // Timeout.
    } else {
        Integer connectError = 0;
        ec = Libcore::GetOs()->GetsockoptInt(fd, SOL_SOCKET, SO_ERROR, &connectError);
        if (FAILED(ec)) {
            errnoValue = GET_LIBC_ECODE_ERRNO(ec);
        } else if (connectError == 0) {
            *connected = true;
            return NOERROR;  // Success!
        } else {
            errnoValue = connectError;  // The connect(2) failed.
        }
    }

    Boolean valid = false;
    FAIL_RETURN(fd->Valid(valid));
    if (!valid) {
        return E_SOCKET_EXCEPTION;  // Socket closed.
    }

    if (errnoValue == ETIMEDOUT) {
        return E_SOCKET_TIMEOUT_EXCEPTION;
    }
    return E_CONNECT_EXCEPTION;
}

ECode IoBridge::Open(
    /* [in] */ const String& path,
    /* [in] */ Integer flags,
    /* [out] */ IFileDescriptor** fd)
{
    VALIDATE_NOT_NULL(fd);

    *fd = nullptr;
    Integer mode = ((flags & OsConstants::O_ACCMODE_) == OsConstants::O_RDONLY_) ? 0 : 0600;
    ECode ec = Libcore::GetOs()->Open(path, flags, mode, fd);
    // A path that names no bytes at all is answered with no descriptor rather
    // than with a failure, and java.io refuses it all the same: from here on
    // there is a descriptor to work with, or there is nothing to open.
    if (FAILED(ec) || nullptr == *fd) {
        return E_FILE_NOT_FOUND_EXCEPTION;
    }
    AutoPtr<IStructStat> stat;
    ec = Libcore::GetOs()->Fstat(*fd, &stat);
    if (FAILED(ec)) {
        TakeBackTheDescriptor(fd);
        return E_FILE_NOT_FOUND_EXCEPTION;
    }
    FAIL_RETURN(stat->GetMode(&mode));
    if (OsConstants::S_ISDIR(mode)) {
        // java.io refuses to open a directory even for reading, and the
        // descriptor that was opened to find that out is taken back here: the
        // caller is told that the open failed, so it holds nothing to close.
        TakeBackTheDescriptor(fd);
        return E_FILE_NOT_FOUND_EXCEPTION;
    }
    return NOERROR;
}

ECode IoBridge::Poll(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer events,
    /* [in] */ Integer timeout)
{
    AutoPtr<IStructPollfd> pollFd;
    ECode ec = CStructPollfd::New(fd, (Short)events, 0, IID_IStructPollfd, (IInterface**)&pollFd);
    if (FAILED(ec)) {
        return E_SOCKET_EXCEPTION;
    }
    Array<IStructPollfd*> pollFds(1);

    if (pollFds.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(pollFds.Set(0, pollFd));

    Integer ret = 0;
    ec = Libcore::GetOs()->Poll(pollFds, timeout, &ret);
    if (FAILED(ec)) {
        return E_SOCKET_EXCEPTION;
    }
    if (ret == 0) {
        return E_SOCKET_TIMEOUT_EXCEPTION;
    }
    return NOERROR;
}

ECode IoBridge::Read(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [out] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    FAIL_RETURN(Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount));
    if (byteCount == 0) {
        *number = 0;
        return NOERROR;
    }
    Integer readCount;
    ECode ec = Libcore::GetOs()->Read(fd, bytes, byteOffset, byteCount, &readCount);
    if (FAILED(ec)) {
        if (GET_LIBC_ECODE_ERRNO(ec) == EAGAIN) {
            // We return 0 rather than throw if we try to read from an empty
            // non-blocking pipe.
            *number = 0;
            return NOERROR;
        }
        return E_IO_EXCEPTION;
    }

    if (readCount == 0) {
        *number = -1;
        return NOERROR;
    }
    *number = readCount;
    return NOERROR;
}

ECode IoBridge::Recvfrom(
    /* [in] */ Boolean isRead,
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ IDatagramPacket* packet,
    /* [in] */ Boolean isConnected,
    /* [out] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    // The window is checked here as well as in the system call, so that a
    // window which is not over the body of bytes is refused as a window,
    // rather than being answered as a socket that failed.
    FAIL_RETURN(Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount));

    AutoPtr<IInetSocketAddress> srcAddress;
    if (nullptr != packet) {
        ECode ec =
            CInetSocketAddress::New(nullptr, 0, IID_IInetSocketAddress, (IInterface**)&srcAddress);
        if (FAILED(ec)) {
            *number = -1;
            return E_SOCKET_EXCEPTION;
        }
    }

    Integer result = 0;
    ECode ec =
        Libcore::GetOs()->Recvfrom(fd, bytes, byteOffset, byteCount, flags, srcAddress, &result);
    if (FAILED(ec)) {
        return MaybeThrowAfterRecvfrom(isRead, isConnected, ec, number);
    }
    return PostRecvfrom(isRead, packet, srcAddress, result, number);
}

ECode IoBridge::Recvfrom(
    /* [in] */ Boolean isRead,
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Integer flags,
    /* [in] */ IDatagramPacket* packet,
    /* [in] */ Boolean isConnected,
    /* [out] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    AutoPtr<IInetSocketAddress> srcAddress;
    if (nullptr != packet) {
        ECode ec =
            CInetSocketAddress::New(nullptr, 0, IID_IInetSocketAddress, (IInterface**)&srcAddress);
        if (FAILED(ec)) {
            *number = -1;
            return E_SOCKET_EXCEPTION;
        }
    }

    Integer result = 0;
    ECode ec = Libcore::GetOs()->Recvfrom(fd, buffer, flags, srcAddress, &result);
    if (FAILED(ec)) {
        return MaybeThrowAfterRecvfrom(isRead, isConnected, ec, number);
    }
    return PostRecvfrom(isRead, packet, srcAddress, result, number);
}

ECode IoBridge::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [out] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    Boolean isDatagram = (nullptr != inetAddress);
    if (!isDatagram && byteCount <= 0) {
        *number = 0;
        return NOERROR;
    }
    // The window is checked here as well as in the system call, so that a
    // window which is not over the body of bytes is refused as a window,
    // rather than being answered as a socket that failed.
    FAIL_RETURN(Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount));

    Integer result = 0;
    ECode ec = Libcore::GetOs()->Sendto(fd, bytes, byteOffset, byteCount, flags, inetAddress, port,
                                        &result);
    if (FAILED(ec)) {
        return MaybeThrowAfterSendto(isDatagram, ec, number);
    }
    *number = result;
    return NOERROR;
}

ECode IoBridge::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Integer flags,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [out] */ Integer* number)
{
    VALIDATE_NOT_NULL(number);

    Boolean isDatagram = (nullptr != inetAddress);
    if (!isDatagram) {
        Integer remaining = 0;
        AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
        if (nullptr != baseBuffer) {
            baseBuffer->Remaining(remaining);
        }
        if (remaining == 0) {
            *number = 0;
            return NOERROR;
        }
    }

    Integer result = 0;
    ECode ec = Libcore::GetOs()->Sendto(fd, buffer, flags, inetAddress, port, &result);
    if (FAILED(ec)) {
        return MaybeThrowAfterSendto(isDatagram, ec, number);
    }
    *number = result;
    return NOERROR;
}

ECode IoBridge::SetSocketOption(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer option,
    /* [in] */ IInterface* value)
{
    AutoPtr<IOs> os = Libcore::GetOs();
    ECode ec = NOERROR;

    switch (option) {
        case ISocketOptions::IP_MULTICAST_IF_:
        case ISocketOptions::IP_MULTICAST_IF2_:
            // NOTE: java.net resolves IP_MULTICAST_IF to a NetworkInterface and
            //       passes its index. COMO has no NetworkInterface yet, so the
            //       value is used directly as the interface index.
            // Although IPv6 was cleaned up to use int, IPv4 uses an ip_mreqn
            // containing an int.
            ec = os->SetsockoptIpMreqn(fd, IPPROTO_IP, IP_MULTICAST_IF, IntegerValueOf(value));
            if (SUCCEEDED(ec)) {
                ec = os->SetsockoptInt(fd, IPPROTO_IPV6, IPV6_MULTICAST_IF, IntegerValueOf(value));
            }
            break;
        case ISocketOptions::IP_MULTICAST_LOOP_: {
            // Although IPv6 was cleaned up to use int, IPv4 multicast loopback
            // uses a byte.
            // NOTE: setsockopt's argument value means "isEnabled", while
            //       java.net uses a value that means "isDisabled", so we NEGATE
            //       the system call value here.
            Integer enable = BooleanValueOf(value) ? 0 : 1;
            ec = os->SetsockoptByte(fd, IPPROTO_IP, IP_MULTICAST_LOOP, enable);
            if (SUCCEEDED(ec)) {
                ec = os->SetsockoptInt(fd, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, enable);
            }
            break;
        }
        case ISocketOptions::JAVA_IP_MULTICAST_TTL_:
            // Although IPv6 was cleaned up to use int, and IPv4 non-multicast
            // TTL uses int, IPv4 multicast TTL uses a byte.
            ec = os->SetsockoptByte(fd, IPPROTO_IP, IP_MULTICAST_TTL, IntegerValueOf(value));
            if (SUCCEEDED(ec)) {
                ec =
                    os->SetsockoptInt(fd, IPPROTO_IPV6, IPV6_MULTICAST_HOPS, IntegerValueOf(value));
            }
            break;
        case ISocketOptions::JAVA_IP_TTL_:
            ec = os->SetsockoptInt(fd, IPPROTO_IP, IP_TTL, IntegerValueOf(value));
            if (SUCCEEDED(ec)) {
                ec = os->SetsockoptInt(fd, IPPROTO_IPV6, IPV6_UNICAST_HOPS, IntegerValueOf(value));
            }
            break;
        case ISocketOptions::IP_TOS_:
            ec = os->SetsockoptInt(fd, IPPROTO_IP, IP_TOS, IntegerValueOf(value));
            if (SUCCEEDED(ec)) {
                ec = os->SetsockoptInt(fd, IPPROTO_IPV6, IPV6_TCLASS, IntegerValueOf(value));
            }
            break;
        case ISocketOptions::SO_BROADCAST_:
            ec = os->SetsockoptInt(fd, SOL_SOCKET, SO_BROADCAST, BooleanValueOf(value) ? 1 : 0);
            break;
        case ISocketOptions::SO_KEEPALIVE_:
            ec = os->SetsockoptInt(fd, SOL_SOCKET, SO_KEEPALIVE, BooleanValueOf(value) ? 1 : 0);
            break;
        case ISocketOptions::SO_LINGER_: {
            // java.net passes either a Boolean (meaning "no linger") or the
            // linger time in seconds.
            Boolean on = false;
            Integer seconds = 0;
            if (nullptr != IInteger::Probe(value)) {
                on = true;
                seconds = IntegerValueOf(value);
                if (seconds > 65535) {
                    seconds = 65535;
                }
            }
            AutoPtr<IStructLinger> linger;
            ec = CStructLinger::New(on ? 1 : 0, seconds, IID_IStructLinger, (IInterface**)&linger);
            if (SUCCEEDED(ec)) {
                ec = os->SetsockoptLinger(fd, SOL_SOCKET, SO_LINGER, linger);
            }
            break;
        }
        case ISocketOptions::SO_OOBINLINE_:
            ec = os->SetsockoptInt(fd, SOL_SOCKET, SO_OOBINLINE, BooleanValueOf(value) ? 1 : 0);
            break;
        case ISocketOptions::SO_RCVBUF_:
            ec = os->SetsockoptInt(fd, SOL_SOCKET, SO_RCVBUF, IntegerValueOf(value));
            break;
        case ISocketOptions::SO_REUSEADDR_:
            ec = os->SetsockoptInt(fd, SOL_SOCKET, SO_REUSEADDR, BooleanValueOf(value) ? 1 : 0);
            break;
        case ISocketOptions::SO_SNDBUF_:
            ec = os->SetsockoptInt(fd, SOL_SOCKET, SO_SNDBUF, IntegerValueOf(value));
            break;
        case ISocketOptions::SO_TIMEOUT_: {
            Integer millis = IntegerValueOf(value);
            Integer seconds = millis / 1000;
            Integer subSeconds = millis - seconds * 1000;
            if (subSeconds < 0) {
                // This cannot happen for positive inputs, but is technically
                // possible for negative inputs.
                seconds--;
                subSeconds += 1000;
            }
            AutoPtr<IStructTimeval> timeval;
            ec = CStructTimeval::New(seconds, (Long)subSeconds * 1000, IID_IStructTimeval,
                                     (IInterface**)&timeval);
            if (SUCCEEDED(ec)) {
                ec = os->SetsockoptTimeval(fd, SOL_SOCKET, SO_RCVTIMEO, timeval);
            }
            break;
        }
        case ISocketOptions::TCP_NODELAY_:
            ec = os->SetsockoptInt(fd, IPPROTO_TCP, TCP_NODELAY, BooleanValueOf(value) ? 1 : 0);
            break;
        case ISocketOptions::JAVA_MCAST_JOIN_GROUP_:
        case ISocketOptions::JAVA_MCAST_LEAVE_GROUP_: {
            IStructGroupReq* groupReq = IStructGroupReq::Probe(value);
            if (nullptr == groupReq) {
                return E_SOCKET_EXCEPTION;
            }
            AutoPtr<IInetAddress> group;
            groupReq->GetGrGroup(group);
            Integer level = IsInet4Address(group) ? IPPROTO_IP : IPPROTO_IPV6;
            Integer op = (option == ISocketOptions::JAVA_MCAST_JOIN_GROUP_) ? MCAST_JOIN_GROUP : MCAST_LEAVE_GROUP;
            ec = os->SetsockoptGroupReq(fd, level, op, groupReq);
            break;
        }
        case ISocketOptions::JAVA_MCAST_JOIN_SOURCE_GROUP_:
        case ISocketOptions::JAVA_MCAST_LEAVE_SOURCE_GROUP_:
        case ISocketOptions::JAVA_MCAST_BLOCK_SOURCE_:
        case ISocketOptions::JAVA_MCAST_UNBLOCK_SOURCE_: {
            IStructGroupSourceReq* groupSourceReq = IStructGroupSourceReq::Probe(value);
            if (nullptr == groupSourceReq) {
                return E_SOCKET_EXCEPTION;
            }
            AutoPtr<IInetAddress> group;
            groupSourceReq->GetGsrGroup(group);
            Integer level = IsInet4Address(group) ? IPPROTO_IP : IPPROTO_IPV6;
            Integer op = GetGroupSourceReqOp(option);
            ec = os->SetsockoptGroupSourceReq(fd, level, op, groupSourceReq);
            break;
        }
        default:
            // java.net throws "Unknown socket option: <option>" here.
            return E_SOCKET_EXCEPTION;
    }

    return SUCCEEDED(ec) ? NOERROR : E_SOCKET_EXCEPTION;
}

ECode IoBridge::Socket(
    /* [in] */ Integer domain,
    /* [in] */ Integer type,
    /* [in] */ Integer protocol,
    /* [out] */ IFileDescriptor** fd)
{
    VALIDATE_NOT_NULL(fd);

    ECode ec = Libcore::GetOs()->Socket(domain, type, protocol, fd);
    return SUCCEEDED(ec) ? ec : E_SOCKET_EXCEPTION;
}

ECode IoBridge::Write(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount)
{
    FAIL_RETURN(Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount));
    if (byteCount == 0) {
        return NOERROR;
    }
    while (byteCount > 0) {
        Integer bytesWritten = 0;
        ECode ec = Libcore::GetOs()->Write(fd, bytes, byteOffset, byteCount, &bytesWritten);
        if (FAILED(ec)) {
            return como::io::E_IO_EXCEPTION;
        }
        if (bytesWritten <= 0) {
            // java.io either writes every byte it was asked to or fails, so a
            // writing of nothing is a failure rather than one more turn of a
            // loop that would never come to an end.
            return como::io::E_IO_EXCEPTION;
        }

        byteCount -= bytesWritten;
        byteOffset += bytesWritten;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(CIoBridge, Object, IIoBridge);

COMO_OBJECT_IMPL(CIoBridge);

ECode CIoBridge::Available(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Integer* number)
{
    return IoBridge::Available(fd, number);
}

ECode CIoBridge::Bind(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port)
{
    return IoBridge::Bind(fd, address, port);
}

ECode CIoBridge::Connect(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port)
{
    return IoBridge::Connect(fd, inetAddress, port);
}

ECode CIoBridge::Connect(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [in] */ Integer timeoutMs)
{
    return IoBridge::Connect(fd, inetAddress, port, timeoutMs);
}

ECode CIoBridge::CloseAndSignalBlockedThreads(
    /* [in] */ IFileDescriptor* fd)
{
    return IoBridge::CloseAndSignalBlockedThreads(fd);
}

ECode CIoBridge::IsConnected(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [in] */ Integer timeoutMs,
    /* [in] */ Integer remainingTimeoutMs,
    /* [out] */ Boolean& connected)
{
    return IoBridge::IsConnected(fd, inetAddress, port, timeoutMs,
            remainingTimeoutMs, &connected);
}

ECode CIoBridge::GetLocalInetSocketAddress(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ IInetSocketAddress** socket)
{
    return IoBridge::GetLocalInetSocketAddress(fd, socket);
}

ECode CIoBridge::GetSocketOption(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer option,
    /* [out] */ IInterface** socket)
{
    return IoBridge::GetSocketOption(fd, option, socket);
}

ECode CIoBridge::Open(
    /* [in] */ const String& path,
    /* [in] */ Integer flags,
    /* [out] */ IFileDescriptor** fd)
{
    return IoBridge::Open(path, flags, fd);
}

ECode CIoBridge::Poll(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer events,
    /* [in] */ Integer timeout)
{
    return IoBridge::Poll(fd, events, timeout);
}

ECode CIoBridge::Read(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [out] */ Integer* number)
{
    return IoBridge::Read(fd, bytes, byteOffset, byteCount, number);
}

ECode CIoBridge::Recvfrom(
    /* [in] */ Boolean isRead,
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ IDatagramPacket* packet,
    /* [in] */ Boolean isConnected,
    /* [out] */ Integer* number)
{
    return IoBridge::Recvfrom(isRead, fd, bytes, byteOffset, byteCount, flags,
            packet, isConnected, number);
}

ECode CIoBridge::Recvfrom(
    /* [in] */ Boolean isRead,
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Integer flags,
    /* [in] */ IDatagramPacket* packet,
    /* [in] */ Boolean isConnected,
    /* [out] */ Integer* number)
{
    return IoBridge::Recvfrom(isRead, fd, buffer, flags, packet, isConnected,
            number);
}

ECode CIoBridge::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [out] */ Integer* number)
{
    return IoBridge::Sendto(fd, bytes, byteOffset, byteCount, flags,
            inetAddress, port, number);
}

ECode CIoBridge::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Integer flags,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [out] */ Integer* number)
{
    return IoBridge::Sendto(fd, buffer, flags, inetAddress, port, number);
}

ECode CIoBridge::SetSocketOption(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer option,
    /* [in] */ IInterface* value)
{
    return IoBridge::SetSocketOption(fd, option, value);
}

ECode CIoBridge::Socket(
    /* [in] */ Integer domain,
    /* [in] */ Integer type,
    /* [in] */ Integer protocol,
    /* [out] */ IFileDescriptor** fd)
{
    return IoBridge::Socket(domain, type, protocol, fd);
}

ECode CIoBridge::Write(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount)
{
    return IoBridge::Write(fd, bytes, byteOffset, byteCount);
}

}  // namespace io
}  // namespace libcore
