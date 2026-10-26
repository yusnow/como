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

/**
 * What the bridge between java.io/java.net and the system calls answers.
 *
 * Two things are kept in view here. The first is the window handed to a reading
 * or a writing: it is checked before anything is asked of the system, so that a
 * window that is not over the body of bytes is refused as a window, and not as
 * a socket that failed - a caller told the wrong thing about why it failed
 * cannot repair what it handed over.
 *
 * The second is what a call that answers failure leaves behind. A caller that
 * was told an open failed holds no descriptor to close, and the descriptor that
 * was opened to find out that the open failed is nobody else's to close, so it
 * has to be closed before the failure is answered. That one is counted rather
 * than read: how many descriptors this process holds is asked of the system
 * itself, before and after.
 */
#include "como.core.IBoolean.h"
#include "como.core.IInteger.h"
#include "como.io.IFileDescriptor.h"
#include "como.net.CInetAddress.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
#include "libcore.io.CIoBridge.h"
#include "libcore.io.IIoBridge.h"
#include "libcore.io.ISocketOptions.h"
#include <comoobj.h>
#include <comosp.h>
#include <como/core/CoreUtils.h>
#include <dirent.h>
#include <gtest/gtest.h>
#include <unistd.h>
#include <cstring>

using como::Array;
using como::AutoPtr;
using como::IInterface;
using como::String;
using como::core::CoreUtils;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::IBoolean;
using como::core::IInteger;
using como::io::E_FILE_NOT_FOUND_EXCEPTION;
using como::io::IFileDescriptor;
using como::net::CInetAddress;
using como::net::E_SOCKET_EXCEPTION;
using como::net::E_SOCKET_TIMEOUT_EXCEPTION;
using como::net::IID_IInetAddress;
using como::net::IInetAddress;
using como::net::IInetSocketAddress;
using libcore::io::CIoBridge;
using libcore::io::IIoBridge;
using libcore::io::IID_IIoBridge;
using libcore::io::ISocketOptions;

namespace {

/** The flags of open(2), so that a case says what it means. */
constexpr Integer OPEN_FOR_READING = 0;              // O_RDONLY
constexpr Integer OPEN_FOR_READING_AND_WRITING = 2;  // O_RDWR

/** The arguments of socket(2). */
constexpr Integer THE_INTERNET_FAMILY = 2;           // AF_INET
constexpr Integer THE_INTERNET_FAMILY_OF_SIX = 10;   // AF_INET6
constexpr Integer A_STREAM_SOCKET = 1;               // SOCK_STREAM
constexpr Integer A_DATAGRAM_SOCKET = 2;             // SOCK_DGRAM

/** The events of poll(2). */
constexpr Integer IS_READABLE = 0x0001;              // POLLIN

/** How many descriptors of its own a case that counts them may use. */
constexpr Integer DESCRIPTORS_TO_TRY = 32;

/** The port that means "the system picks one". */
constexpr Integer ANY_PORT = 0;

/** How long a case waits for something it has every reason to expect. */
constexpr Integer A_MOMENT_IN_MILLISECONDS = 1000;

AutoPtr<IIoBridge> NewBridge()
{
    AutoPtr<IIoBridge> bridge;
    EXPECT_EQ(NOERROR, CIoBridge::New(IID_IIoBridge, (IInterface**)&bridge));
    return bridge;
}

/** The bytes of the address 127.0.0.1, a byte being a signed value here. */
Array<Byte> LoopbackBytes()
{
    Array<Byte> bytes(4);
    bytes.Set(0, 127);
    bytes.Set(1, 0);
    bytes.Set(2, 0);
    bytes.Set(3, 1);
    return bytes;
}

AutoPtr<IInetAddress> NewLoopback()
{
    AutoPtr<IInetAddress> loopback;
    EXPECT_EQ(NOERROR, CInetAddress::New(LoopbackBytes(), THE_INTERNET_FAMILY,
            String("localhost"), IID_IInetAddress, (IInterface**)&loopback));
    return loopback;
}

/** A body of bytes of the given length, every byte of it telling where it is. */
Array<Byte> NewBody(
    /* [in] */ Integer length,
    /* [in] */ Byte first = 'a')
{
    Array<Byte> body(length);
    for (Integer i = 0; i < length; i++) {
        body.Set(i, (Byte)(first + i));
    }
    return body;
}

/**
 * How many descriptors this process holds open, as the system counts them.
 * The directory stream the count is taken through is one of them, so the number
 * is not the answer to "how many files are open", only a number that has to
 * come back the same after descriptors have been taken and given back.
 */
Integer HowManyDescriptorsAreOpen()
{
    DIR* directory = opendir("/proc/self/fd");
    if (nullptr == directory) {
        return -1;
    }
    Integer count = 0;
    struct dirent* entry;
    while (nullptr != (entry = readdir(directory))) {
        if (0 == strcmp(entry->d_name, ".") || 0 == strcmp(entry->d_name, "..")) {
            continue;
        }
        count++;
    }
    closedir(directory);
    return count;
}

/**
 * A file of its own, holding the given bytes, made where the system puts
 * temporary files, and taken away again when the case is done with it.
 */
class SomeFile
{
public:
    explicit SomeFile(
        /* [in] */ const char* body)
    {
        char path[] = "/tmp/comoIoBridgeFileXXXXXX";
        int fd = mkstemp(path);
        if (fd < 0) {
            return;
        }
        size_t length = strlen(body);
        if (length > 0 && (size_t)write(fd, body, length) != length) {
            close(fd);
            return;
        }
        close(fd);
        mPath = String(path);
    }

    ~SomeFile()
    {
        if (!mPath.IsNull()) {
            unlink(mPath.string());
        }
    }

    Boolean IsMade() const
    {
        return !mPath.IsNull();
    }

    const String& Path() const
    {
        return mPath;
    }

private:
    String mPath;
};

/** A directory of its own, taken away again when the case is done with it. */
class SomeDirectory
{
public:
    SomeDirectory()
    {
        char path[] = "/tmp/comoIoBridgeDirXXXXXX";
        if (nullptr == mkdtemp(path)) {
            return;
        }
        mPath = String(path);
    }

    ~SomeDirectory()
    {
        if (!mPath.IsNull()) {
            rmdir(mPath.string());
        }
    }

    Boolean IsMade() const
    {
        return !mPath.IsNull();
    }

    const String& Path() const
    {
        return mPath;
    }

private:
    String mPath;
};

/** What a body of four bytes looks like when it is read whole. */
constexpr Integer WHOLE_BODY = 4;

} // namespace

/**
 * What is opened is what is read, what is written lands where it is said to
 * land, and the end of the file is answered the way java.io answers it.
 */
TEST(IoBridgeTest, TestWhatIsOpenedIsReadWrittenAndClosed)
{
    SomeFile file("abcdefgh");
    ASSERT_TRUE(file.IsMade());

    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, bridge->Open(file.Path(), OPEN_FOR_READING_AND_WRITING, &fd));
    ASSERT_TRUE(fd != nullptr);

    Array<Byte> body(8);
    Integer number = -1;
    ASSERT_EQ(NOERROR, bridge->Read(fd, body, 0, 8, &number));
    EXPECT_EQ(8, number);
    EXPECT_EQ((Byte)'a', body[0]);
    EXPECT_EQ((Byte)'h', body[7]);

    // java.io thinks a read at the end of the file is an error, so it answers
    // -1 where Unix would answer nothing read.
    EXPECT_EQ(NOERROR, bridge->Read(fd, body, 0, 8, &number));
    EXPECT_EQ(-1, number);

    // A reading of nothing reads nothing, and says so.
    EXPECT_EQ(NOERROR, bridge->Read(fd, body, 0, 0, &number));
    EXPECT_EQ(0, number);

    // What is written at the end of the file is what the file holds there.
    Array<Byte> appended = NewBody(3, 'X');
    EXPECT_EQ(NOERROR, bridge->Write(fd, appended, 0, 3));

    // The descriptor is closed through the bridge, which says so by leaving it
    // with no number; asking to close it again is not an error.
    Boolean valid = true;
    EXPECT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(fd));
    EXPECT_EQ(NOERROR, fd->Valid(valid));
    EXPECT_FALSE(valid);
    EXPECT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(fd));
    EXPECT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(nullptr));

    // What was written is there for whoever opens the file next.
    AutoPtr<IFileDescriptor> reopened;
    ASSERT_EQ(NOERROR, bridge->Open(file.Path(), OPEN_FOR_READING, &reopened));
    Array<Byte> all(11);
    ASSERT_EQ(NOERROR, bridge->Read(reopened, all, 0, 11, &number));
    EXPECT_EQ(11, number);
    EXPECT_EQ((Byte)'a', all[0]);
    EXPECT_EQ((Byte)'h', all[7]);
    EXPECT_EQ((Byte)'X', all[8]);
    EXPECT_EQ((Byte)'Z', all[10]);
    EXPECT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(reopened));
}

/**
 * A path that names nothing and a path that is nothing but no bytes are both
 * refused, and neither leaves a descriptor in the caller's hands.
 */
TEST(IoBridgeTest, TestAPathThatNamesNothingIsRefused)
{
    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    AutoPtr<IFileDescriptor> fd;
    EXPECT_NE(NOERROR, bridge->Open(
            String("/tmp/como-no-such-file-for-the-bridge"), OPEN_FOR_READING, &fd));
    EXPECT_TRUE(fd == nullptr);

    EXPECT_NE(NOERROR, bridge->Open(String(""), OPEN_FOR_READING, &fd));
    EXPECT_TRUE(fd == nullptr);
}

/**
 * java.io refuses to open a directory even for reading, and the descriptor that
 * was opened to find that out is closed before the refusal is answered: a
 * caller told that the open failed holds nothing to close, so nothing else is
 * going to close it.
 */
TEST(IoBridgeTest, TestADirectoryIsRefusedAndNoDescriptorIsLeftOpen)
{
    SomeDirectory directory;
    ASSERT_TRUE(directory.IsMade());

    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    Integer before = HowManyDescriptorsAreOpen();
    ASSERT_GE(before, 0);

    AutoPtr<IFileDescriptor> fd;
    for (Integer i = 0; i < DESCRIPTORS_TO_TRY; i++) {
        ECode ec = bridge->Open(directory.Path(), OPEN_FOR_READING, &fd);
        EXPECT_EQ(E_FILE_NOT_FOUND_EXCEPTION, ec);
        EXPECT_TRUE(fd == nullptr);
        fd = nullptr;
    }

    // One descriptor per attempt that was not closed is one descriptor more
    // than the process held before.
    Integer after = HowManyDescriptorsAreOpen();
    EXPECT_EQ(before, after);
}

/**
 * A window that is not over the body of bytes is refused as a window, before
 * any of it reaches the system: a reading, a writing, a sending and a receiving
 * alike. What is refused is a window, so the answer is the one java.io gives
 * for a window, not the one it gives for a socket that failed.
 */
TEST(IoBridgeTest, TestAWindowThatIsNotOverTheBodyIsRefused)
{
    SomeFile file("abcd");
    ASSERT_TRUE(file.IsMade());

    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, bridge->Open(file.Path(), OPEN_FOR_READING_AND_WRITING, &fd));
    ASSERT_TRUE(fd != nullptr);

    AutoPtr<IInetAddress> loopback = NewLoopback();
    ASSERT_TRUE(loopback != nullptr);

    // A window that begins before the body, one that runs past its end, and one
    // that begins at or past it.
    const Integer offsets[] = { -1, 0, 3, 4, 5 };
    const Integer counts[] = { 1, WHOLE_BODY + 1, 2, 1, 1 };
    const Integer windowCount = sizeof(offsets) / sizeof(offsets[0]);

    Array<Byte> body(WHOLE_BODY);
    Integer number = 0;
    for (Integer i = 0; i < windowCount; i++) {
        Integer offset = offsets[i];
        Integer count = counts[i];

        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                bridge->Read(fd, body, offset, count, &number));
        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                bridge->Write(fd, body, offset, count));
        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                bridge->Recvfrom(true, fd, body, offset, count, 0, nullptr, false, &number));
        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                bridge->Sendto(fd, body, offset, count, 0, nullptr, ANY_PORT, &number));
        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                bridge->Sendto(fd, body, offset, count, 0, loopback, ANY_PORT, &number));
    }

    // The body itself, read whole, is not one of those windows.
    EXPECT_EQ(NOERROR, bridge->Read(fd, body, 0, WHOLE_BODY, &number));
    EXPECT_EQ(WHOLE_BODY, number);

    EXPECT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(fd));
}

/**
 * What one socket sends to another is what the other receives, and the two
 * sockets are made, bound and named through the bridge. The datagram is also
 * waited for, and what is waited for is counted before it is taken.
 */
TEST(IoBridgeTest, TestWhatIsSentToASocketIsReceivedByAnother)
{
    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    AutoPtr<IInetAddress> loopback = NewLoopback();
    ASSERT_TRUE(loopback != nullptr);

    AutoPtr<IFileDescriptor> receiver;
    ASSERT_EQ(NOERROR, bridge->Socket(
            THE_INTERNET_FAMILY, A_DATAGRAM_SOCKET, 0, &receiver));
    ASSERT_TRUE(receiver != nullptr);
    ASSERT_EQ(NOERROR, bridge->Bind(receiver, loopback, ANY_PORT));

    // The socket says which port it was given, and it is the address it was
    // bound to.
    AutoPtr<IInetSocketAddress> where;
    ASSERT_EQ(NOERROR, bridge->GetLocalInetSocketAddress(receiver, &where));
    ASSERT_TRUE(where != nullptr);
    Integer port = 0;
    ASSERT_EQ(NOERROR, where->GetPort(port));
    EXPECT_GT(port, ANY_PORT);
    AutoPtr<IInetAddress> boundTo;
    ASSERT_EQ(NOERROR, where->GetAddress(boundTo));
    ASSERT_TRUE(boundTo != nullptr);

    AutoPtr<IFileDescriptor> sender;
    ASSERT_EQ(NOERROR, bridge->Socket(
            THE_INTERNET_FAMILY, A_DATAGRAM_SOCKET, 0, &sender));
    ASSERT_TRUE(sender != nullptr);

    // Nothing has been sent yet, so waiting for something to read times out.
    EXPECT_EQ(E_SOCKET_TIMEOUT_EXCEPTION, bridge->Poll(receiver, IS_READABLE, 10));

    Array<Byte> sent = NewBody(5, 'h');
    Integer written = -1;
    ASSERT_EQ(NOERROR, bridge->Sendto(
            sender, sent, 0, 5, 0, loopback, port, &written));
    EXPECT_EQ(5, written);

    // What is waiting to be read is exactly the datagram that was sent.
    Integer available = -1;
    ASSERT_EQ(NOERROR, bridge->Available(receiver, &available));
    EXPECT_EQ(5, available);

    ASSERT_EQ(NOERROR, bridge->Poll(receiver, IS_READABLE, A_MOMENT_IN_MILLISECONDS));

    Array<Byte> received(16);
    Integer got = -1;
    ASSERT_EQ(NOERROR, bridge->Recvfrom(
            true, receiver, received, 0, 16, 0, nullptr, false, &got));
    EXPECT_EQ(5, got);
    EXPECT_EQ((Byte)'h', received[0]);
    EXPECT_EQ((Byte)'l', received[4]);

    ASSERT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(sender));
    ASSERT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(receiver));
}

/**
 * A socket that has been connected to where another one waits says so, and a
 * datagram handed over without saying where it is going goes there.
 */
TEST(IoBridgeTest, TestASocketThatIsConnectedSaysSo)
{
    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    AutoPtr<IInetAddress> loopback = NewLoopback();
    ASSERT_TRUE(loopback != nullptr);

    AutoPtr<IFileDescriptor> receiver;
    ASSERT_EQ(NOERROR, bridge->Socket(THE_INTERNET_FAMILY, A_DATAGRAM_SOCKET, 0, &receiver));
    ASSERT_EQ(NOERROR, bridge->Bind(receiver, loopback, ANY_PORT));

    AutoPtr<IInetSocketAddress> where;
    ASSERT_EQ(NOERROR, bridge->GetLocalInetSocketAddress(receiver, &where));
    Integer port = 0;
    ASSERT_EQ(NOERROR, where->GetPort(port));

    AutoPtr<IFileDescriptor> sender;
    ASSERT_EQ(NOERROR, bridge->Socket(THE_INTERNET_FAMILY, A_DATAGRAM_SOCKET, 0, &sender));

    // A connect with a timeout is the one that goes around the loop of
    // poll(2); a datagram socket connects without waiting.
    ASSERT_EQ(NOERROR, bridge->Connect(sender, loopback, port, A_MOMENT_IN_MILLISECONDS));

    Boolean connected = false;
    ASSERT_EQ(NOERROR, bridge->IsConnected(sender, loopback, port,
            A_MOMENT_IN_MILLISECONDS, A_MOMENT_IN_MILLISECONDS, connected));
    EXPECT_TRUE(connected);

    // No address of where it goes: it goes where the socket is connected.
    Array<Byte> sent = NewBody(3, 'p');
    Integer written = -1;
    ASSERT_EQ(NOERROR, bridge->Sendto(sender, sent, 0, 3, 0, nullptr, ANY_PORT, &written));
    EXPECT_EQ(3, written);

    ASSERT_EQ(NOERROR, bridge->Poll(receiver, IS_READABLE, A_MOMENT_IN_MILLISECONDS));
    Array<Byte> received(8);
    Integer got = -1;
    ASSERT_EQ(NOERROR, bridge->Recvfrom(
            true, receiver, received, 0, 8, 0, nullptr, false, &got));
    EXPECT_EQ(3, got);
    EXPECT_EQ((Byte)'p', received[0]);

    ASSERT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(sender));
    ASSERT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(receiver));
}

/**
 * What is set on a socket is what the socket says when it is asked, for the
 * options java.net papers over: the timeout in milliseconds, the yes or no
 * ones, the one the system call states the other way round, and the linger
 * time which is a number when it is on and a no when it is off.
 */
TEST(IoBridgeTest, TestASocketOptionIsWhatWasSet)
{
    AutoPtr<IIoBridge> bridge = NewBridge();
    ASSERT_TRUE(bridge != nullptr);

    // The multicast options are set on both families at once - java.net always
    // sets the IPv4 and the IPv6 form to the same value, and reads the IPv6 one
    // back - so the socket has to be one that takes both. An IPv6 socket does,
    // and it is what the sockets java.net makes are: an IPv4 socket answers
    // ENOPROTOOPT to the IPv6 form, which is a property of the kernel and not
    // of this bridge.
    AutoPtr<IFileDescriptor> socket;
    ASSERT_EQ(NOERROR, bridge->Socket(THE_INTERNET_FAMILY_OF_SIX, A_DATAGRAM_SOCKET, 0, &socket));
    ASSERT_TRUE(socket != nullptr);

    AutoPtr<IInterface> value;

    // SO_TIMEOUT is a number of milliseconds.
    AutoPtr<IInteger> millis = CoreUtils::Box(1500);
    ASSERT_EQ(NOERROR, bridge->SetSocketOption(
            socket, ISocketOptions::SO_TIMEOUT_, (IInterface*)millis.Get()));
    ASSERT_EQ(NOERROR, bridge->GetSocketOption(socket, ISocketOptions::SO_TIMEOUT_, &value));
    AutoPtr<IInteger> readMillis = IInteger::Probe(value);
    ASSERT_TRUE(readMillis != nullptr);
    EXPECT_EQ(1500, CoreUtils::Unbox(readMillis));

    // SO_BROADCAST is a yes or no.
    AutoPtr<IBoolean> yes = CoreUtils::Box((Boolean)true);
    ASSERT_EQ(NOERROR, bridge->SetSocketOption(
            socket, ISocketOptions::SO_BROADCAST_, (IInterface*)yes.Get()));
    ASSERT_EQ(NOERROR, bridge->GetSocketOption(socket, ISocketOptions::SO_BROADCAST_, &value));
    AutoPtr<IBoolean> broadcast = IBoolean::Probe(value);
    ASSERT_TRUE(broadcast != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(broadcast));

    // IP_MULTICAST_LOOP is stated the other way round by the system call, so it
    // is turned over on the way in and on the way out.
    ASSERT_EQ(NOERROR, bridge->SetSocketOption(
            socket, ISocketOptions::IP_MULTICAST_LOOP_, (IInterface*)yes.Get()));
    ASSERT_EQ(NOERROR, bridge->GetSocketOption(
            socket, ISocketOptions::IP_MULTICAST_LOOP_, &value));
    AutoPtr<IBoolean> loop = IBoolean::Probe(value);
    ASSERT_TRUE(loop != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(loop));

    // SO_LINGER is a number of seconds while it is on...
    AutoPtr<IInteger> seconds = CoreUtils::Box(5);
    ASSERT_EQ(NOERROR, bridge->SetSocketOption(
            socket, ISocketOptions::SO_LINGER_, (IInterface*)seconds.Get()));
    ASSERT_EQ(NOERROR, bridge->GetSocketOption(socket, ISocketOptions::SO_LINGER_, &value));
    AutoPtr<IInteger> readSeconds = IInteger::Probe(value);
    ASSERT_TRUE(readSeconds != nullptr);
    EXPECT_EQ(5, CoreUtils::Unbox(readSeconds));

    // ...and java.net says "off" with a no rather than with a time of zero.
    AutoPtr<IBoolean> no = CoreUtils::Box((Boolean)false);
    ASSERT_EQ(NOERROR, bridge->SetSocketOption(
            socket, ISocketOptions::SO_LINGER_, (IInterface*)no.Get()));
    ASSERT_EQ(NOERROR, bridge->GetSocketOption(socket, ISocketOptions::SO_LINGER_, &value));
    AutoPtr<IBoolean> linger = IBoolean::Probe(value);
    ASSERT_TRUE(linger != nullptr);
    EXPECT_FALSE(CoreUtils::Unbox(linger));

    // A stream socket takes TCP_NODELAY, and says whether it is on.
    AutoPtr<IFileDescriptor> stream;
    ASSERT_EQ(NOERROR, bridge->Socket(THE_INTERNET_FAMILY, A_STREAM_SOCKET, 0, &stream));
    ASSERT_EQ(NOERROR, bridge->SetSocketOption(
            stream, ISocketOptions::TCP_NODELAY_, (IInterface*)yes.Get()));
    ASSERT_EQ(NOERROR, bridge->GetSocketOption(stream, ISocketOptions::TCP_NODELAY_, &value));
    AutoPtr<IBoolean> nodelay = IBoolean::Probe(value);
    ASSERT_TRUE(nodelay != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(nodelay));

    // An option java.net does not know is refused rather than passed on.
    constexpr Integer NOT_AN_OPTION = 0x7777;
    EXPECT_EQ(E_SOCKET_EXCEPTION,
            bridge->GetSocketOption(socket, NOT_AN_OPTION, &value));
    EXPECT_EQ(E_SOCKET_EXCEPTION,
            bridge->SetSocketOption(socket, NOT_AN_OPTION, (IInterface*)yes.Get()));

    ASSERT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(stream));
    ASSERT_EQ(NOERROR, bridge->CloseAndSignalBlockedThreads(socket));
}
