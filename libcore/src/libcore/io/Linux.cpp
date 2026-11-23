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

#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <ifaddrs.h>
#include <linux/rtnetlink.h>
#include <linux/sockios.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netpacket/packet.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/un.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <sys/xattr.h>
#include <termios.h>
#include <unistd.h>
#include <memory>
#include <vector>
#include "como/io/CFileDescriptor.h"
#include "como/net/CInetAddress.h"
#include "como.io.IBuffer.h"
#include "como.io.channels.IDirectBuffer.h"
#include "como/net/CInetSocketAddress.h"
#include "como/util/Arrays.h"
#include "libcore/io/AsynchronousCloseMonitor.h"
#include "libcore/io/Linux.h"
#include "jing/system/CStructCapUserData.h"
#include "jing/system/CStructCapUserHeader.h"
#include "jing/system/CStructFlock.h"
#include "jing/system/CStructGroupReq.h"
#include "jing/system/CStructGroupSourceReq.h"
#include "jing/system/CStructIfaddrs.h"
#include "jing/system/CStructLinger.h"
#include "jing/system/CStructPasswd.h"
#include "jing/system/CStructPollfd.h"
#include "jing/system/CStructStat.h"
#include "jing/system/CStructStatVfs.h"
#include "jing/system/CStructTimeval.h"
#include "jing/system/CStructUcred.h"
#include "jing/system/CStructUtsname.h"
#include <comolog.h>
#include <fcntl.h>
#include <linux/capability.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

using como::io::CFileDescriptor;
using como::io::E_INTERRUPTED_IO_EXCEPTION;
using como::io::IBuffer;
using como::io::IID_IFileDescriptor;
using como::io::channels::IDirectBuffer;
using como::net::CInetAddress;
using como::net::CInetSocketAddress;
using como::net::IID_IInetAddress;
using como::net::IID_ISocketAddress;
using jing::system::CStructCapUserData;
using jing::system::CStructIfaddrs;
using jing::system::CStructLinger;
using jing::system::CStructPasswd;
using jing::system::CStructStat;
using jing::system::CStructStatVfs;
using jing::system::CStructTimeval;
using jing::system::CStructUcred;
using jing::system::CStructUtsname;
using jing::system::E_ERRNO_EXCEPTION;
using jing::system::IID_IStructCapUserData;
using jing::system::IID_IStructIfaddrs;
using jing::system::IID_IStructLinger;
using jing::system::IID_IStructPasswd;
using jing::system::IID_IStructStat;
using jing::system::IID_IStructStatVfs;
using jing::system::IID_IStructTimeval;
using jing::system::IID_IStructUcred;
using jing::system::IID_IStructUtsname;

extern char** environ;

namespace libcore {
namespace io {

/**
 * Used to retry system calls that can be interrupted with a signal. Unlike TEMP_FAILURE_RETRY, this
 * also handles the case where AsynchronousCloseMonitor::signalBlockedThreads(fd) is used to signal
 * a close() or Thread.interrupt(). Other signals that result in an EINTR result are ignored and the
 * system call is retried.
 *
 * Returns the result of the system call though a Java exception will be pending if the result is
 * -1: an IOException if the file descriptor is already closed, a InterruptedIOException if signaled
 * via AsynchronousCloseMonitor, or ErrnoException for other failures.
 */
#define IO_FAILURE_RETRY(outEc, return_type, syscall_name, fdObj, ...)                            \
    ({                                                                                            \
        return_type _rc = -1;                                                                     \
        int _syscallErrno;                                                                        \
        do {                                                                                      \
            bool _wasSignaled;                                                                    \
            {                                                                                     \
                int _fd;                                                                          \
                fdObj->GetInt(_fd);                                                               \
                AsynchronousCloseMonitor _monitor(_fd);                                           \
                _rc = syscall_name(_fd, __VA_ARGS__);                                             \
                _syscallErrno = errno;                                                            \
                _wasSignaled = _monitor.WasSignaled();                                            \
            }                                                                                     \
            if (_wasSignaled) {                                                                   \
                Logger::E("Linux", #syscall_name " interrupted");                                 \
                *outEc = E_INTERRUPTED_IO_EXCEPTION;                                              \
                _rc = -1;                                                                         \
                break;                                                                            \
            }                                                                                     \
            if (_rc == -1 && _syscallErrno != EINTR) {                                            \
                /* TODO: with a format string we could show the arguments too, like strace(1). */ \
                *outEc = E_ERRNO_EXCEPTION | (errno & 0x000000ff);                                \
                break;                                                                            \
            }                                                                                     \
        } while (_rc == -1); /* && _syscallErrno == EINTR && !_wasSignaled */                     \
        if (_rc == -1) {                                                                          \
            /* If the syscall failed, re-set errno: throwing an exception might have modified     \
             * it.*/                                                                              \
            errno = _syscallErrno;                                                                \
            *outEc = E_ERRNO_EXCEPTION | (errno & 0x000000ff);                                    \
        } else {                                                                                  \
            *outEc = NOERROR;                                                                     \
        }                                                                                         \
        _rc;                                                                                      \
    })

/**
 * Creates an InetAddress object from a native socket address.
 */
static ECode MakeInetAddress(
    /* [in] */ const sockaddr_storage& ss,
    /* [in] */ Integer family,
    /* [out] */ IInetAddress** out)
{
    Array<Byte> address;
    if (family == AF_INET) {
        address = Array<Byte>(4);

        if (address.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        memcpy(address.GetPayload(), &reinterpret_cast<const sockaddr_in&>(ss).sin_addr, 4);
    } else if (family == AF_INET6) {
        address = Array<Byte>(16);

        if (address.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        memcpy(address.GetPayload(), &reinterpret_cast<const sockaddr_in6&>(ss).sin6_addr, 16);
    } else {
        *out = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return CInetAddress::New(address, family, String(""), IID_IInetAddress, (IInterface**)out);
}

/**
 * Fills a native socket address from an InetAddress object.
 */
static Boolean InetAddressToSockaddr(
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port,
    /* [out] */ sockaddr_storage* ss,
    /* [out] */ socklen_t* len)
{
    if (nullptr == address) {
        // Nothing named is stood for by the any address, which is what the
        // reference implementation spells InetAddress.anyLocalAddress(): the
        // IPv6 family covers both, its address being all zeroes. This is the
        // address a wildcard bind and a multicast source are given - a socket
        // that is connected already knows where a datagram goes, and sendto
        // names no address at all in that case (see Sendto below).
        memset(ss, 0, sizeof(*ss));
        ss->ss_family = AF_INET6;
        reinterpret_cast<sockaddr_in6*>(ss)->sin6_port = htons(port);
        *len = sizeof(sockaddr_in6);
        return true;
    }

    Integer family;
    address->GetFamily(family);
    Array<Byte> bytes;
    address->GetAddress(bytes);

    if (family == AF_INET) {
        if (bytes.GetLength() != 4) {
            return false;
        }
        sockaddr_in* sin = reinterpret_cast<sockaddr_in*>(ss);
        memset(sin, 0, sizeof(*sin));
        sin->sin_family = AF_INET;
        sin->sin_port = htons(port);
        memcpy(&sin->sin_addr, bytes.GetPayload(), 4);
        *len = sizeof(*sin);
        return true;
    }
    if (family == AF_INET6) {
        if (bytes.GetLength() != 16) {
            return false;
        }
        sockaddr_in6* sin6 = reinterpret_cast<sockaddr_in6*>(ss);
        memset(sin6, 0, sizeof(*sin6));
        sin6->sin6_family = AF_INET6;
        sin6->sin6_port = htons(port);
        memcpy(&sin6->sin6_addr, bytes.GetPayload(), 16);
        *len = sizeof(*sin6);
        return true;
    }
    return false;
}

/**
 * Creates an InetSocketAddress object from a native socket address.
 */
static ECode MakeSocketAddress(
    /* [in] */ const sockaddr_storage& ss,
    /* [in] */ socklen_t len,
    /* [out] */ ISocketAddress** out)
{
    Integer port;
    if (ss.ss_family == AF_INET) {
        port = ntohs(reinterpret_cast<const sockaddr_in&>(ss).sin_port);
    } else if (ss.ss_family == AF_INET6) {
        port = ntohs(reinterpret_cast<const sockaddr_in6&>(ss).sin6_port);
    } else {
        Logger::E("Linux", "makeSocketAddress unsupported family: %d", ss.ss_family);
        *out = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    sockaddr_storage storage;
    memset(&storage, 0, sizeof(storage));
    memcpy(&storage, &ss, len);

    AutoPtr<IInetAddress> address;
    ECode ec = MakeInetAddress(storage, ss.ss_family, (IInetAddress**)&address);
    if (FAILED(ec)) {
        *out = nullptr;
        return ec;
    }
    return CInetSocketAddress::New(address, port, IID_ISocketAddress, (IInterface**)out);
}

/**
 * Fills a native socket address from a SocketAddress object.
 */
static Boolean SocketAddressToSockaddr(
    /* [in] */ ISocketAddress* socketAddress,
    /* [out] */ sockaddr_storage* ss,
    /* [out] */ socklen_t* len)
{
    if (nullptr == socketAddress) {
        return false;
    }
    IInetSocketAddress* inetSocketAddress = IInetSocketAddress::Probe(socketAddress);
    if (nullptr == inetSocketAddress) {
        Logger::E("Linux", "unsupported socket address");
        return false;
    }
    AutoPtr<IInetAddress> address;
    inetSocketAddress->GetAddress(address);
    Integer port;
    inetSocketAddress->GetPort(port);
    return InetAddressToSockaddr(address, port, ss, len);
}

/**
 * Returns the raw memory address of a direct byte buffer, together with its
 * current position and the number of bytes remaining. Returns nullptr if the
 * buffer is not a direct buffer.
 */
static void* GetDirectBufferPointer(
    /* [in] */ IByteBuffer* buffer,
    /* [out] */ Integer* position,
    /* [out] */ Integer* remaining)
{
    IDirectBuffer* directBuffer = IDirectBuffer::Probe(buffer);
    if (nullptr == directBuffer) {
        return nullptr;
    }
    IBuffer* baseBuffer = IBuffer::Probe(buffer);
    if (nullptr == baseBuffer) {
        return nullptr;
    }

    HANDLE addr;
    directBuffer->GetAddress(addr);
    baseBuffer->GetPosition(*position);
    Integer capacity;
    baseBuffer->GetCapacity(capacity);
    *remaining = capacity - *position;
    return reinterpret_cast<void*>(addr);
}

/**
 * Fills the passed-in InetSocketAddress with the sender's IP address and port
 * number.
 */
static Boolean FillInetSocketAddress(
    /* [in] */ IInetSocketAddress* srcAddress,
    /* [in] */ const sockaddr_storage& ss)
{
    if (nullptr == srcAddress) {
        return true;
    }

    Integer port;
    if (ss.ss_family == AF_INET) {
        port = ntohs(reinterpret_cast<const sockaddr_in&>(ss).sin_port);
    } else if (ss.ss_family == AF_INET6) {
        port = ntohs(reinterpret_cast<const sockaddr_in6&>(ss).sin6_port);
    } else {
        return false;
    }

    AutoPtr<IInetAddress> sender;
    if (FAILED(MakeInetAddress(ss, ss.ss_family, (IInetAddress**)&sender))) {
        return false;
    }
    srcAddress->SetAddress(sender);
    srcAddress->SetPort(port);
    return true;
}

COMO_INTERFACE_IMPL_1(Linux, SyncObject, IOs);

ECode Linux::Accept(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ ISocketAddress* peerAddress,
    /* [out] */ IFileDescriptor** retFd)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(retFd);

    // Only an InetSocketAddress carries something that accept can be asked
    // to fill in, so any other kind of address is treated as "not asked for".
    IInetSocketAddress* inetPeerAddress = (nullptr != peerAddress) ?
            IInetSocketAddress::Probe(peerAddress) : nullptr;

    sockaddr_storage ss;
    socklen_t sl = sizeof(ss);
    memset(&ss, 0, sizeof(ss));
    sockaddr* peer = (nullptr != inetPeerAddress) ? reinterpret_cast<sockaddr*>(&ss) : nullptr;
    socklen_t* peerLength = (nullptr != inetPeerAddress) ? &sl : nullptr;

    ECode outEc;
    int clientFd = IO_FAILURE_RETRY(&outEc, int, accept, fd, peer, peerLength);
    if (clientFd == -1) {
        Logger::E("Linux", "accept failed, reason is: %s", strerror(errno));
        *retFd = nullptr;
        return outEc;
    }

    if (!FillInetSocketAddress(inetPeerAddress, ss)) {
        Logger::E("Linux", "accept invalid peer address");
        close(clientFd);
        *retFd = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode ec = CFileDescriptor::New(clientFd, IID_IFileDescriptor, (IInterface**)retFd);
    if (FAILED(ec)) {
        // The connection has already been taken out of the queue, so without
        // a handle for it the descriptor would stay open for the life of the
        // process.
        close(clientFd);
        *retFd = nullptr;
        return ec;
    }
    return NOERROR;
}

ECode Linux::Access(
    /* [in] */ const String& path,
    /* [in] */ Integer mode,
    /* [out] */ Boolean* result)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(result);

    int rc = TEMP_FAILURE_RETRY(access(path.string(), mode));
    if (rc == -1) {
        Logger::E("Linux", "access failed, reason is: %s", strerror(errno));
        *result = false;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *result = true;
    return NOERROR;
}

ECode Linux::Bind(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port)
{
    VALIDATE_NOT_NULL(fd);
    sockaddr_storage ss;
    socklen_t sa_len;
    if (!InetAddressToSockaddr(address, port, &ss, &sa_len)) {
        Logger::E("Linux", "bind invalid address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    int rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(bind(nfd, reinterpret_cast<sockaddr*>(&ss), sa_len));
    }
    if (rc == -1) {
        Logger::E("Linux", "bind failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Bind(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ ISocketAddress* address)
{
    VALIDATE_NOT_NULL(fd);
    sockaddr_storage ss;
    socklen_t sa_len;
    if (!SocketAddressToSockaddr(address, &ss, &sa_len)) {
        Logger::E("Linux", "bind invalid socket address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    int rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(bind(nfd, reinterpret_cast<sockaddr*>(&ss), sa_len));
    }
    if (rc == -1) {
        Logger::E("Linux", "bind failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Capget(
    /* [in] */ IStructCapUserHeader* hdr,
    /* [out, callee] */ Array<IStructCapUserData*>** data)
{
    VALIDATE_NOT_NULL(hdr);
    VALIDATE_NOT_NULL(data);

    Integer version, pid;
    hdr->GetVersion(&version);
    hdr->GetPid(&pid);

    __user_cap_header_struct capHeader;
    memset(&capHeader, 0, sizeof(capHeader));
    capHeader.version = version;
    capHeader.pid = pid;

    __user_cap_data_struct capData[2];
    memset(capData, 0, sizeof(capData));

    if (syscall(SYS_capget, &capHeader, &capData[0]) == -1) {
        if (errno == EINVAL) {
            int savedErrno = errno;
            hdr->SetVersion(capHeader.version);
            errno = savedErrno;
        }
        Logger::E("Linux", "capget failed, reason is: %s", strerror(errno));
        *data = new Array<IStructCapUserData*>(Array<IStructCapUserData*>::Null());
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    size_t resultSize = (capHeader.version == _LINUX_CAPABILITY_VERSION_1) ? 1 : 2;
    Array<IStructCapUserData*> result(resultSize);
    for (size_t i = 0; i < resultSize; i++) {
        AutoPtr<IStructCapUserData> value;
        ECode ec = CStructCapUserData::New(
            (Integer)capData[i].effective, (Integer)capData[i].permitted,
            (Integer)capData[i].inheritable, IID_IStructCapUserData, (IInterface**)&value);
        if (FAILED(ec)) {
            *data = new Array<IStructCapUserData*>(Array<IStructCapUserData*>::Null());
            return ec;
        }
        result.Set(i, value);
    }
    *data = new Array<IStructCapUserData*>(result);
    return NOERROR;
}

ECode Linux::Capset(
    /* [in] */ IStructCapUserHeader* hdr,
    /* [in] */ const Array<IStructCapUserData*>& data)
{
    VALIDATE_NOT_NULL(hdr);

    Integer version, pid;
    hdr->GetVersion(&version);
    hdr->GetPid(&pid);

    __user_cap_header_struct capHeader;
    memset(&capHeader, 0, sizeof(capHeader));
    capHeader.version = version;
    capHeader.pid = pid;

    size_t resultSize = (version == _LINUX_CAPABILITY_VERSION_1) ? 1 : 2;
    if ((size_t)data.GetLength() != resultSize) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    __user_cap_data_struct capData[2];
    memset(capData, 0, sizeof(capData));
    for (size_t i = 0; i < resultSize; i++) {
        IStructCapUserData* value = data[i];
        if (nullptr == value) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        Integer effective, permitted, inheritable;
        value->GetEffective(&effective);
        value->GetPermitted(&permitted);
        value->GetInheritable(&inheritable);
        capData[i].effective = effective;
        capData[i].permitted = permitted;
        capData[i].inheritable = inheritable;
    }

    if (syscall(SYS_capset, &capHeader, &capData[0]) == -1) {
        Logger::E("Linux", "capset failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Chmod(
    /* [in] */ const String& path,
    /* [in] */ Integer mode)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(chmod(path.string(), mode)) == -1) {
        Logger::E("Linux", "chmod failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Chown(
    /* [in] */ const String& path,
    /* [in] */ Integer uid,
    /* [in] */ Integer gid)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(chown(path.string(), uid, gid)) == -1) {
        Logger::E("Linux", "chown failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Close(
    /* [in] */ IFileDescriptor* fd)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    // Clear the FileDescriptor's fd first, so that a failing close() does not
    // leave a dangling descriptor behind (http://b/3222087).
    fd->SetInt(-1);

    // Even if close(2) fails with EINTR, the fd will have been closed. Using
    // TEMP_FAILURE_RETRY would either lead to EBADF or closing someone else's fd.
    if (close(nfd) == -1) {
        Logger::E("Linux", "close failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Connect(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port)
{
    VALIDATE_NOT_NULL(fd);
    sockaddr_storage ss;
    socklen_t sa_len;
    if (!InetAddressToSockaddr(address, port, &ss, &sa_len)) {
        Logger::E("Linux", "connect invalid address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    int rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(connect(nfd, reinterpret_cast<sockaddr*>(&ss), sa_len));
    }
    if (rc == -1) {
        Logger::E("Linux", "connect failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Connect(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ ISocketAddress* address)
{
    VALIDATE_NOT_NULL(fd);
    sockaddr_storage ss;
    socklen_t sa_len;
    if (!SocketAddressToSockaddr(address, &ss, &sa_len)) {
        Logger::E("Linux", "connect invalid socket address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    int rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(connect(nfd, reinterpret_cast<sockaddr*>(&ss), sa_len));
    }
    if (rc == -1) {
        Logger::E("Linux", "connect failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Dup(
    /* [in] */ IFileDescriptor* oldFd,
    /* [out] */ IFileDescriptor** retFd)
{
    VALIDATE_NOT_NULL(oldFd);
    VALIDATE_NOT_NULL(retFd);
    Integer ofd;
    oldFd->GetInt(ofd);
    int rc = TEMP_FAILURE_RETRY(dup(ofd));
    if (rc == -1) {
        Logger::E("Linux", "dup failed, reason is: %s", strerror(errno));
        *retFd = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    ECode ec = CFileDescriptor::New(IID_IFileDescriptor, (IInterface**)retFd);
    if (FAILED(ec)) {
        close(rc);
        return ec;
    }

    (*retFd)->SetInt(rc);

    return NOERROR;
}

ECode Linux::Dup2(
    /* [in] */ IFileDescriptor* oldFd,
    /* [in] */ Integer newFd,
    /* [out] */ IFileDescriptor** retFd)
{
    VALIDATE_NOT_NULL(oldFd);
    VALIDATE_NOT_NULL(retFd);
    Integer ofd;
    oldFd->GetInt(ofd);
    int rc = TEMP_FAILURE_RETRY(dup2(ofd, newFd));
    if (rc == -1) {
        Logger::E("Linux", "dup2 failed, reason is: %s", strerror(errno));
        *retFd = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    // The descriptor is to come out where the caller named it, and the caller
    // named the place the parameter points at: filling in the parameter itself
    // would leave that place untouched, so the duplicate would be left to
    // nobody - and so would the number the system gave it.
    ECode ec = CFileDescriptor::New(rc, IID_IFileDescriptor, (IInterface**)retFd);
    if (FAILED(ec)) {
        close(rc);
        return ec;
    }

    return NOERROR;
}

ECode Linux::Environ(
    /* [out, callee] */ Array<String>** env)
{
    VALIDATE_NOT_NULL(env);

    size_t count = 0;
    while (nullptr != environ[count]) {
        count++;
    }

    Array<String> result(count);

    if (result.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (size_t i = 0; i < count; i++) {
        result[i] = environ[i];
    }
    *env = new Array<String>(result);
    return NOERROR;
}

ECode Linux::Execv(
    /* [in] */ const String& filename,
    /* [in] */ const Array<String>& argv)
{
    Long argc = argv.GetLength();
    char** argvChars = new char*[argc + 1];
    for (Long i = 0; i < argc; i++) {
        argvChars[i] = const_cast<char*>(argv[i].string());
    }
    argvChars[argc] = nullptr;

    TEMP_FAILURE_RETRY(execv(filename.string(), argvChars));
    delete[] argvChars;

    Logger::E("Linux", "execv failed, reason is: %s", strerror(errno));
    return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
}

ECode Linux::Execve(
    /* [in] */ const String& filename,
    /* [in] */ const Array<String>& argv,
    /* [in] */ const Array<String>& envp)
{
    Long argc = argv.GetLength();
    char** argvChars = new char*[argc + 1];
    for (Long i = 0; i < argc; i++) {
        argvChars[i] = const_cast<char*>(argv[i].string());
    }
    argvChars[argc] = nullptr;

    Long envc = envp.GetLength();
    char** envpChars = new char*[envc + 1];
    for (Long i = 0; i < envc; i++) {
        envpChars[i] = const_cast<char*>(envp[i].string());
    }
    envpChars[envc] = nullptr;

    TEMP_FAILURE_RETRY(execve(filename.string(), argvChars, envpChars));
    delete[] argvChars;
    delete[] envpChars;

    Logger::E("Linux", "execve failed, reason is: %s", strerror(errno));
    return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
}

ECode Linux::Fchmod(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer mode)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(fchmod(nfd, mode)) == -1) {
        Logger::E("Linux", "fchmod failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Fchown(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer uid,
    /* [in] */ Integer gid)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(fchown(nfd, uid, gid)) == -1) {
        Logger::E("Linux", "fchown failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::FcntlFlock(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer cmd,
    /* [in] */ IStructFlock* arg,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);
    VALIDATE_NOT_NULL(arg);

    Short type, whence;
    Long start, len;
    Integer pid;
    arg->GetType(&type);
    arg->GetWhence(&whence);
    arg->GetStart(&start);
    arg->GetLen(&len);
    arg->GetPid(&pid);

    struct flock64 lock;
    memset(&lock, 0, sizeof(lock));
    lock.l_type = type;
    lock.l_whence = whence;
    lock.l_start = start;
    lock.l_len = len;
    lock.l_pid = pid;

    Integer nfd;
    fd->GetInt(nfd);
    int rc = TEMP_FAILURE_RETRY(fcntl(nfd, cmd, &lock));
    if (rc == -1) {
        Logger::E("Linux", "fcntlFlock failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    arg->SetType(lock.l_type);
    arg->SetWhence(lock.l_whence);
    arg->SetStart(lock.l_start);
    arg->SetLen(lock.l_len);
    arg->SetPid(lock.l_pid);
    *result = rc;
    return NOERROR;
}

ECode Linux::FcntlInt(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer cmd,
    /* [in] */ Integer arg,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);

    Integer nfd;
    fd->GetInt(nfd);
    int rc = TEMP_FAILURE_RETRY(fcntl(nfd, cmd, arg));
    if (rc == -1) {
        Logger::E("Linux", "fcntl failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::FcntlVoid(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer cmd,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);

    Integer nfd;
    fd->GetInt(nfd);
    int rc = TEMP_FAILURE_RETRY(fcntl(nfd, cmd));
    if (rc == -1) {
        Logger::E("Linux", "fcntl failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::Fdatasync(
    /* [in] */ IFileDescriptor* fd)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(fdatasync(nfd)) == -1) {
        Logger::E("Linux", "fdatasync failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Fstat(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ IStructStat** stat)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(stat);

    Integer nfd;
    fd->GetInt(nfd);
    struct stat64 sb;
    int rc = TEMP_FAILURE_RETRY(fstat64(nfd, &sb));
    if (rc == -1) {
        Logger::E("Linux", "fstat failed, reason is: %s", strerror(errno));
        *stat = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructStat::New(sb.st_dev, sb.st_ino, sb.st_mode, sb.st_nlink, sb.st_uid, sb.st_gid,
                            sb.st_rdev, sb.st_size, sb.st_atime, sb.st_mtime, sb.st_ctime,
                            sb.st_blksize, sb.st_blocks, IID_IStructStat, (IInterface**)stat);
}

ECode Linux::Fstatvfs(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ IStructStatVfs** statVfs)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(statVfs);

    Integer nfd;
    fd->GetInt(nfd);
    struct statvfs sb;
    int rc = TEMP_FAILURE_RETRY(fstatvfs(nfd, &sb));
    if (rc == -1) {
        Logger::E("Linux", "fstatvfs failed, reason is: %s", strerror(errno));
        *statVfs = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructStatVfs::New(sb.f_bsize, sb.f_frsize, sb.f_blocks, sb.f_bfree, sb.f_bavail,
                               sb.f_files, sb.f_ffree, sb.f_favail, sb.f_fsid, sb.f_flag,
                               sb.f_namemax, IID_IStructStatVfs, (IInterface**)statVfs);
}

ECode Linux::Fsync(
    /* [in] */ IFileDescriptor* fd)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(fsync(nfd)) == -1) {
        Logger::E("Linux", "fsync failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Ftruncate(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Long length)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(ftruncate64(nfd, length)) == -1) {
        Logger::E("Linux", "ftruncate failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Gai_Strerror(
    /* [in] */ Integer error,
    /* [out] */ String* strerror)
{
    VALIDATE_NOT_NULL(strerror);

    *strerror = gai_strerror(error);
    return NOERROR;
}

ECode Linux::Getegid(
    /* [out] */ Integer* egid)
{
    VALIDATE_NOT_NULL(egid);

    *egid = getegid();
    return NOERROR;
}

ECode Linux::Geteuid(
    /* [out] */ Integer* euid)
{
    VALIDATE_NOT_NULL(euid);

    *euid = geteuid();
    return NOERROR;
}

ECode Linux::Getgid(
    /* [out] */ Integer* gid)
{
    VALIDATE_NOT_NULL(gid);

    *gid = getgid();
    return NOERROR;
}

ECode Linux::Getenv(
    /* [in] */ const String& name,
    /* [out] */ String* value)
{
    VALIDATE_NOT_NULL(value);

    if (name.IsNull()) {
        *value = nullptr;
        return NOERROR;
    }
    *value = getenv(name.string());
    return NOERROR;
}

ECode Linux::Getnameinfo(
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer flags,
    /* [out] */ String* info)
{
    VALIDATE_NOT_NULL(info);

    sockaddr_storage ss;
    socklen_t socklen;
    if (!InetAddressToSockaddr(address, 0, &ss, &socklen)) {
        Logger::E("Linux", "getnameinfo invalid address");
        *info = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    char tmp[NI_MAXHOST];
    if (getnameinfo(reinterpret_cast<sockaddr*>(&ss), socklen, tmp, sizeof(tmp), nullptr, 0,
                    flags) != 0) {
        Logger::E("Linux", "getnameinfo failed, reason is: %s", strerror(errno));
        *info = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *info = String(tmp);
    return NOERROR;
}

ECode Linux::Getpeername(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ ISocketAddress** name)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(name);

    sockaddr_storage ss;
    socklen_t len = sizeof(ss);
    memset(&ss, 0, sizeof(ss));

    Integer nfd;
    fd->GetInt(nfd);
    int rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(getpeername(nfd, reinterpret_cast<sockaddr*>(&ss), &len));
    }
    if (rc == -1) {
        Logger::E("Linux", "getpeername failed, reason is: %s", strerror(errno));
        *name = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return MakeSocketAddress(ss, len, name);
}

ECode Linux::Getpgid(
    /* [in] */ Integer pid,
    /* [out] */ Integer* pgid)
{
    VALIDATE_NOT_NULL(pgid);

    int rc = TEMP_FAILURE_RETRY(getpgid(pid));
    if (rc == -1) {
        Logger::E("Linux", "getpgid failed, reason is: %s", strerror(errno));
        *pgid = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *pgid = rc;
    return NOERROR;
}

ECode Linux::Getpid(
    /* [out] */ Integer* pid)
{
    VALIDATE_NOT_NULL(pid);

    *pid = TEMP_FAILURE_RETRY(getpid());
    return NOERROR;
}

ECode Linux::Getppid(
    /* [out] */ Integer* ppid)
{
    VALIDATE_NOT_NULL(ppid);

    *ppid = TEMP_FAILURE_RETRY(getppid());
    return NOERROR;
}

ECode Linux::Getpwnam(
    /* [in] */ const String& name,
    /* [out] */ IStructPasswd** pwnam)
{
    VALIDATE_NOT_NULL(pwnam);

    // getpwnam reads the name itself rather than answering that it was given
    // nothing, so a name that is nothing has to be refused here: handed over
    // as it stands it takes the caller's process with it.
    if (name.IsNull()) {
        *pwnam = nullptr;
        return E_POINTER_NULL_EXCEPTION;
    }

    struct passwd* pw = getpwnam(name.string());
    if (nullptr == pw) {
        Logger::E("Linux", "getpwnam failed, reason is: %s", strerror(errno));
        *pwnam = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructPasswd::New(pw->pw_name, pw->pw_uid, pw->pw_gid, pw->pw_dir, pw->pw_shell,
                              IID_IStructPasswd, (IInterface**)pwnam);
}

ECode Linux::Getpwuid(
    /* [in] */ Integer uid,
    /* [out] */ IStructPasswd** pwuid)
{
    VALIDATE_NOT_NULL(pwuid);

    struct passwd* pw = getpwuid(uid);
    if (nullptr == pw) {
        Logger::E("Linux", "getpwuid failed, reason is: %s", strerror(errno));
        *pwuid = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructPasswd::New(pw->pw_name, pw->pw_uid, pw->pw_gid, pw->pw_dir, pw->pw_shell,
                              IID_IStructPasswd, (IInterface**)pwuid);
}

ECode Linux::Getsockname(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ ISocketAddress** socket)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(socket);

    sockaddr_storage ss;
    socklen_t len = sizeof(ss);
    memset(&ss, 0, sizeof(ss));

    Integer nfd;
    fd->GetInt(nfd);
    int rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(getsockname(nfd, reinterpret_cast<sockaddr*>(&ss), &len));
    }
    if (rc == -1) {
        Logger::E("Linux", "getsockname failed, reason is: %s", strerror(errno));
        *socket = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return MakeSocketAddress(ss, len, socket);
}

ECode Linux::GetsockoptByte(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [out] */ Integer* sockopt)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(sockopt);

    Integer nfd;
    fd->GetInt(nfd);
    Byte value = 0;
    socklen_t size = sizeof(value);
    if (TEMP_FAILURE_RETRY(getsockopt(nfd, level, option, &value, &size)) == -1) {
        Logger::E("Linux", "getsockopt failed, reason is: %s", strerror(errno));
        *sockopt = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *sockopt = value;
    return NOERROR;
}

ECode Linux::GetsockoptInAddr(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [out] */ IInetAddress** addr)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(addr);

    Integer nfd;
    fd->GetInt(nfd);
    struct in_addr ina;
    socklen_t size = sizeof(ina);
    memset(&ina, 0, size);
    if (TEMP_FAILURE_RETRY(getsockopt(nfd, level, option, &ina, &size)) == -1) {
        Logger::E("Linux", "getsockopt in_addr failed, reason is: %s", strerror(errno));
        *addr = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    sockaddr_storage ss;
    memset(&ss, 0, sizeof(ss));
    reinterpret_cast<sockaddr_in*>(&ss)->sin_family = AF_INET;
    reinterpret_cast<sockaddr_in*>(&ss)->sin_addr = ina;
    return MakeInetAddress(ss, AF_INET, addr);
}

ECode Linux::GetsockoptInt(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [out] */ Integer* sockopt)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(sockopt);

    Integer nfd;
    fd->GetInt(nfd);
    int value = 0;
    socklen_t size = sizeof(value);
    if (TEMP_FAILURE_RETRY(getsockopt(nfd, level, option, &value, &size)) == -1) {
        Logger::E("Linux", "getsockopt failed, reason is: %s", strerror(errno));
        *sockopt = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *sockopt = value;
    return NOERROR;
}

ECode Linux::GetsockoptLinger(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [out] */ IStructLinger** linger)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(linger);

    Integer nfd;
    fd->GetInt(nfd);
    struct linger l;
    socklen_t size = sizeof(l);
    memset(&l, 0, size);
    if (TEMP_FAILURE_RETRY(getsockopt(nfd, level, option, &l, &size)) == -1) {
        Logger::E("Linux", "getsockopt linger failed, reason is: %s", strerror(errno));
        *linger = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructLinger::New(l.l_onoff, l.l_linger, IID_IStructLinger, (IInterface**)linger);
}

ECode Linux::GetsockoptTimeval(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [out] */ IStructTimeval** timeval)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(timeval);

    Integer nfd;
    fd->GetInt(nfd);
    struct timeval tv;
    socklen_t size = sizeof(tv);
    memset(&tv, 0, size);
    if (TEMP_FAILURE_RETRY(getsockopt(nfd, level, option, &tv, &size)) == -1) {
        Logger::E("Linux", "getsockopt timeval failed, reason is: %s", strerror(errno));
        *timeval = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructTimeval::New(tv.tv_sec, tv.tv_usec, IID_IStructTimeval, (IInterface**)timeval);
}

ECode Linux::GetsockoptUcred(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [out] */ IStructUcred** ucred)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(ucred);

    Integer nfd;
    fd->GetInt(nfd);
    struct ucred u;
    socklen_t size = sizeof(u);
    memset(&u, 0, size);
    if (TEMP_FAILURE_RETRY(getsockopt(nfd, level, option, &u, &size)) == -1) {
        Logger::E("Linux", "getsockopt ucred failed, reason is: %s", strerror(errno));
        *ucred = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructUcred::New(u.pid, u.uid, u.gid, IID_IStructUcred, (IInterface**)ucred);
}

ECode Linux::Gettid(
    /* [out] */ Integer* tid)
{
    VALIDATE_NOT_NULL(tid);

    *tid = TEMP_FAILURE_RETRY(syscall(SYS_gettid));
    return NOERROR;
}

ECode Linux::Getuid(
    /* [out] */ Integer* uid)
{
    VALIDATE_NOT_NULL(uid);

    *uid = getuid();
    return NOERROR;
}

ECode Linux::Getxattr(
    /* [in] */ const String& path,
    /* [in] */ const String& name,
    /* [out, callee] */ Array<Byte>** attr)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull() || name.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(attr);

    const char* cpath = path.string();
    const char* cname = name.string();
    while (true) {
        // Get the current size of the named extended attribute.
        ssize_t valueLength = getxattr(cpath, cname, nullptr, 0);
        if (valueLength < 0) {
            Logger::E("Linux", "getxattr failed, reason is: %s", strerror(errno));
            *attr = new Array<Byte>(Array<Byte>::Null());
            return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
        }

        // Create the actual byte array.
        Array<Byte> buf(valueLength);

        if (buf.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        valueLength = getxattr(cpath, cname, buf.GetPayload(), valueLength);
        if (valueLength < 0) {
            if (errno == ERANGE) {
                // The attribute value has changed since last getxattr call and
                // buf no longer fits, try again.
                continue;
            }
            Logger::E("Linux", "getxattr failed, reason is: %s", strerror(errno));
            *attr = new Array<Byte>(Array<Byte>::Null());
            return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
        }

        Array<Byte> result(valueLength);
        result.Copy(buf.GetPayload(), valueLength);
        *attr = new Array<Byte>(result);
        return NOERROR;
    }
}

ECode Linux::Getifaddrs(
    /* [out, callee] */ Array<IStructIfaddrs*>** addrs)
{
    VALIDATE_NOT_NULL(addrs);

    ifaddrs* ifaddr;
    if (TEMP_FAILURE_RETRY(getifaddrs(&ifaddr)) == -1) {
        Logger::E("Linux", "getifaddrs failed, reason is: %s", strerror(errno));
        *addrs = new Array<IStructIfaddrs*>(Array<IStructIfaddrs*>::Null());
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    // Count results so we know how to size the output array.
    Integer count = 0;
    for (ifaddrs* ifa = ifaddr; nullptr != ifa; ifa = ifa->ifa_next) {
        count++;
    }

    Array<IStructIfaddrs*> result(count);

    // Traverse the list and populate the output array.
    Integer index = 0;
    for (ifaddrs* ifa = ifaddr; nullptr != ifa; ifa = ifa->ifa_next, index++) {
        String name(ifa->ifa_name);
        Integer flags = ifa->ifa_flags;
        AutoPtr<IInetAddress> addr;
        AutoPtr<IInetAddress> netmask;
        AutoPtr<IInetAddress> broad;
        Array<Byte> hwaddr;

        sockaddr_storage* interfaceAddr = reinterpret_cast<sockaddr_storage*>(ifa->ifa_addr);
        sockaddr_storage* netmaskAddr = reinterpret_cast<sockaddr_storage*>(ifa->ifa_netmask);
        sockaddr_storage* broadAddr = reinterpret_cast<sockaddr_storage*>(ifa->ifa_broadaddr);

        if (nullptr != interfaceAddr) {
            switch (interfaceAddr->ss_family) {
                case AF_INET:
                case AF_INET6: {
                    // IPv4 / IPv6. interfaceAddr and netmaskAddr are never null.
                    ECode ec = MakeInetAddress(*interfaceAddr, interfaceAddr->ss_family,
                                               (IInetAddress**)&addr);
                    if (FAILED(ec)) {
                        freeifaddrs(ifaddr);
                        *addrs = new Array<IStructIfaddrs*>(Array<IStructIfaddrs*>::Null());
                        return ec;
                    }
                    ec = MakeInetAddress(*netmaskAddr, netmaskAddr->ss_family,
                                         (IInetAddress**)&netmask);
                    if (FAILED(ec)) {
                        freeifaddrs(ifaddr);
                        *addrs = new Array<IStructIfaddrs*>(Array<IStructIfaddrs*>::Null());
                        return ec;
                    }
                    if (nullptr != broadAddr && (ifa->ifa_flags & IFF_BROADCAST)) {
                        ec = MakeInetAddress(*broadAddr, broadAddr->ss_family,
                                             (IInetAddress**)&broad);
                        if (FAILED(ec)) {
                            freeifaddrs(ifaddr);
                            *addrs = new Array<IStructIfaddrs*>(Array<IStructIfaddrs*>::Null());
                            return ec;
                        }
                    }
                    break;
                }
                case AF_PACKET: {
                    // Raw interface.
                    sockaddr_ll* sll = reinterpret_cast<sockaddr_ll*>(ifa->ifa_addr);
                    // sll_halen is filled in by the kernel and is trusted
                    // no further than the eight bytes sll_addr has room
                    // for: a larger value reads past the structure.
                    unsigned char halen = sll->sll_halen;
                    if (halen > sizeof(sll->sll_addr)) {
                        halen = sizeof(sll->sll_addr);
                    }
                    Boolean allZero = true;
                    for (unsigned char i = 0; i < halen; i++) {
                        if (sll->sll_addr[i] != 0) {
                            allZero = false;
                            break;
                        }
                    }
                    if (!allZero) {
                        hwaddr = Array<Byte>(halen);

                        if (hwaddr.IsNull()) {
                            return E_OUT_OF_MEMORY_ERROR;
                        }
                        memcpy(hwaddr.GetPayload(), sll->sll_addr, halen);
                    }
                    break;
                }
                default:
                    break;
            }
        }
        // else: preserve the entry even if the interface has no interface address.

        AutoPtr<IStructIfaddrs> one;
        ECode ec = CStructIfaddrs::New(name, flags, addr, netmask, broad, hwaddr,
                                       IID_IStructIfaddrs, (IInterface**)&one);
        if (FAILED(ec)) {
            freeifaddrs(ifaddr);
            *addrs = new Array<IStructIfaddrs*>(Array<IStructIfaddrs*>::Null());
            return ec;
        }
        result.Set(index, one);
    }

    freeifaddrs(ifaddr);
    *addrs = new Array<IStructIfaddrs*>(result);
    return NOERROR;
}

ECode Linux::If_indextoname(
    /* [in] */ Integer index,
    /* [out] */ String* name)
{
    VALIDATE_NOT_NULL(name);

    char buf[IF_NAMESIZE];
    char* result = if_indextoname(index, buf);
    if (nullptr == result) {
        Logger::E("Linux", "if_indextoname failed, reason is: %s", strerror(errno));
        *name = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *name = String(buf);
    return NOERROR;
}

ECode Linux::If_nametoindex(
    /* [in] */ const String& name,
    /* [out] */ Integer* index)
{
    VALIDATE_NOT_NULL(index);

    // Same as getpwnam above: the call beneath reads the name itself, so a
    // name that is nothing is refused here rather than taken with the
    // caller's process.
    if (name.IsNull()) {
        *index = 0;
        return E_POINTER_NULL_EXCEPTION;
    }

    unsigned int result = if_nametoindex(name.string());
    if (result == 0) {
        Logger::E("Linux", "if_nametoindex failed, reason is: %s", strerror(errno));
        *index = 0;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *index = result;
    return NOERROR;
}

ECode Linux::Inet_pton(
    /* [in] */ Integer family,
    /* [in] */ const String& address,
    /* [out] */ IInetAddress** addr)
{
    VALIDATE_NOT_NULL(addr);

    sockaddr_storage ss;
    memset(&ss, 0, sizeof(ss));

    void* dst;
    if (family == AF_INET) {
        dst = &reinterpret_cast<sockaddr_in*>(&ss)->sin_addr;
    } else if (family == AF_INET6) {
        dst = &reinterpret_cast<sockaddr_in6*>(&ss)->sin6_addr;
    } else {
        Logger::E("Linux", "inet_pton unsupported family: %d", family);
        *addr = nullptr;
        errno = EAFNOSUPPORT;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    if (inet_pton(family, address.string(), dst) != 1) {
        Logger::E("Linux", "inet_pton failed for: %s", address.string());
        *addr = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return MakeInetAddress(ss, family, addr);
}

ECode Linux::IoctlInetAddress(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer cmd,
    /* [in] */ const String& interfaceName,
    /* [out] */ IInetAddress** addr)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(addr);

    struct ifreq req;
    memset(&req, 0, sizeof(req));
    strncpy(req.ifr_name, interfaceName.string(), sizeof(req.ifr_name) - 1);

    Integer nfd;
    fd->GetInt(nfd);
    if (ioctl(nfd, cmd, &req) == -1) {
        Logger::E("Linux", "ioctl inet address failed, reason is: %s", strerror(errno));
        *addr = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    sockaddr_storage ss;
    memset(&ss, 0, sizeof(ss));
    memcpy(&ss, &req.ifr_addr, sizeof(req.ifr_addr));
    // The family is the one the interface answered with: for an IPv6
    // interface that is AF_INET6, and reading those sixteen bytes as an
    // IPv4 address answers an address that belongs to no interface.
    return MakeInetAddress(ss, req.ifr_addr.sa_family, addr);
}

ECode Linux::IoctlInt(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer cmd,
    /* [in, out] */ Integer* arg,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);

    Integer nfd;
    fd->GetInt(nfd);
    int intArg = (nullptr != arg) ? *arg : 0;
    int rc = TEMP_FAILURE_RETRY(ioctl(nfd, cmd, &intArg));
    if (rc == -1) {
        Logger::E("Linux", "ioctl failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    if (nullptr != arg) {
        *arg = intArg;
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::IoctlMTU(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const String& interfaceName,
    /* [out] */ Integer* mtu)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(mtu);

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, interfaceName.string(), sizeof(ifr.ifr_name) - 1);

    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(ioctl(nfd, SIOCGIFMTU, &ifr)) == -1) {
        Logger::E("Linux", "ioctl MTU failed, reason is: %s", strerror(errno));
        *mtu = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *mtu = ifr.ifr_mtu;
    return NOERROR;
}

ECode Linux::Isatty(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Boolean* isatty)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(isatty);

    Integer nfd;
    fd->GetInt(nfd);
    *isatty = (TEMP_FAILURE_RETRY(::isatty(nfd)) == 1);
    return NOERROR;
}

ECode Linux::Kill(
    /* [in] */ Integer pid,
    /* [in] */ Integer signal)
{
    if (TEMP_FAILURE_RETRY(kill(pid, signal)) == -1) {
        Logger::E("Linux", "kill failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Lchown(
    /* [in] */ const String& path,
    /* [in] */ Integer uid,
    /* [in] */ Integer gid)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(lchown(path.string(), uid, gid)) == -1) {
        Logger::E("Linux", "lchown failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Link(
    /* [in] */ const String& oldPath,
    /* [in] */ const String& newPath)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (oldPath.IsNull() || newPath.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(link(oldPath.string(), newPath.string())) == -1) {
        Logger::E("Linux", "link failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Listen(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer backlog)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(listen(nfd, backlog)) == -1) {
        Logger::E("Linux", "listen failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Listxattr(
    /* [in] */ const String& path,
    /* [out, callee] */ Array<String>** attr)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(attr);

    const char* cpath = path.string();
    while (true) {
        // Get the current size of the extended attribute list.
        ssize_t valueLength = listxattr(cpath, nullptr, 0);
        if (valueLength < 0) {
            Logger::E("Linux", "listxattr failed, reason is: %s", strerror(errno));
            *attr = new Array<String>(Array<String>::Null());
            return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
        }

        Array<Byte> buf(valueLength);

        if (buf.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        valueLength = listxattr(cpath, reinterpret_cast<char*>(buf.GetPayload()), valueLength);
        if (valueLength < 0) {
            if (errno == ERANGE) {
                // The attribute list has changed since last listxattr call and
                // buf no longer fits, try again.
                continue;
            }
            Logger::E("Linux", "listxattr failed, reason is: %s", strerror(errno));
            *attr = new Array<String>(Array<String>::Null());
            return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
        }

        char* data = reinterpret_cast<char*>(buf.GetPayload());

        // Count the number of '\0'-terminated names.
        Long count = 0;
        for (Long i = 0, start = 0; i < valueLength; i++) {
            if (data[i] == '\0') {
                if (i > start) {
                    count++;
                }
                start = i + 1;
            }
        }

        Array<String> result(count);

        if (result.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        Long index = 0;
        for (Long i = 0, start = 0; i < valueLength; i++) {
            if (data[i] == '\0') {
                if (i > start) {
                    result[index++] = String(data + start);
                }
                start = i + 1;
            }
        }
        *attr = new Array<String>(result);
        return NOERROR;
    }
}

ECode Linux::Lseek(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Long offset,
    /* [in] */ Integer whence,
    /* [out] */ Long* result)
{
    VALIDATE_NOT_NULL(fd);
    Integer ofd;
    fd->GetInt(ofd);
    // Where the file stands is answered whole. An offset is wider than an int
    // on this machine, and a file may stand far enough from its beginning that
    // a narrower answer is a negative offset, which is then handed back as the
    // place the file stands at.
    off64_t rc = TEMP_FAILURE_RETRY(lseek64(ofd, offset, whence));
    if (rc == -1) {
        Logger::E("Linux", "lseek64 failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    *result = rc;

    return NOERROR;
}

ECode Linux::Lstat(
    /* [in] */ const String& path,
    /* [out] */ IStructStat** stat)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(stat);

    struct stat64 sb;
    int rc = TEMP_FAILURE_RETRY(lstat64(path.string(), &sb));
    if (rc == -1) {
        Logger::E("Linux", "lstat failed, reason is: %s", strerror(errno));
        *stat = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructStat::New(sb.st_dev, sb.st_ino, sb.st_mode, sb.st_nlink, sb.st_uid, sb.st_gid,
                            sb.st_rdev, sb.st_size, sb.st_atime, sb.st_mtime, sb.st_ctime,
                            sb.st_blksize, sb.st_blocks, IID_IStructStat, (IInterface**)stat);
}

ECode Linux::Mincore(
    /* [in] */ HANDLE address,
    /* [in] */ Long byteCount,
    /* [in] */ const Array<Byte>& vector)
{
    void* ptr = reinterpret_cast<void*>(address);
    unsigned char* vec = reinterpret_cast<unsigned char*>(vector.GetPayload());
    if (TEMP_FAILURE_RETRY(mincore(ptr, byteCount, vec)) == -1) {
        Logger::E("Linux", "mincore failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Mkdir(
    /* [in] */ const String& path,
    /* [in] */ Integer mode)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (path.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    long rc = TEMP_FAILURE_RETRY(mkdir(path.string(), mode));
    if (-1 == rc) {
        Logger::E("Linux", "mkdir failed, reason is: %s", strerror(errno));
        return E_ERRNO_EXCEPTION | (errno & 0xff);
    }
    return NOERROR;
}

ECode Linux::Mkfifo(
    /* [in] */ const String& path,
    /* [in] */ Integer mode)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (path.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    long rc = TEMP_FAILURE_RETRY(mkfifo(path.string(), mode));
    if (-1 == rc) {
        Logger::E("Linux", "mkfifo failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Mlock(
    /* [in] */ HANDLE address,
    /* [in] */ Long byteCount)
{
    void* ptr = reinterpret_cast<void*>(address);
    long rc = TEMP_FAILURE_RETRY(mlock(ptr, byteCount));
    if (-1 == rc) {
        Logger::E("Linux", "mlock failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Mmap(
    /* [in] */ HANDLE address,
    /* [in] */ Long byteCount,
    /* [in] */ Integer prot,
    /* [in] */ Integer flags,
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Long offset,
    /* [out] */ HANDLE* result)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    void* suggestedPtr = reinterpret_cast<void*>(address);
    void* ptr = mmap64(suggestedPtr, byteCount, prot, flags, nfd, offset);
    if (ptr == MAP_FAILED) {
        Logger::E("Linux", "mmap64 failed, reason is: %s", strerror(errno));
        *result = 0;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *result = reinterpret_cast<HANDLE>(ptr);
    return NOERROR;
}

ECode Linux::Msync(
    /* [in] */ HANDLE address,
    /* [in] */ Long byteCount,
    /* [in] */ Integer flags)
{
    void* ptr = reinterpret_cast<void*>(address);
    long rc = TEMP_FAILURE_RETRY(msync(ptr, byteCount, flags));
    if (rc == -1) {
        Logger::E("Linux", "msync failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Munlock(
    /* [in] */ HANDLE address,
    /* [in] */ Long byteCount)
{
    void* ptr = reinterpret_cast<void*>(address);
    long rc = TEMP_FAILURE_RETRY(munlock(ptr, byteCount));
    if (rc == -1) {
        Logger::E("Linux", "munlock failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Munmap(
    /* [in] */ HANDLE address,
    /* [in] */ Long byteCount)
{
    void* ptr = reinterpret_cast<void*>(address);
    long rc = TEMP_FAILURE_RETRY(munmap(ptr, byteCount));
    if (rc == -1) {
        Logger::E("Linux", "munmap failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Open(
    /* [in] */ const String& path,
    /* [in] */ Integer flags,
    /* [in] */ Integer mode,
    /* [out] */ IFileDescriptor** fd)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(fd);

    if (path.IsEmpty()) {
        *fd = nullptr;
        return NOERROR;
    }

    // A descriptor that stays open across an exec outlives the process
    // that opened it: it turns up in whatever that process exec'd,
    // which neither expects it nor knows what to do with it. A caller
    // that wants the descriptor in the child says so by dup'ing it onto
    // the descriptor it hands over, and a dup'ed descriptor does not
    // carry this flag.
    int nfd = TEMP_FAILURE_RETRY(open(path.string(), flags | O_CLOEXEC, mode));
    if (nfd == -1) {
        Logger::E("Linux", "open failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CFileDescriptor::New(nfd, IID_IFileDescriptor, (IInterface**)fd);
}

ECode Linux::Pipe2(
    /* [in] */ Integer flags,
    /* [out, callee] */ Array<IFileDescriptor*>** fds)
{
    VALIDATE_NOT_NULL(fds);

    int fdsBuf[2];
    if (TEMP_FAILURE_RETRY(pipe2(fdsBuf, flags)) == -1) {
        Logger::E("Linux", "pipe2 failed, reason is: %s", strerror(errno));
        *fds = new Array<IFileDescriptor*>(Array<IFileDescriptor*>::Null());
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    Array<IFileDescriptor*> result(2);
    for (int i = 0; i < 2; i++) {
        AutoPtr<IFileDescriptor> fd;
        ECode ec = CFileDescriptor::New(fdsBuf[i], IID_IFileDescriptor, (IInterface**)&fd);
        if (FAILED(ec)) {
            close(fdsBuf[0]);
            close(fdsBuf[1]);
            *fds = new Array<IFileDescriptor*>(Array<IFileDescriptor*>::Null());
            return ec;
        }
        result.Set(i, fd);
    }
    *fds = new Array<IFileDescriptor*>(result);
    return NOERROR;
}

ECode Linux::Pisces_Getaddrinfo(
    /* [in] */ const String& node,
    /* [in] */ IStructAddrinfo* hints,
    /* [in] */ Integer netId,
    /* [out, callee] */ Array<IInetAddress*>** infos)
{
    VALIDATE_NOT_NULL(infos);

    addrinfo aiHints;
    memset(&aiHints, 0, sizeof(aiHints));
    if (nullptr != hints) {
        Integer value;
        hints->GetAiFlags(value);
        aiHints.ai_flags = value;
        hints->GetAiFamily(value);
        aiHints.ai_family = value;
        hints->GetAiSocktype(value);
        aiHints.ai_socktype = value;
        hints->GetAiProtocol(value);
        aiHints.ai_protocol = value;
    }

    addrinfo* addressList = nullptr;
    errno = 0;
    // TODO: netId is not supported by the host resolver yet, it is accepted for
    // API compatibility with android_getaddrinfofornet().
    (void)netId;
    int rc = getaddrinfo(node.string(), nullptr, &aiHints, &addressList);
    if (rc != 0) {
        Logger::E("Linux", "getaddrinfo failed, reason is: %s", gai_strerror(rc));
        *infos = new Array<IInetAddress*>(Array<IInetAddress*>::Null());
        return E_RUNTIME_EXCEPTION;
    }

    // Count results so we know how to size the output array.
    Integer count = 0;
    for (addrinfo* ai = addressList; nullptr != ai; ai = ai->ai_next) {
        if (ai->ai_family == AF_INET || ai->ai_family == AF_INET6) {
            count++;
        }
    }

    Array<IInetAddress*> result(count);

    Integer index = 0;
    for (addrinfo* ai = addressList; nullptr != ai; ai = ai->ai_next) {
        if (ai->ai_family != AF_INET && ai->ai_family != AF_INET6) {
            continue;
        }
        sockaddr_storage* address = reinterpret_cast<sockaddr_storage*>(ai->ai_addr);
        AutoPtr<IInetAddress> inetAddress;
        if (FAILED(MakeInetAddress(*address, ai->ai_family, (IInetAddress**)&inetAddress))) {
            continue;
        }
        result.Set(index, inetAddress);
        index++;
    }
    freeaddrinfo(addressList);

    *infos = new Array<IInetAddress*>(result);
    return NOERROR;
}

ECode Linux::Poll(
    /* [in] */ const Array<IStructPollfd*>& fds,
    /* [in] */ Integer timeoutMs,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(result);

    Long arrayLength = fds.GetLength();
    if (arrayLength == 0) {
        // Poll on an empty array is a sleep. The timeout is in
        // milliseconds and the sleep takes microseconds: the product
        // overflows an Integer well before it overflows a Long, and a
        // negative value handed to usleep() sleeps for a very long
        // time, so the multiplication is done in Long and clamped.
        Long sleepUs = (Long)timeoutMs * 1000;
        if (sleepUs < 0) {
            sleepUs = 0;
        }
        else if (sleepUs > 1000000000) {
            sleepUs = 1000000000;
        }
        usleep(sleepUs);
        *result = 0;
        return NOERROR;
    }

    struct pollfd* pollFds = new struct pollfd[arrayLength];
    if (nullptr == pollFds) {
        Logger::E("Linux", "poll out of memory for the descriptors");
        *result = -1;
        return E_OUT_OF_MEMORY_ERROR;
    }
    memset(pollFds, 0, sizeof(struct pollfd) * arrayLength);

    Long count = 0;
    for (Long i = 0; i < arrayLength; i++) {
        IStructPollfd* pollfd = fds[i];
        if (nullptr == pollfd) {
            break;
        }
        AutoPtr<IFileDescriptor> javaFd;
        pollfd->GetFd(javaFd);
        if (nullptr == javaFd) {
            break;
        }
        Integer nfd;
        javaFd->GetInt(nfd);
        pollFds[count].fd = nfd;
        Short events;
        pollfd->GetEvents(&events);
        pollFds[count].events = events;
        count++;
    }

    AsynchronousCloseMonitor** monitors = new AsynchronousCloseMonitor*[count];
    if (nullptr == monitors) {
        delete[] pollFds;
        Logger::E("Linux", "poll out of memory for the monitors");
        *result = -1;
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Long i = 0; i < count; i++) {
        monitors[i] = new AsynchronousCloseMonitor(pollFds[i].fd);
        if (nullptr == monitors[i]) {
            // Nothing is left behind: the monitors made so far and the
            // array of descriptors both go away before the error is
            // answered.
            while (--i >= 0) {
                delete monitors[i];
            }
            delete[] monitors;
            delete[] pollFds;
            Logger::E("Linux", "poll out of memory for a monitor");
            *result = -1;
            return E_OUT_OF_MEMORY_ERROR;
        }
    }

    int rc;
    while (true) {
        struct timespec before;
        clock_gettime(CLOCK_MONOTONIC, &before);

        rc = poll(pollFds, static_cast<nfds_t>(count), timeoutMs);
        if (rc >= 0 || errno != EINTR) {
            break;
        }

        if (timeoutMs > 0) {
            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);

            struct timespec diff;
            diff.tv_sec = now.tv_sec - before.tv_sec;
            diff.tv_nsec = now.tv_nsec - before.tv_nsec;
            if (diff.tv_nsec < 0) {
                --diff.tv_sec;
                diff.tv_nsec += 1000000000;
            }

            Integer diffMs = diff.tv_sec * 1000 + diff.tv_nsec / 1000000;
            if (diffMs >= timeoutMs) {
                rc = 0;
                break;
            }
            timeoutMs -= diffMs;
        }
    }

    for (Long i = 0; i < count; i++) {
        delete monitors[i];
    }
    delete[] monitors;

    if (rc == -1) {
        delete[] pollFds;
        Logger::E("Linux", "poll failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }

    for (Long i = 0; i < count; i++) {
        fds[i]->SetRevents(pollFds[i].revents);
    }
    delete[] pollFds;
    *result = rc;
    return NOERROR;
}

ECode Linux::Posix_fallocate(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Long offset,
    /* [in] */ Long length)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    int err;
    while ((err = posix_fallocate64(nfd, offset, length)) == EINTR) {
    }
    if (err != 0) {
        errno = err;
        Logger::E("Linux", "posix_fallocate failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Prctl(
    /* [in] */ Integer option,
    /* [in] */ Long arg2,
    /* [in] */ Long arg3,
    /* [in] */ Long arg4,
    /* [in] */ Long arg5,
    /* [out] */ Integer* prctl)
{
    VALIDATE_NOT_NULL(prctl);

    int rc = TEMP_FAILURE_RETRY(
        ::prctl(option, static_cast<unsigned long>(arg2), static_cast<unsigned long>(arg3),
                static_cast<unsigned long>(arg4), static_cast<unsigned long>(arg5)));
    if (rc == -1) {
        Logger::E("Linux", "prctl failed, reason is: %s", strerror(errno));
        *prctl = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *prctl = rc;
    return NOERROR;
}

ECode Linux::Pread(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Long offset,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(num);

    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *num = -1;
        return ec;
    }
    if (nullptr == bytes.GetPayload()) {
        *num = 0;
        return NOERROR;
    }

    *num = IO_FAILURE_RETRY(&ec, ssize_t, pread64, fd, bytes.GetPayload() + byteOffset, byteCount,
                            offset);
    return ec;
}

ECode Linux::Pread(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Long offset,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(buffer);
    VALIDATE_NOT_NULL(num);

    Integer position, remaining;
    void* data = GetDirectBufferPointer(buffer, &position, &remaining);
    if (nullptr == data) {
        Logger::E("Linux", "pread not a direct buffer");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode outEc;
    ssize_t rc = IO_FAILURE_RETRY(&outEc, ssize_t, pread, fd,
                                  reinterpret_cast<char*>(data) + position, remaining, offset);
    if (rc == -1) {
        Logger::E("Linux", "pread failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
    baseBuffer->SetPosition(position + rc);
    *num = rc;
    return NOERROR;
}

ECode Linux::Pwrite(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Long offset,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(num);

    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *num = -1;
        return ec;
    }
    if (nullptr == bytes.GetPayload()) {
        *num = 0;
        return NOERROR;
    }

    *num = IO_FAILURE_RETRY(&ec, ssize_t, pwrite64, fd, bytes.GetPayload() + byteOffset, byteCount,
                            offset);
    return ec;
}

ECode Linux::Pwrite(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Long offset,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(buffer);
    VALIDATE_NOT_NULL(num);

    Integer position, remaining;
    void* data = GetDirectBufferPointer(buffer, &position, &remaining);
    if (nullptr == data) {
        Logger::E("Linux", "pwrite not a direct buffer");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode outEc;
    ssize_t rc = IO_FAILURE_RETRY(&outEc, ssize_t, pwrite, fd,
                                  reinterpret_cast<char*>(data) + position, remaining, offset);
    if (rc == -1) {
        Logger::E("Linux", "pwrite failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
    baseBuffer->SetPosition(position + rc);
    *num = rc;
    return NOERROR;
}

ECode Linux::Read(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(num);

    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *num = -1;
        return ec;
    }
    if (nullptr == bytes.GetPayload()) {
        *num = 0;
        return NOERROR;
    }

    *num = IO_FAILURE_RETRY(&ec, ssize_t, read, fd, bytes.GetPayload() + byteOffset, byteCount);
    return ec;
}

ECode Linux::Read(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(buffer);
    VALIDATE_NOT_NULL(num);

    Integer position, remaining;
    void* data = GetDirectBufferPointer(buffer, &position, &remaining);
    if (nullptr == data) {
        Logger::E("Linux", "read not a direct buffer");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode outEc;
    ssize_t rc = IO_FAILURE_RETRY(&outEc, ssize_t, read, fd,
                                  reinterpret_cast<char*>(data) + position, remaining);
    if (rc == -1) {
        Logger::E("Linux", "read failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
    baseBuffer->SetPosition(position + rc);
    *num = rc;
    return NOERROR;
}

ECode Linux::Readlink(
    /* [in] */ const String& path,
    /* [out] */ String* link)
{
    VALIDATE_NOT_NULL(link);

    // readlink reads the path itself rather than answering that it was given
    // nothing, and so does the interceptor a sanitizer puts in front of it: a
    // path that is nothing has to be refused here, or it takes the caller's
    // process with it. (The rest of the calls of this file that take a path
    // answer EFAULT for it instead - they are answered, but not refused.)
    if (path.IsNull()) {
        Logger::E("Linux", "readlink called with no path");
        *link = nullptr;
        return E_POINTER_NULL_EXCEPTION;
    }

    char buf[PATH_MAX];
    ssize_t len = TEMP_FAILURE_RETRY(readlink(path.string(), buf, sizeof(buf) - 1));
    if (len == -1) {
        Logger::E("Linux", "readlink failed, reason is: %s", strerror(errno));
        *link = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    buf[len] = '\0';
    *link = String(buf);
    return NOERROR;
}

ECode Linux::Realpath(
    /* [in] */ const String& path,
    /* [out] */ String* realpath)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(realpath);

    char* resolved = ::realpath(path.string(), nullptr);
    if (nullptr == resolved) {
        Logger::E("Linux", "realpath failed, reason is: %s", strerror(errno));
        *realpath = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *realpath = String(resolved);
    free(resolved);
    return NOERROR;
}

ECode Linux::Readv(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<IInterface*>& buffers,
    /* [in, out] */ Array<Integer>& offsets,
    /* [in, out] */ Array<Integer>& byteCounts,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(num);

    Integer bufferCount = buffers.GetLength();
    std::vector<iovec> iovs;
    for (Integer i = 0; i < bufferCount; i++) {
        IByteBuffer* javaBuffer = IByteBuffer::Probe(buffers[i]);
        if (nullptr == javaBuffer) {
            Logger::E("Linux", "readv not a byte buffer");
            *num = -1;
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        IDirectBuffer* directBuffer = IDirectBuffer::Probe(javaBuffer);
        if (nullptr == directBuffer) {
            Logger::E("Linux", "readv not a direct buffer");
            *num = -1;
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        HANDLE addr;
        directBuffer->GetAddress(addr);
        iovec iov = {reinterpret_cast<char*>(addr) + offsets[i],
                     static_cast<size_t>(byteCounts[i])};
        iovs.push_back(iov);
    }

    ECode outEc;
    ssize_t rc =
        IO_FAILURE_RETRY(&outEc, ssize_t, readv, fd, iovs.data(), static_cast<int>(iovs.size()));
    if (rc == -1) {
        Logger::E("Linux", "readv failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    // Now we have to adjust the positions of the buffers.
    ssize_t bytesLeft = rc;
    for (Integer i = 0; i < bufferCount && bytesLeft > 0; i++) {
        Integer byteCount = byteCounts[i];
        if (byteCount == 0) {
            continue;
        }
        if (bytesLeft >= byteCount) {
            offsets[i] = offsets[i] + byteCount;
            byteCounts[i] = 0;
            bytesLeft -= byteCount;
        } else {
            offsets[i] = offsets[i] + static_cast<Integer>(bytesLeft);
            byteCounts[i] = byteCount - static_cast<Integer>(bytesLeft);
            bytesLeft = 0;
        }
    }
    *num = rc;
    return NOERROR;
}

ECode Linux::Recvfrom(
    /* [in] */ IFileDescriptor* fd,
    /* [out] */ Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ IInetSocketAddress* srcAddress,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(num);

    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *num = -1;
        return ec;
    }

    if (nullptr == bytes.GetPayload()) {
        // An empty array: there is nothing to receive into.
        *num = 0;
        return NOERROR;
    }

    sockaddr_storage ss;
    socklen_t sl = sizeof(ss);
    memset(&ss, 0, sizeof(ss));
    sockaddr* src = (nullptr != srcAddress) ? reinterpret_cast<sockaddr*>(&ss) : nullptr;
    socklen_t* srcLength = (nullptr != srcAddress) ? &sl : nullptr;

    ECode outEc;
    ssize_t rc = IO_FAILURE_RETRY(&outEc, ssize_t, recvfrom, fd, bytes.GetPayload() + byteOffset,
                                  byteCount, flags, src, srcLength);
    if (rc == -1) {
        Logger::E("Linux", "recvfrom failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    if (!FillInetSocketAddress(srcAddress, ss)) {
        Logger::E("Linux", "recvfrom invalid source address");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *num = rc;
    return NOERROR;
}

ECode Linux::Recvfrom(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Integer flags,
    /* [in] */ IInetSocketAddress* srcAddress,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(buffer);
    VALIDATE_NOT_NULL(num);

    Integer position, remaining;
    void* data = GetDirectBufferPointer(buffer, &position, &remaining);
    if (nullptr == data) {
        Logger::E("Linux", "recvfrom not a direct buffer");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    sockaddr_storage ss;
    socklen_t sl = sizeof(ss);
    memset(&ss, 0, sizeof(ss));
    sockaddr* src = (nullptr != srcAddress) ? reinterpret_cast<sockaddr*>(&ss) : nullptr;
    socklen_t* srcLength = (nullptr != srcAddress) ? &sl : nullptr;

    ECode outEc;
    ssize_t rc =
        IO_FAILURE_RETRY(&outEc, ssize_t, recvfrom, fd, reinterpret_cast<char*>(data) + position,
                         remaining, flags, src, srcLength);
    if (rc == -1) {
        Logger::E("Linux", "recvfrom failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    if (!FillInetSocketAddress(srcAddress, ss)) {
        Logger::E("Linux", "recvfrom invalid source address");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
    baseBuffer->SetPosition(position + rc);
    *num = rc;
    return NOERROR;
}

ECode Linux::Remove(
    /* [in] */ const String& path)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(remove(path.string())) == -1) {
        Logger::E("Linux", "remove failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Removexattr(
    /* [in] */ const String& path,
    /* [in] */ const String& name)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull() || name.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (removexattr(path.string(), name.string()) < 0) {
        Logger::E("Linux", "removexattr failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Rename(
    /* [in] */ const String& oldPath,
    /* [in] */ const String& newPath)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (oldPath.IsNull() || newPath.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(rename(oldPath.string(), newPath.string())) == -1) {
        Logger::E("Linux", "rename failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);

    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *result = -1;
        return ec;
    }
    if (nullptr == bytes.GetPayload()) {
        *result = 0;
        return NOERROR;
    }

    // A socket that is already connected knows where a datagram goes, and java
    // names no address in that case: nothing is filled in here, so that the
    // datagram goes where the socket is connected rather than to an address
    // made up on its behalf. (A built address would also be of a family the
    // socket may not be: an IPv4 socket answers EAFNOSUPPORT to an IPv6 one.)
    sockaddr_storage ss;
    socklen_t sa_len = 0;
    sockaddr* where = nullptr;
    if (nullptr != inetAddress) {
        if (!InetAddressToSockaddr(inetAddress, port, &ss, &sa_len)) {
            Logger::E("Linux", "sendto invalid address");
            *result = -1;
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        where = reinterpret_cast<sockaddr*>(&ss);
    }

    Integer nfd;
    fd->GetInt(nfd);
    ssize_t rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(sendto(nfd, bytes.GetPayload() + byteOffset, byteCount, flags,
                                       where, sa_len));
    }
    if (rc == -1) {
        Logger::E("Linux", "sendto failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [in] */ Integer flags,
    /* [in] */ ISocketAddress* address,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);

    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *result = -1;
        return ec;
    }
    if (nullptr == bytes.GetPayload()) {
        *result = 0;
        return NOERROR;
    }

    sockaddr_storage ss;
    socklen_t sa_len;
    if (!SocketAddressToSockaddr(address, &ss, &sa_len)) {
        Logger::E("Linux", "sendto invalid socket address");
        *result = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    ssize_t rc;
    {
        AsynchronousCloseMonitor monitor(nfd);
        rc = TEMP_FAILURE_RETRY(sendto(nfd, bytes.GetPayload() + byteOffset, byteCount, flags,
                                       reinterpret_cast<sockaddr*>(&ss), sa_len));
    }
    if (rc == -1) {
        Logger::E("Linux", "sendto failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::Sendto(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ Integer flags,
    /* [in] */ IInetAddress* inetAddress,
    /* [in] */ Integer port,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(buffer);
    VALIDATE_NOT_NULL(result);

    Integer position, remaining;
    void* data = GetDirectBufferPointer(buffer, &position, &remaining);
    if (nullptr == data) {
        Logger::E("Linux", "sendto not a direct buffer");
        *result = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // As in the array version: no address named means the socket is connected
    // and the datagram goes where it is connected.
    sockaddr_storage ss;
    socklen_t sa_len = 0;
    sockaddr* where = nullptr;
    if (nullptr != inetAddress) {
        if (!InetAddressToSockaddr(inetAddress, port, &ss, &sa_len)) {
            Logger::E("Linux", "sendto invalid address");
            *result = -1;
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        where = reinterpret_cast<sockaddr*>(&ss);
    }

    ECode outEc;
    ssize_t rc =
        IO_FAILURE_RETRY(&outEc, ssize_t, sendto, fd, reinterpret_cast<char*>(data) + position,
                         remaining, flags, where, sa_len);
    if (rc == -1) {
        Logger::E("Linux", "sendto failed, reason is: %s", strerror(errno));
        *result = -1;
        return outEc;
    }

    AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
    baseBuffer->SetPosition(position + rc);
    *result = rc;
    return NOERROR;
}

ECode Linux::Sendfile(
    /* [in] */ IFileDescriptor* outFd,
    /* [in] */ IFileDescriptor* inFd,
    /* [in, out] */ Long* inOffset,
    /* [in] */ Long byteCount,
    /* [out] */ Long* result)
{
    VALIDATE_NOT_NULL(outFd);
    VALIDATE_NOT_NULL(inFd);
    VALIDATE_NOT_NULL(result);

    Integer outfd, infd;
    outFd->GetInt(outfd);
    inFd->GetInt(infd);

    off_t offset = 0;
    off_t* offsetPtr = nullptr;
    if (nullptr != inOffset) {
        offset = *inOffset;
        offsetPtr = &offset;
    }

    ssize_t rc = TEMP_FAILURE_RETRY(sendfile(outfd, infd, offsetPtr, byteCount));
    if (rc == -1) {
        Logger::E("Linux", "sendfile failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    if (nullptr != inOffset) {
        *inOffset = offset;
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::Setegid(
    /* [in] */ Integer egid)
{
    if (TEMP_FAILURE_RETRY(setegid(egid)) == -1) {
        Logger::E("Linux", "setegid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setenv(
    /* [in] */ const String& name,
    /* [in] */ const String& value,
    /* [in] */ Boolean overwrite)
{
    if (name.IsNull()) {
        return NOERROR;
    }
    if (value.IsNull()) {
        return NOERROR;
    }
    int rc = setenv(name.string(), value.string(), overwrite);
    if (rc == -1) {
        Logger::E("Linux", "setenv failed, reason is: %s", strerror(errno));
        return E_ERRNO_EXCEPTION;
    }
    return NOERROR;
}

ECode Linux::Seteuid(
    /* [in] */ Integer euid)
{
    if (TEMP_FAILURE_RETRY(seteuid(euid)) == -1) {
        Logger::E("Linux", "seteuid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setgid(
    /* [in] */ Integer gid)
{
    if (TEMP_FAILURE_RETRY(setgid(gid)) == -1) {
        Logger::E("Linux", "setgid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setpgid(
    /* [in] */ Integer pid,
    /* [in] */ Integer pgid)
{
    if (TEMP_FAILURE_RETRY(setpgid(pid, pgid)) == -1) {
        Logger::E("Linux", "setpgid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setregid(
    /* [in] */ Integer rgid,
    /* [in] */ Integer egid)
{
    if (TEMP_FAILURE_RETRY(setregid(rgid, egid)) == -1) {
        Logger::E("Linux", "setregid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setreuid(
    /* [in] */ Integer ruid,
    /* [in] */ Integer euid)
{
    if (TEMP_FAILURE_RETRY(setreuid(ruid, euid)) == -1) {
        Logger::E("Linux", "setreuid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setsid(
    /* [out] */ Integer* sid)
{
    VALIDATE_NOT_NULL(sid);

    int rc = TEMP_FAILURE_RETRY(setsid());
    if (rc == -1) {
        Logger::E("Linux", "setsid failed, reason is: %s", strerror(errno));
        *sid = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    *sid = rc;
    return NOERROR;
}

ECode Linux::SetsockoptByte(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ Integer value)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    Byte byteValue = (Byte)value;
    if (TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &byteValue, sizeof(byteValue))) == -1) {
        Logger::E("Linux", "setsockopt failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptIfreq(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ const String& value)
{
    VALIDATE_NOT_NULL(fd);
    struct ifreq req;
    memset(&req, 0, sizeof(req));
    strncpy(req.ifr_name, value.string(), sizeof(req.ifr_name) - 1);

    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &req, sizeof(req))) == -1) {
        Logger::E("Linux", "setsockopt ifreq failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptInt(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ Integer value)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    int intValue = value;
    if (TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &intValue, sizeof(intValue))) == -1) {
        Logger::E("Linux", "setsockopt failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptIpMreqn(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ Integer value)
{
    VALIDATE_NOT_NULL(fd);
    struct ip_mreqn req;
    memset(&req, 0, sizeof(req));
    req.imr_ifindex = value;

    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &req, sizeof(req))) == -1) {
        Logger::E("Linux", "setsockopt ip_mreqn failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptGroupReq(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ IStructGroupReq* value)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(value);
    struct group_req req;
    memset(&req, 0, sizeof(req));

    Integer grInterface;
    value->GetGrInterface(grInterface);
    req.gr_interface = grInterface;

    // Get the IPv4 or IPv6 multicast address to join or leave.
    AutoPtr<IInetAddress> group;
    value->GetGrGroup(group);
    socklen_t sa_len;
    if (!InetAddressToSockaddr(group, 0, &req.gr_group, &sa_len)) {
        Logger::E("Linux", "setsockopt group_req invalid address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    int rc = TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &req, sizeof(req)));
    if (rc == -1 && errno == EINVAL) {
        // Maybe we're a 32-bit binary talking to a 64-bit kernel?
        // glibc doesn't automatically handle this.
        // http://sourceware.org/bugzilla/show_bug.cgi?id=12080
        struct group_req64 {
            uint32_t gr_interface;
            uint32_t my_padding;
            sockaddr_storage gr_group;
        };
        group_req64 req64;
        req64.gr_interface = req.gr_interface;
        memcpy(&req64.gr_group, &req.gr_group, sizeof(req.gr_group));
        rc = TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &req64, sizeof(req64)));
    }
    if (rc == -1) {
        Logger::E("Linux", "setsockopt group_req failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptGroupSourceReq(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ IStructGroupSourceReq* value)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(value);
    struct group_source_req req;
    memset(&req, 0, sizeof(req));

    Integer gsrInterface;
    value->GetGsrInterface(gsrInterface);
    req.gsr_interface = gsrInterface;

    // Get the IPv4 or IPv6 multicast address to join or leave.
    socklen_t sa_len;
    AutoPtr<IInetAddress> group;
    value->GetGsrGroup(group);
    if (!InetAddressToSockaddr(group, 0, &req.gsr_group, &sa_len)) {
        Logger::E("Linux", "setsockopt group_source_req invalid group address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Get the IPv4 or IPv6 address to add to the filter.
    AutoPtr<IInetAddress> source;
    value->GetGsrSource(source);
    if (!InetAddressToSockaddr(source, 0, &req.gsr_source, &sa_len)) {
        Logger::E("Linux", "setsockopt group_source_req invalid source address");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer nfd;
    fd->GetInt(nfd);
    int rc = TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &req, sizeof(req)));
    if (rc == -1 && errno == EINVAL) {
        // Maybe we're a 32-bit binary talking to a 64-bit kernel?
        // glibc doesn't automatically handle this.
        // http://sourceware.org/bugzilla/show_bug.cgi?id=12080
        struct group_source_req64 {
            uint32_t gsr_interface;
            uint32_t my_padding;
            sockaddr_storage gsr_group;
            sockaddr_storage gsr_source;
        };
        group_source_req64 req64;
        req64.gsr_interface = req.gsr_interface;
        memcpy(&req64.gsr_group, &req.gsr_group, sizeof(req.gsr_group));
        memcpy(&req64.gsr_source, &req.gsr_source, sizeof(req.gsr_source));
        rc = TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &req64, sizeof(req64)));
    }
    if (rc == -1) {
        Logger::E("Linux", "setsockopt group_source_req failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptLinger(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ IStructLinger* value)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(value);

    Integer onoff, ling;
    value->GetOnoff(&onoff);
    value->GetLinger(&ling);

    struct linger l;
    l.l_onoff = onoff;
    l.l_linger = ling;

    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &l, sizeof(l))) == -1) {
        Logger::E("Linux", "setsockopt linger failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::SetsockoptTimeval(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer level,
    /* [in] */ Integer option,
    /* [in] */ IStructTimeval* value)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(value);

    Long sec, usec;
    value->GetSec(&sec);
    value->GetUsec(&usec);

    struct timeval tv;
    tv.tv_sec = sec;
    tv.tv_usec = usec;

    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(setsockopt(nfd, level, option, &tv, sizeof(tv))) == -1) {
        Logger::E("Linux", "setsockopt timeval failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setuid(
    /* [in] */ Integer uid)
{
    if (TEMP_FAILURE_RETRY(setuid(uid)) == -1) {
        Logger::E("Linux", "setuid failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Setxattr(
    /* [in] */ const String& path,
    /* [in] */ const String& name,
    /* [in] */ const Array<Byte>& value,
    /* [in] */ Integer flags)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull() || name.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    int res = setxattr(path.string(), name.string(), value.GetPayload(), value.GetLength(), flags);
    if (res < 0) {
        Logger::E("Linux", "setxattr failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Shutdown(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer how)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(shutdown(nfd, how)) == -1) {
        Logger::E("Linux", "shutdown failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Socket(
    /* [in] */ Integer socketDomain,
    /* [in] */ Integer type,
    /* [in] */ Integer protocol,
    /* [out] */ IFileDescriptor** fd)
{
    VALIDATE_NOT_NULL(fd);

    if (socketDomain == AF_PACKET) {
        // Packet sockets specify the protocol in host byte order.
        protocol = htons(protocol);
    }
    int nfd = TEMP_FAILURE_RETRY(socket(socketDomain, type, protocol));
    if (nfd == -1) {
        Logger::E("Linux", "socket failed, reason is: %s", strerror(errno));
        *fd = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CFileDescriptor::New(nfd, IID_IFileDescriptor, (IInterface**)fd);
}

ECode Linux::Socketpair(
    /* [in] */ Integer socketDomain,
    /* [in] */ Integer type,
    /* [in] */ Integer protocol,
    /* [in] */ IFileDescriptor* fd1,
    /* [in] */ IFileDescriptor* fd2)
{
    VALIDATE_NOT_NULL(fd1);
    VALIDATE_NOT_NULL(fd2);
    int fds[2];
    if (TEMP_FAILURE_RETRY(socketpair(socketDomain, type, protocol, fds)) == -1) {
        Logger::E("Linux", "socketpair failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    fd1->SetInt(fds[0]);
    fd2->SetInt(fds[1]);
    return NOERROR;
}

ECode Linux::Stat(
    /* [in] */ const String& path,
    /* [out] */ IStructStat** stat)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(stat);

    struct stat64 sb;
    int rc = TEMP_FAILURE_RETRY(stat64(path.string(), &sb));
    if (rc == -1) {
        Logger::E("Linux", "stat failed, reason is: %s", strerror(errno));
        *stat = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructStat::New(sb.st_dev, sb.st_ino, sb.st_mode, sb.st_nlink, sb.st_uid, sb.st_gid,
                            sb.st_rdev, sb.st_size, sb.st_atime, sb.st_mtime, sb.st_ctime,
                            sb.st_blksize, sb.st_blocks, IID_IStructStat, (IInterface**)stat);
}

ECode Linux::StatVfs(
    /* [in] */ const String& path,
    /* [out] */ IStructStatVfs** statfs)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (path.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    VALIDATE_NOT_NULL(statfs);

    struct statvfs sb;
    int rc = TEMP_FAILURE_RETRY(statvfs(path.string(), &sb));
    if (rc == -1) {
        Logger::E("Linux", "statvfs failed, reason is: %s", strerror(errno));
        *statfs = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructStatVfs::New(sb.f_bsize, sb.f_frsize, sb.f_blocks, sb.f_bfree, sb.f_bavail,
                               sb.f_files, sb.f_ffree, sb.f_favail, sb.f_fsid, sb.f_flag,
                               sb.f_namemax, IID_IStructStatVfs, (IInterface**)statfs);
}

ECode Linux::Strerror(
    /* [in] */ Integer errnum,
    /* [out] */ String* strerr)
{
    VALIDATE_NOT_NULL(strerr);

    char buf[256];
    buf[0] = '\0';
    const char* msg = strerror_r(errnum, buf, sizeof(buf));
    *strerr = String(nullptr != msg ? msg : buf);
    return NOERROR;
}

ECode Linux::Strsignal(
    /* [in] */ Integer signal,
    /* [out] */ String* strSignal)
{
    VALIDATE_NOT_NULL(strSignal);

    *strSignal = strsignal(signal);
    return NOERROR;
}

ECode Linux::Symlink(
    /* [in] */ const String& oldPath,
    /* [in] */ const String& newPath)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (oldPath.IsNull() || newPath.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (TEMP_FAILURE_RETRY(symlink(oldPath.string(), newPath.string())) == -1) {
        Logger::E("Linux", "symlink failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Sysconf(
    /* [in] */ Integer name,
    /* [out] */ Long* result)
{
    VALIDATE_NOT_NULL(result);

    // Since -1 is a valid result from sysconf(3), detecting failure is a little more awkward.
    errno = 0;
    *result = sysconf(name);
    if (*result == -1ll && errno == EINVAL) {
        return jing::system::E_ERRNO_EXCEPTION;
    }
    return NOERROR;
}

ECode Linux::Tcdrain(
    /* [in] */ IFileDescriptor* fd)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(tcdrain(nfd)) == -1) {
        Logger::E("Linux", "tcdrain failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Tcsendbreak(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Integer duration)
{
    VALIDATE_NOT_NULL(fd);
    Integer nfd;
    fd->GetInt(nfd);
    if (TEMP_FAILURE_RETRY(tcsendbreak(nfd, duration)) == -1) {
        Logger::E("Linux", "tcsendbreak failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Umask(
    /* [in] */ Integer mask,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(result);

    *result = umask(mask);
    return NOERROR;
}

ECode Linux::Uname(
    /* [out] */ IStructUtsname** uname)
{
    VALIDATE_NOT_NULL(uname);

    struct utsname buf;
    int rc = ::uname(&buf);
    if (rc == -1) {
        Logger::E("Linux", "uname failed, reason is: %s", strerror(errno));
        *uname = nullptr;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return CStructUtsname::New(buf.sysname, buf.nodename, buf.release, buf.version, buf.machine,
                               IID_IStructUtsname, (IInterface**)uname);
}

ECode Linux::Unlink(
    /* [in] */ const String& pathname)
{
    // These calls read the name themselves rather than answering that they were
    // given nothing: java refuses a path that is nothing with a
    // NullPointerException, and so is it refused here.
    if (pathname.IsNull()) {
        return E_POINTER_NULL_EXCEPTION;
    }

    if (unlink(pathname.string()) == -1) {
        Logger::E("Linux", "unlink failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Unsetenv(
    /* [in] */ const String& name)
{
    if (unsetenv(name.string()) == -1) {
        Logger::E("Linux", "unsetenv failed, reason is: %s", strerror(errno));
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    return NOERROR;
}

ECode Linux::Waitpid(
    /* [in] */ Integer pid,
    /* [in, out] */ Integer* status,
    /* [in] */ Integer options,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(result);

    int wstatus = 0;
    int rc = TEMP_FAILURE_RETRY(waitpid(pid, &wstatus, options));
    if (rc == -1) {
        Logger::E("Linux", "waitpid failed, reason is: %s", strerror(errno));
        *result = -1;
        return MAKE_LIBC_ECODE_ERRNO(E_ERRNO_EXCEPTION >> 8);
    }
    if (nullptr != status) {
        *status = wstatus;
    }
    *result = rc;
    return NOERROR;
}

ECode Linux::Write(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer byteOffset,
    /* [in] */ Integer byteCount,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    // The array goes to the kernel exactly as it is handed over here, so
    // these bounds are all that stands between a caller passing a wild
    // offset or count and an access outside of the array.
    ECode ec = como::util::Arrays::CheckOffsetAndCount(bytes.GetLength(), byteOffset, byteCount);
    if (FAILED(ec)) {
        *num = -1;
        return ec;
    }
    if (nullptr == bytes.GetPayload()) {
        *num = 0;
        return NOERROR;
    }

    *num = IO_FAILURE_RETRY(&ec, ssize_t, write, fd, bytes.GetPayload() + byteOffset, byteCount);
    return ec;
}

ECode Linux::Write(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ IByteBuffer* buffer,
    /* [out] */ Integer* num)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(buffer);
    VALIDATE_NOT_NULL(num);

    Integer position, remaining;
    void* data = GetDirectBufferPointer(buffer, &position, &remaining);
    if (nullptr == data) {
        Logger::E("Linux", "write not a direct buffer");
        *num = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode outEc;
    ssize_t rc = IO_FAILURE_RETRY(&outEc, ssize_t, write, fd,
                                  reinterpret_cast<char*>(data) + position, remaining);
    if (rc == -1) {
        Logger::E("Linux", "write failed, reason is: %s", strerror(errno));
        *num = -1;
        return outEc;
    }

    AutoPtr<IBuffer> baseBuffer = IBuffer::Probe(buffer);
    baseBuffer->SetPosition(position + rc);
    *num = rc;
    return NOERROR;
}

ECode Linux::Writev(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const Array<IInterface*>& buffers,
    /* [in] */ const Array<Integer>& offsets,
    /* [in] */ const Array<Integer>& byteCounts,
    /* [out] */ Integer* result)
{
    VALIDATE_NOT_NULL(fd);
    VALIDATE_NOT_NULL(result);

    Integer bufferCount = buffers.GetLength();
    std::vector<iovec> iovs;
    for (Integer i = 0; i < bufferCount; i++) {
        IByteBuffer* javaBuffer = IByteBuffer::Probe(buffers[i]);
        if (nullptr == javaBuffer) {
            Logger::E("Linux", "writev not a byte buffer");
            *result = -1;
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        IDirectBuffer* directBuffer = IDirectBuffer::Probe(javaBuffer);
        if (nullptr == directBuffer) {
            Logger::E("Linux", "writev not a direct buffer");
            *result = -1;
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        HANDLE addr;
        directBuffer->GetAddress(addr);
        iovec iov = {reinterpret_cast<char*>(addr) + offsets[i],
                     static_cast<size_t>(byteCounts[i])};
        iovs.push_back(iov);
    }

    ECode outEc;
    ssize_t rc =
        IO_FAILURE_RETRY(&outEc, ssize_t, writev, fd, iovs.data(), static_cast<int>(iovs.size()));
    if (rc == -1) {
        Logger::E("Linux", "writev failed, reason is: %s", strerror(errno));
        *result = -1;
        return outEc;
    }
    *result = rc;
    return NOERROR;
}

}  // namespace io
}  // namespace libcore
