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

// The channel over a socket of the stream kind, asked for the first time.
// Until this batch the tree had no channel of any kind over a socket (see
// docs §6.156); what is asked here is the core of harmony's
// java/nio/channels/SocketChannelTest, with a raw listening socket for the
// other end.

#include "como.io.CDatagramChannel.h"
#include "como.io.CPipe.h"
#include "como.io.channels.IPipe.h"
#include "como.io.channels.IReadableByteChannel.h"
#include "como.io.channels.IWritableByteChannel.h"
#include "como.io.CServerSocketChannel.h"
#include "como.io.CDatagramChannel.h"
#include "como.io.CPipe.h"
#include "como.io.channels.IPipe.h"
#include "como.io.channels.IReadableByteChannel.h"
#include "como.io.channels.IWritableByteChannel.h"
#include "como.io.CServerSocketChannel.h"
#include "como.io.CSocketChannel.h"
#include "como/io/ByteBufferFactory.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.channels.IDatagramChannel.h"
#include "como.io.CSelector.h"
#include "como.util.IIterator.h"
#include "como.util.ISet.h"
#include "como.io.channels.ISelector.h"
#include "como.io.channels.ISelectionKey.h"
#include "como.io.channels.ISelectableChannel.h"
#include "como.io.channels.IServerSocketChannel.h"
#include "como.io.channels.ISocketChannel.h"
#include "como.net.CInetAddress.h"
#include "como.net.CInetSocketAddress.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
#include <ctime>
#include <thread>
#include <gtest/gtest.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <string>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CSocketChannel;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::ByteBufferFactory;
using como::io::channels::ISocketChannel;
using como::io::channels::IID_ISocketChannel;
using como::io::CServerSocketChannel;
using como::io::CSelector;
using como::io::channels::ISelector;
using como::util::IIterator;
using como::util::ISet;
using como::io::channels::IID_ISelector;
using como::io::channels::ISelectionKey;
using como::io::channels::ISelectableChannel;
using como::io::channels::IServerSocketChannel;
using como::io::channels::IID_IServerSocketChannel;
using como::io::CDatagramChannel;
using como::io::CPipe;
using como::io::channels::IPipe;
using como::io::channels::IID_IPipe;
using como::io::channels::IReadableByteChannel;
using como::io::channels::IWritableByteChannel;
using como::io::channels::IDatagramChannel;
using como::io::channels::IID_IDatagramChannel;
using como::io::CServerSocketChannel;
using como::io::CSelector;
using como::io::channels::ISelector;
using como::util::IIterator;
using como::util::ISet;
using como::io::channels::IID_ISelector;
using como::io::channels::ISelectionKey;
using como::io::channels::ISelectableChannel;
using como::io::channels::IServerSocketChannel;
using como::io::channels::IID_IServerSocketChannel;
using como::io::CDatagramChannel;
using como::io::CPipe;
using como::io::channels::IPipe;
using como::io::channels::IID_IPipe;
using como::io::channels::IReadableByteChannel;
using como::io::channels::IWritableByteChannel;
using como::io::channels::IDatagramChannel;
using como::io::channels::IID_IDatagramChannel;
using como::net::CInetAddress;
using como::net::CInetSocketAddress;
using como::net::IInetAddress;
using como::net::IInetSocketAddress;
using como::net::IID_IInetAddress;
using como::net::IID_IInetSocketAddress;
using como::net::E_CONNECT_EXCEPTION;

namespace {

/** A listening socket of the test's own, on the loopback interface, with the
 * port the system gave it. */
class AListener
{
public:
    ~AListener()
    {
        if (mFd >= 0) {
            close(mFd);
        }
    }

    Boolean Make()
    {
        mFd = socket(AF_INET, SOCK_STREAM, 0);
        if (mFd < 0) {
            return false;
        }
        Integer yes = 1;
        setsockopt(mFd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
        struct sockaddr_in where;
        memset(&where, 0, sizeof(where));
        where.sin_family = AF_INET;
        where.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        where.sin_port = 0;
        if (bind(mFd, (struct sockaddr*)&where, sizeof(where)) < 0) {
            return false;
        }
        socklen_t length = sizeof(where);
        if (getsockname(mFd, (struct sockaddr*)&where, &length) < 0) {
            return false;
        }
        mPort = ntohs(where.sin_port);
        return listen(mFd, 4) == 0;
    }

    /** Takes the other end of one connection, which is what the channel that
     * connects has on its far side. */
    int Accept()
    {
        return accept(mFd, nullptr, nullptr);
    }

    int mFd = -1;
    int mPort = 0;
};

/** The place to connect to: the loopback address and the port given. */
AutoPtr<IInetSocketAddress> ThePlaceAt(int port)
{
    // 127.0.0.1, the address the listener stands on (AF_INET is the family
    // the socket was made in as well).
    Array<Byte> bytes(4);
    bytes[0] = 127;
    bytes[1] = 0;
    bytes[2] = 0;
    bytes[3] = 1;
    AutoPtr<IInetAddress> loopback;
    ECode ec = CInetAddress::New(bytes, AF_INET, String("127.0.0.1"),
            IID_IInetAddress, (IInterface**)&loopback);
    if (FAILED(ec) || loopback == nullptr) {
        return nullptr;
    }
    AutoPtr<IInetSocketAddress> place;
    ec = CInetSocketAddress::New(loopback, port, IID_IInetSocketAddress,
            (IInterface**)&place);
    if (FAILED(ec)) {
        return nullptr;
    }
    return place;
}

AutoPtr<ISocketChannel> AnOpenChannel()
{
    AutoPtr<ISocketChannel> channel;
    if (FAILED(CSocketChannel::New(IID_ISocketChannel, (IInterface**)&channel))) {
        return nullptr;
    }
    return channel;
}

AutoPtr<IByteBuffer> ABufferOf(const char* text)
{
    IByteBuffer* made = nullptr;
    if (FAILED(ByteBufferFactory::Allocate(16, &made)) || nullptr == made) {
        return nullptr;
    }
    AutoPtr<IByteBuffer> buffer = made;
    made->Release();
    Integer filled = 0;
    for (; text[filled] != '\0'; filled++) {
        if (FAILED(buffer->Put((Byte)text[filled]))) {
            return nullptr;
        }
    }
    if (FAILED(IBuffer::Probe(buffer)->SetLimit(filled)) ||
            FAILED(IBuffer::Probe(buffer)->SetPosition(0))) {
        return nullptr;
    }
    return buffer;
}

/** What a buffer holds from its start to its position. */
std::string WrittenIn(IByteBuffer* buffer)
{
    Integer pos = 0;
    IBuffer::Probe(buffer)->GetPosition(pos);
    std::string out;
    for (Integer i = 0; i < pos; i++) {
        Byte b = 0;
        if (FAILED(buffer->Get(i, b))) {
            return "<no byte>";
        }
        out += (char)b;
    }
    return out;
}

}  // namespace

TEST(SocketChannelTest, WhatGoesOverASocketGoesBothWays)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);

    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    // What the channel writes is read at the other end.
    Integer n = -1;
    ASSERT_EQ(NOERROR, channel->Write(ABufferOf("hello").Get(), n));
    EXPECT_EQ(5, n);
    char room[16] = {0};
    ASSERT_EQ(5, (int)read(peer, room, sizeof(room)));
    EXPECT_STREQ("hello", room);

    // And what the other end writes is read at the channel.
    ASSERT_EQ(5, (int)write(peer, "world", 5));
    IByteBuffer* roomy = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(8, &roomy));
    ASSERT_TRUE(roomy != nullptr);
    AutoPtr<IByteBuffer> dst = roomy;
    roomy->Release();
    ASSERT_EQ(NOERROR, channel->Read(dst.Get(), n));
    EXPECT_EQ(5, n);
    EXPECT_STREQ("world", WrittenIn(dst).c_str());
    close(peer);
}

TEST(SocketChannelTest, WhatIsConnectedStandsUntilTheChannelIsClosed)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);

    Boolean connected = true, open = false;
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_FALSE(connected);
    ASSERT_EQ(NOERROR, channel->IsOpen(open));
    EXPECT_TRUE(open);

    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_TRUE(connected);
    // Where the channel stands on its own side is somewhere on the loopback.
    AutoPtr<IInetSocketAddress> local;
    ASSERT_EQ(NOERROR, channel->GetLocalSocketAddress(local));
    ASSERT_TRUE(local != nullptr);
    Integer port = -1;
    ASSERT_EQ(NOERROR, local->GetPort(port));
    EXPECT_LT(0, port);
    EXPECT_NE(listener.mPort, port);

    ASSERT_EQ(NOERROR, channel->Close());
    ASSERT_EQ(NOERROR, channel->IsOpen(open));
    EXPECT_FALSE(open);
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_FALSE(connected);
    // Closing a second time has no effect.
    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, TheOtherEndLettingGoIsAnsweredAsMinusOne)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    close(peer);

    IByteBuffer* roomy = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(4, &roomy));
    ASSERT_TRUE(roomy != nullptr);
    AutoPtr<IByteBuffer> dst = roomy;
    roomy->Release();
    Integer n = 0;
    ASSERT_EQ(NOERROR, channel->Read(dst.Get(), n));
    EXPECT_EQ(-1, n);
}

TEST(SocketChannelTest, WhatCannotBeAskedIsRefused)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    Integer n = -1;
    AutoPtr<IByteBuffer> some = ABufferOf("x");
    ASSERT_TRUE(some != nullptr);

    // What is not there, and what is asked before the socket is connected.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Connect(nullptr));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Read(some.Get(), n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Write(some.Get(), n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Read(nullptr, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Write(nullptr, n));

    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    // Connecting a channel that is connected is refused.
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Connect(place.Get()));

    ASSERT_EQ(NOERROR, channel->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Read(some.Get(), n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Write(some.Get(), n));
    AutoPtr<IInetSocketAddress> local;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->GetLocalSocketAddress(local));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Connect(place.Get()));
    close(peer);
}

TEST(SocketChannelTest, ConnectingWhereNothingListensIsRefused)
{
    // A port that had a listener and no longer does.
    int port = 0;
    {
        AListener listener;
        ASSERT_TRUE(listener.Make());
        port = listener.mPort;
    }
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(port);
    ASSERT_TRUE(place != nullptr);
    // java answers a ConnectException here; the code that stands for it in
    // this tree is E_CONNECT_EXCEPTION.
    EXPECT_EQ(E_CONNECT_EXCEPTION, channel->Connect(place.Get()));
    Boolean connected = true;
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_FALSE(connected);
}

//-------------------------------------------------------------------------
// The channel that waits for connections: what a server does with it and
// what it refuses, the core of harmony's ServerSocketChannelTest.
//-------------------------------------------------------------------------

namespace {

AutoPtr<IServerSocketChannel> AWaitingChannel()
{
    AutoPtr<IServerSocketChannel> channel;
    if (FAILED(CServerSocketChannel::New(IID_IServerSocketChannel,
            (IInterface**)&channel))) {
        return nullptr;
    }
    return channel;
}

/** The place a channel bound to the loopback stands at: 127.0.0.1 and the
 * port it answers with. */
AutoPtr<IInetSocketAddress> WhereItStands(IServerSocketChannel* server)
{
    AutoPtr<IInetSocketAddress> local;
    if (FAILED(server->GetLocalSocketAddress(local))) {
        return nullptr;
    }
    return local;
}

}  // namespace

TEST(ServerSocketChannelTest, AConnectionIsTakenAndBothEndsTalk)
{
    AutoPtr<IServerSocketChannel> server = AWaitingChannel();
    ASSERT_TRUE(server != nullptr);
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, server->Bind(anywhere.Get()));

    AutoPtr<IInetSocketAddress> stands = WhereItStands(server.Get());
    ASSERT_TRUE(stands != nullptr);
    Integer port = 0;
    ASSERT_EQ(NOERROR, stands->GetPort(port));
    ASSERT_LT(0, port);

    // A channel connects, and the connection is taken off the server as a
    // channel of its own.
    AutoPtr<ISocketChannel> client = AnOpenChannel();
    ASSERT_TRUE(client != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(port);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, client->Connect(place.Get()));
    AutoPtr<ISocketChannel> taken;
    ASSERT_EQ(NOERROR, server->Accept(taken));
    ASSERT_TRUE(taken != nullptr);

    // Both ways: what one writes the other reads.
    Integer n = -1;
    ASSERT_EQ(NOERROR, client->Write(ABufferOf("hello").Get(), n));
    EXPECT_EQ(5, n);
    IByteBuffer* roomy = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(8, &roomy));
    ASSERT_TRUE(roomy != nullptr);
    AutoPtr<IByteBuffer> atServer = roomy;
    roomy->Release();
    ASSERT_EQ(NOERROR, taken->Read(atServer.Get(), n));
    EXPECT_EQ(5, n);
    EXPECT_STREQ("hello", WrittenIn(atServer).c_str());

    ASSERT_EQ(NOERROR, taken->Write(ABufferOf("world").Get(), n));
    EXPECT_EQ(5, n);
    IByteBuffer* roomy2 = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(8, &roomy2));
    ASSERT_TRUE(roomy2 != nullptr);
    AutoPtr<IByteBuffer> atClient = roomy2;
    roomy2->Release();
    ASSERT_EQ(NOERROR, client->Read(atClient.Get(), n));
    EXPECT_EQ(5, n);
    EXPECT_STREQ("world", WrittenIn(atClient).c_str());

    ASSERT_EQ(NOERROR, taken->Close());
    ASSERT_EQ(NOERROR, client->Close());
    ASSERT_EQ(NOERROR, server->Close());
}

TEST(ServerSocketChannelTest, WhatCannotBeAskedIsRefused)
{
    AutoPtr<IServerSocketChannel> server = AWaitingChannel();
    ASSERT_TRUE(server != nullptr);
    Boolean open = false;
    ASSERT_EQ(NOERROR, server->IsOpen(open));
    EXPECT_TRUE(open);

    // A socket that stands nowhere answers nowhere and takes no connection.
    AutoPtr<IInetSocketAddress> stands = WhereItStands(server.Get());
    EXPECT_TRUE(stands == nullptr);
    AutoPtr<ISocketChannel> none;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, server->Accept(none));
    EXPECT_TRUE(none == nullptr);

    // What is not there, and binding a server that is bound already.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, server->Bind(nullptr));
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, server->Bind(anywhere.Get()));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, server->Bind(anywhere.Get()));

    // A closed channel takes nothing more.
    ASSERT_EQ(NOERROR, server->Close());
    ASSERT_EQ(NOERROR, server->IsOpen(open));
    EXPECT_FALSE(open);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, server->Accept(none));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, server->Bind(anywhere.Get()));
    // Closing a second time has no effect.
    ASSERT_EQ(NOERROR, server->Close());
}

TEST(ServerSocketChannelTest, TheTakenChannelStandsConnectedAtTheServersSide)
{
    AutoPtr<IServerSocketChannel> server = AWaitingChannel();
    ASSERT_TRUE(server != nullptr);
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, server->Bind(anywhere.Get()));
    AutoPtr<IInetSocketAddress> stands = WhereItStands(server.Get());
    ASSERT_TRUE(stands != nullptr);
    Integer serverPort = 0;
    ASSERT_EQ(NOERROR, stands->GetPort(serverPort));

    AutoPtr<ISocketChannel> client = AnOpenChannel();
    ASSERT_TRUE(client != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(serverPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, client->Connect(place.Get()));
    AutoPtr<ISocketChannel> taken;
    ASSERT_EQ(NOERROR, server->Accept(taken));
    ASSERT_TRUE(taken != nullptr);

    Boolean connected = false;
    ASSERT_EQ(NOERROR, taken->IsConnected(connected));
    EXPECT_TRUE(connected);
    // The taken channel stands at the server's place; the client stands at a
    // place of its own.
    AutoPtr<IInetSocketAddress> takenAt;
    ASSERT_EQ(NOERROR, taken->GetLocalSocketAddress(takenAt));
    ASSERT_TRUE(takenAt != nullptr);
    Integer takenPort = 0;
    ASSERT_EQ(NOERROR, takenAt->GetPort(takenPort));
    EXPECT_EQ(serverPort, takenPort);
    AutoPtr<IInetSocketAddress> clientAt;
    ASSERT_EQ(NOERROR, client->GetLocalSocketAddress(clientAt));
    ASSERT_TRUE(clientAt != nullptr);
    Integer clientPort = 0;
    ASSERT_EQ(NOERROR, clientAt->GetPort(clientPort));
    EXPECT_NE(serverPort, clientPort);

    ASSERT_EQ(NOERROR, taken->Close());
    ASSERT_EQ(NOERROR, client->Close());
    ASSERT_EQ(NOERROR, server->Close());
}


//-------------------------------------------------------------------------
// The channel over a datagram socket: what goes one datagram at a time, each
// with the place it is going to or came from. The core of harmony's
// DatagramChannelTest, over the loopback.
//-------------------------------------------------------------------------

namespace {

AutoPtr<IDatagramChannel> AnOpenDatagramChannel()
{
    AutoPtr<IDatagramChannel> channel;
    if (FAILED(CDatagramChannel::New(IID_IDatagramChannel, (IInterface**)&channel))) {
        return nullptr;
    }
    return channel;
}

/** A datagram channel bound to the loopback at a port the system picks. */
AutoPtr<IDatagramChannel> ABoundDatagramChannel(int& port)
{
    AutoPtr<IDatagramChannel> channel = AnOpenDatagramChannel();
    if (channel == nullptr) {
        return nullptr;
    }
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    if (anywhere == nullptr || FAILED(channel->Bind(anywhere.Get()))) {
        return nullptr;
    }
    AutoPtr<IInetSocketAddress> stands;
    if (FAILED(channel->GetLocalSocketAddress(stands)) || stands == nullptr) {
        return nullptr;
    }
    if (FAILED(stands->GetPort(port))) {
        return nullptr;
    }
    return channel;
}

/** A byte buffer of the capacity given. */
AutoPtr<IByteBuffer> RoomFor(Integer capacity)
{
    IByteBuffer* made = nullptr;
    if (FAILED(ByteBufferFactory::Allocate(capacity, &made)) || nullptr == made) {
        return nullptr;
    }
    AutoPtr<IByteBuffer> buffer = made;
    made->Release();
    return buffer;
}

}  // namespace

TEST(DatagramChannelTest, ADatagramIsSentAndTakenWithThePlaceItCameFrom)
{
    int port = 0;
    AutoPtr<IDatagramChannel> server = ABoundDatagramChannel(port);
    ASSERT_TRUE(server != nullptr);
    ASSERT_LT(0, port);
    AutoPtr<IDatagramChannel> client = AnOpenDatagramChannel();
    ASSERT_TRUE(client != nullptr);

    // What one sends the other takes, together with the place it came from.
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(port);
    ASSERT_TRUE(place != nullptr);
    Integer n = -1;
    AutoPtr<IByteBuffer> toSend = ABufferOf("ping");
    ASSERT_TRUE(toSend != nullptr);
    ASSERT_EQ(NOERROR, client->Send(toSend.Get(), place.Get(), n));
    EXPECT_EQ(4, n);
    // What went over is what the buffer walked past (java moves the source
    // buffer's place by what it sent).
    Integer walked = -1;
    ASSERT_EQ(NOERROR, IBuffer::Probe(toSend.Get())->GetPosition(walked));
    EXPECT_EQ(4, walked);

    AutoPtr<IByteBuffer> atServer = RoomFor(16);
    ASSERT_TRUE(atServer != nullptr);
    AutoPtr<IInetSocketAddress> from;
    ASSERT_EQ(NOERROR, server->Receive(atServer.Get(), from, n));
    EXPECT_EQ(4, n);
    EXPECT_STREQ("ping", WrittenIn(atServer).c_str());
    ASSERT_TRUE(from != nullptr);
    Integer fromPort = 0;
    ASSERT_EQ(NOERROR, from->GetPort(fromPort));
    EXPECT_LT(0, fromPort);
    // A channel that stood nowhere before sending stands somewhere after.
    EXPECT_NE(port, fromPort);

    // And the answer goes back to the place the datagram came from.
    AutoPtr<IByteBuffer> atClient = RoomFor(16);
    ASSERT_TRUE(atClient != nullptr);
    ASSERT_EQ(NOERROR, server->Send(ABufferOf("pong").Get(), from.Get(), n));
    EXPECT_EQ(4, n);
    AutoPtr<IInetSocketAddress> answered;
    ASSERT_EQ(NOERROR, client->Receive(atClient.Get(), answered, n));
    EXPECT_EQ(4, n);
    EXPECT_STREQ("pong", WrittenIn(atClient).c_str());

    ASSERT_EQ(NOERROR, client->Close());
    ASSERT_EQ(NOERROR, server->Close());
}

TEST(DatagramChannelTest, AReceiveWithNoRoomAnswersNothingAndNobody)
{
    int port = 0;
    AutoPtr<IDatagramChannel> server = ABoundDatagramChannel(port);
    ASSERT_TRUE(server != nullptr);
    AutoPtr<IDatagramChannel> client = AnOpenDatagramChannel();
    ASSERT_TRUE(client != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(port);
    ASSERT_TRUE(place != nullptr);
    Integer n = -1;
    ASSERT_EQ(NOERROR, client->Send(ABufferOf("ping").Get(), place.Get(), n));

    // A buffer with no room takes nothing and is told nobody, without the
    // datagram being taken off the socket at all (java says the same).
    AutoPtr<IByteBuffer> noRoom = RoomFor(4);
    ASSERT_TRUE(noRoom != nullptr);
    ASSERT_EQ(NOERROR, IBuffer::Probe(noRoom.Get())->SetLimit(0));
    AutoPtr<IInetSocketAddress> from;
    ASSERT_EQ(NOERROR, server->Receive(noRoom.Get(), from, n));
    EXPECT_EQ(0, n);
    EXPECT_TRUE(from == nullptr);

    // The datagram is still there for the next question.
    AutoPtr<IByteBuffer> atServer = RoomFor(16);
    ASSERT_TRUE(atServer != nullptr);
    ASSERT_EQ(NOERROR, server->Receive(atServer.Get(), from, n));
    EXPECT_EQ(4, n);
    EXPECT_STREQ("ping", WrittenIn(atServer).c_str());
    EXPECT_TRUE(from != nullptr);

    ASSERT_EQ(NOERROR, client->Close());
    ASSERT_EQ(NOERROR, server->Close());
}

TEST(DatagramChannelTest, ADatagramLongerThanTheRoomIsCutDown)
{
    int port = 0;
    AutoPtr<IDatagramChannel> server = ABoundDatagramChannel(port);
    ASSERT_TRUE(server != nullptr);
    AutoPtr<IDatagramChannel> client = AnOpenDatagramChannel();
    ASSERT_TRUE(client != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(port);
    ASSERT_TRUE(place != nullptr);
    Integer n = -1;
    ASSERT_EQ(NOERROR, client->Send(ABufferOf("0123456789").Get(), place.Get(), n));
    EXPECT_EQ(10, n);

    // What does not fit is cut down to the room there is, and the rest of the
    // datagram is let go (java does the same).
    AutoPtr<IByteBuffer> atServer = RoomFor(4);
    ASSERT_TRUE(atServer != nullptr);
    AutoPtr<IInetSocketAddress> from;
    ASSERT_EQ(NOERROR, server->Receive(atServer.Get(), from, n));
    EXPECT_EQ(4, n);
    EXPECT_STREQ("0123", WrittenIn(atServer).c_str());

    ASSERT_EQ(NOERROR, client->Close());
    ASSERT_EQ(NOERROR, server->Close());
}

TEST(DatagramChannelTest, WhatCannotBeAskedIsRefused)
{
    AutoPtr<IDatagramChannel> channel = AnOpenDatagramChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(9);
    ASSERT_TRUE(place != nullptr);
    Integer n = -1;
    AutoPtr<IByteBuffer> some = ABufferOf("x");
    ASSERT_TRUE(some != nullptr);
    AutoPtr<IInetSocketAddress> from;

    // What is not there is refused first.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Send(nullptr, place.Get(), n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Send(some.Get(), nullptr, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Receive(nullptr, from, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Bind(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Connect(nullptr));

    // A place that names no port cannot be sent to (java's
    // UnresolvedAddressException).
    AutoPtr<IInetSocketAddress> unresolved = ThePlaceAt(0);
    ASSERT_TRUE(unresolved != nullptr);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Send(some.Get(), unresolved.Get(), n));

    // A bound channel takes no second binding; a closed one takes nothing.
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, channel->Bind(anywhere.Get()));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Bind(anywhere.Get()));
    ASSERT_EQ(NOERROR, channel->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Send(some.Get(), place.Get(), n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Receive(some.Get(), from, n));
    AutoPtr<IInetSocketAddress> nowhere;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->GetLocalSocketAddress(nowhere));
    // Closing a second time has no effect, and what is open is answered.
    ASSERT_EQ(NOERROR, channel->Close());
    Boolean open = true;
    ASSERT_EQ(NOERROR, channel->IsOpen(open));
    EXPECT_FALSE(open);
}

TEST(DatagramChannelTest, WhereItStandsAndWhereItSends)
{
    AutoPtr<IDatagramChannel> channel = AnOpenDatagramChannel();
    ASSERT_TRUE(channel != nullptr);
    // A socket that stands nowhere answers nowhere, and stands nowhere to
    // send to either.
    AutoPtr<IInetSocketAddress> stands;
    ASSERT_EQ(NOERROR, channel->GetLocalSocketAddress(stands));
    EXPECT_TRUE(stands == nullptr);
    Boolean connected = true;
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_FALSE(connected);

    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, channel->Bind(anywhere.Get()));
    ASSERT_EQ(NOERROR, channel->GetLocalSocketAddress(stands));
    ASSERT_TRUE(stands != nullptr);
    Integer port = 0;
    ASSERT_EQ(NOERROR, stands->GetPort(port));
    EXPECT_LT(0, port);

    // Connecting says where datagrams go by default; it needs no second
    // socket to be there (a datagram socket connects to a place, not to a
    // caller).
    AutoPtr<IInetSocketAddress> peer = ThePlaceAt(port);
    ASSERT_TRUE(peer != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(peer.Get()));
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_TRUE(connected);
    ASSERT_EQ(NOERROR, channel->Close());
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_FALSE(connected);
}


//-------------------------------------------------------------------------
// A pair of channels carrying bytes from one end to the other: harmony's
// PipeTest asks only that the two ends are there and wait; what is asked here
// is what the pair is for - what is written at one end comes out at the
// other, and letting go of the writing end is how the reading end is told.
//-------------------------------------------------------------------------

namespace {

AutoPtr<IPipe> APipe()
{
    AutoPtr<IPipe> pipe;
    if (FAILED(CPipe::New(IID_IPipe, (IInterface**)&pipe))) {
        return nullptr;
    }
    return pipe;
}

}  // namespace

TEST(PipeTest, APipeAnswersTwoEndsThatWait)
{
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));
    ASSERT_TRUE(source != nullptr);
    ASSERT_TRUE(sink != nullptr);
    // The two ends are not the same object, and each answers its own face.
    EXPECT_NE((IInterface*)source.Get(), (IInterface*)sink.Get());
    EXPECT_TRUE(IWritableByteChannel::Probe(source.Get()) == nullptr);
    EXPECT_TRUE(IReadableByteChannel::Probe(sink.Get()) == nullptr);

    Boolean blocking = false, open = false;
    ASSERT_EQ(NOERROR, source->IsBlocking(blocking));
    EXPECT_TRUE(blocking);
    ASSERT_EQ(NOERROR, sink->IsBlocking(blocking));
    EXPECT_TRUE(blocking);
    ASSERT_EQ(NOERROR, source->IsOpen(open));
    EXPECT_TRUE(open);
    ASSERT_EQ(NOERROR, sink->IsOpen(open));
    EXPECT_TRUE(open);

    ASSERT_EQ(NOERROR, source->Close());
    ASSERT_EQ(NOERROR, source->Close());
    ASSERT_EQ(NOERROR, source->IsOpen(open));
    EXPECT_FALSE(open);
    ASSERT_EQ(NOERROR, sink->Close());
}

TEST(PipeTest, WhatIsWrittenAtTheSinkIsReadAtTheSource)
{
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));
    ASSERT_TRUE(source != nullptr && sink != nullptr);

    Integer n = -1;
    ASSERT_EQ(NOERROR, sink->Write(ABufferOf("hello").Get(), n));
    EXPECT_EQ(5, n);

    AutoPtr<IByteBuffer> atSource = RoomFor(16);
    ASSERT_TRUE(atSource != nullptr);
    ASSERT_EQ(NOERROR, source->Read(atSource.Get(), n));
    EXPECT_EQ(5, n);
    EXPECT_STREQ("hello", WrittenIn(atSource).c_str());

    // A buffer with nothing in it writes nothing; one with no room reads
    // nothing, without waiting.
    AutoPtr<IByteBuffer> empty = RoomFor(4);
    ASSERT_TRUE(empty != nullptr);
    // A buffer whose place stands at its limit has nothing left in it.
    ASSERT_EQ(NOERROR, IBuffer::Probe(empty.Get())->SetPosition(4));
    ASSERT_EQ(NOERROR, sink->Write(empty.Get(), n));
    EXPECT_EQ(0, n);
    AutoPtr<IByteBuffer> noRoom = RoomFor(4);
    ASSERT_TRUE(noRoom != nullptr);
    ASSERT_EQ(NOERROR, IBuffer::Probe(noRoom.Get())->SetLimit(0));
    ASSERT_EQ(NOERROR, source->Read(noRoom.Get(), n));
    EXPECT_EQ(0, n);

    ASSERT_EQ(NOERROR, source->Close());
    ASSERT_EQ(NOERROR, sink->Close());
}

TEST(PipeTest, LettingGoOfTheSinkLetsTheSourceKnow)
{
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));
    ASSERT_TRUE(source != nullptr && sink != nullptr);

    Integer n = -1;
    ASSERT_EQ(NOERROR, sink->Write(ABufferOf("bye").Get(), n));
    EXPECT_EQ(3, n);
    ASSERT_EQ(NOERROR, sink->Close());

    // What was written is still there, and then nothing more is coming - the
    // reading end is told so the way java tells it, with -1.
    AutoPtr<IByteBuffer> atSource = RoomFor(8);
    ASSERT_TRUE(atSource != nullptr);
    ASSERT_EQ(NOERROR, source->Read(atSource.Get(), n));
    EXPECT_EQ(3, n);
    EXPECT_STREQ("bye", WrittenIn(atSource).c_str());
    AutoPtr<IByteBuffer> more = RoomFor(8);
    ASSERT_TRUE(more != nullptr);
    ASSERT_EQ(NOERROR, source->Read(more.Get(), n));
    EXPECT_EQ(-1, n);
}

TEST(PipeTest, WhatCannotBeAskedIsRefused)
{
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));
    Integer n = -1;

    // What is not there is refused first.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, source->Read(nullptr, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, sink->Write(nullptr, n));

    // A closed end takes nothing more.
    ASSERT_EQ(NOERROR, source->Close());
    ASSERT_EQ(NOERROR, sink->Close());
    AutoPtr<IByteBuffer> some = RoomFor(4);
    ASSERT_TRUE(some != nullptr);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, source->Read(some.Get(), n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, sink->Write(some.Get(), n));
}


//-------------------------------------------------------------------------
// test_shutdownInput / test_shutdownOutput of harmony's SocketChannelTest:
// one half of the socket is let go of while the other carries on.
//-------------------------------------------------------------------------

TEST(SocketChannelTest, WhatIsShutStaysShutWhileTheOtherHalfCarriesOn)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    // The writing half is let go of: the other end is told that nothing more
    // is coming, once what was written has been taken.
    Integer n = -1;
    ASSERT_EQ(NOERROR, channel->Write(ABufferOf("bye").Get(), n));
    EXPECT_EQ(3, n);
    ASSERT_EQ(NOERROR, channel->ShutdownOutput());
    char room[8] = {0};
    ASSERT_EQ(3, (int)read(peer, room, sizeof(room)));
    EXPECT_STREQ("bye", room);
    EXPECT_EQ(0, (int)read(peer, room, sizeof(room)));

    // And a socket whose writing half is gone takes no more writes, while its
    // reading half still works.
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Write(ABufferOf("more").Get(), n));
    ASSERT_EQ(3, (int)write(peer, "hey", 3));
    AutoPtr<IByteBuffer> atChannel = RoomFor(8);
    ASSERT_TRUE(atChannel != nullptr);
    ASSERT_EQ(NOERROR, channel->Read(atChannel.Get(), n));
    EXPECT_EQ(3, n);
    EXPECT_STREQ("hey", WrittenIn(atChannel).c_str());

    // Shutting the same half twice has no effect.
    EXPECT_EQ(NOERROR, channel->ShutdownOutput());
    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, AChannelThatShutItsReadingHalfReadsNothingMore)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    ASSERT_EQ(NOERROR, channel->ShutdownInput());
    AutoPtr<IByteBuffer> atChannel = RoomFor(8);
    ASSERT_TRUE(atChannel != nullptr);
    Integer n = 0;
    // Nothing more is coming to us: java answers -1 for a socket whose input
    // has been shut down.
    ASSERT_EQ(NOERROR, channel->Read(atChannel.Get(), n));
    EXPECT_EQ(-1, n);

    // The writing half still carries.
    ASSERT_EQ(NOERROR, channel->Write(ABufferOf("on").Get(), n));
    EXPECT_EQ(2, n);
    char room[8] = {0};
    ASSERT_EQ(2, (int)read(peer, room, sizeof(room)));
    EXPECT_STREQ("on", room);

    ASSERT_EQ(NOERROR, channel->ShutdownInput());
    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, WhatCannotBeShutIsRefused)
{
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    // A socket that stands nowhere has no half to let go of.
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->ShutdownInput());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->ShutdownOutput());

    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    ASSERT_EQ(NOERROR, channel->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->ShutdownInput());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->ShutdownOutput());
    close(peer);
}


//-------------------------------------------------------------------------
// test_read_ScatteringByteBuffer / test_write_GatheringByteBuffer of
// harmony's SocketChannelTest: many buffers in one ask.
//-------------------------------------------------------------------------

/** A buffer holding the text given, at the start, of the room given. */
AutoPtr<IByteBuffer> FilledWith(const char* text, Integer capacity)
{
    AutoPtr<IByteBuffer> buffer = RoomFor(capacity);
    if (buffer == nullptr) {
        return nullptr;
    }
    Integer filled = 0;
    for (; text[filled] != '\0'; filled++) {
        if (FAILED(buffer->Put((Byte)text[filled]))) {
            return nullptr;
        }
    }
    if (FAILED(IBuffer::Probe(buffer.Get())->SetLimit(filled)) ||
            FAILED(IBuffer::Probe(buffer.Get())->SetPosition(0))) {
        return nullptr;
    }
    return buffer;
}

TEST(SocketChannelTest, WhatIsGatheredGoesOverInOneAsk)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    AutoPtr<IByteBuffer> first = FilledWith("ab", 8);
    AutoPtr<IByteBuffer> second = FilledWith("cd", 8);
    ASSERT_TRUE(first != nullptr && second != nullptr);
    // Set() takes the count of the slot it fills; a plain store would leave
    // the array letting go of a count it never took when it is destroyed.
    Array<IByteBuffer*> srcs(2);
    srcs.Set(0, first.Get());
    srcs.Set(1, second.Get());

    Integer n = 0;
    ASSERT_EQ(NOERROR, channel->Write(srcs, 0, 2, n));
    EXPECT_EQ(4, n);
    char room[8] = {0};
    ASSERT_EQ(4, (int)read(peer, room, sizeof(room)));
    EXPECT_STREQ("abcd", room);

    // What went over is what each buffer walked past.
    Integer walked = -1;
    ASSERT_EQ(NOERROR, IBuffer::Probe(first.Get())->GetPosition(walked));
    EXPECT_EQ(2, walked);
    ASSERT_EQ(NOERROR, IBuffer::Probe(second.Get())->GetPosition(walked));
    EXPECT_EQ(2, walked);

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, WhatIsScatteredFillsOneBufferAfterAnother)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    ASSERT_EQ(10, (int)write(peer, "abcdefghij", 10));
    // The first buffer takes four, the second the rest: what comes in fills
    // the first before the second is touched.
    AutoPtr<IByteBuffer> first = RoomFor(8);
    AutoPtr<IByteBuffer> second = RoomFor(8);
    ASSERT_TRUE(first != nullptr && second != nullptr);
    ASSERT_EQ(NOERROR, IBuffer::Probe(first.Get())->SetLimit(4));
    Array<IByteBuffer*> dsts(2);
    dsts.Set(0, first.Get());
    dsts.Set(1, second.Get());

    Integer n = 0;
    ASSERT_EQ(NOERROR, channel->Read(dsts, 0, 2, n));
    EXPECT_EQ(10, n);
    EXPECT_STREQ("abcd", WrittenIn(first.Get()).c_str());
    EXPECT_STREQ("efghij", WrittenIn(second.Get()).c_str());

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, WhatCannotBeScatteredOrGatheredIsRefused)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    AutoPtr<IByteBuffer> one = RoomFor(4);
    ASSERT_TRUE(one != nullptr);
    Integer n = -1;
    // A buffer that is not there is refused before anything is read - the
    // first slot is the empty one, so nothing waits.
    Array<IByteBuffer*> none(2);
    none.Set(0, (IByteBuffer*)nullptr);
    none.Set(1, one.Get());
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Read(none, 0, 2, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Write(none, 0, 2, n));

    // A run that is not inside the array is refused before anything is read.
    Array<IByteBuffer*> good(1);
    good.Set(0, one.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Read(good, -1, 1, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Read(good, 0, 2, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Write(good, 1, 1, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Write(good, 0, -1, n));

    /**
     * A run asked for in the widest numbers there are. The place and the
     * number are added together before the sum is compared with the length of
     * the array, and the sum of two numbers this wide does not fit in a signed
     * one: what comes out of adding them is a negative number, which answers
     * that the run is inside the array. java refuses the run whatever the sum
     * would have been.
     */
    const Integer WIDEST = 0x7FFFFFFF;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Read(good, 1, WIDEST, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Write(good, 1, WIDEST, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Read(good, WIDEST, WIDEST, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->Write(good, WIDEST, WIDEST, n));

    // An array that is not there is refused before anything is read, the way
    // java answers a null array of buffers.
    Array<IByteBuffer*> absent;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Read(absent, 0, 0, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Write(absent, 0, 0, n));

    // And a closed channel takes neither.
    ASSERT_EQ(NOERROR, channel->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Read(good, 0, 1, n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Write(good, 0, 1, n));
    close(peer);
}


//-------------------------------------------------------------------------
// test_getTcpNoDelay / test_setTcpNoDelay / test_getKeepAlive /
// test_getReceiveBufferSize / test_getSendBufferSize of harmony's
// SocketChannelTest: the settings of the socket under the channel.
//-------------------------------------------------------------------------

TEST(SocketChannelTest, ASettingIsSetAndReadBack)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    Boolean on = true;
    ASSERT_EQ(NOERROR, channel->GetTcpNoDelay(on));
    EXPECT_FALSE(on);
    ASSERT_EQ(NOERROR, channel->SetTcpNoDelay(true));
    ASSERT_EQ(NOERROR, channel->GetTcpNoDelay(on));
    EXPECT_TRUE(on);
    ASSERT_EQ(NOERROR, channel->SetTcpNoDelay(false));
    ASSERT_EQ(NOERROR, channel->GetTcpNoDelay(on));
    EXPECT_FALSE(on);

    ASSERT_EQ(NOERROR, channel->GetKeepAlive(on));
    EXPECT_FALSE(on);
    ASSERT_EQ(NOERROR, channel->SetKeepAlive(true));
    ASSERT_EQ(NOERROR, channel->GetKeepAlive(on));
    EXPECT_TRUE(on);

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, TheRoomOfASocketIsAtLeastTheSizeAsked)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    // The system is free to answer more room than was asked for (it answers
    // its own bookkeeping on top), never less.
    Integer size = 0;
    ASSERT_EQ(NOERROR, channel->SetReceiveBufferSize(4096));
    ASSERT_EQ(NOERROR, channel->GetReceiveBufferSize(size));
    EXPECT_LE(4096, size);
    ASSERT_EQ(NOERROR, channel->SetSendBufferSize(8192));
    ASSERT_EQ(NOERROR, channel->GetSendBufferSize(size));
    EXPECT_LE(8192, size);

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, WhatIsNotASettingIsRefused)
{
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    // A size of nothing, or less, is not a size.
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(1);
    ASSERT_TRUE(place != nullptr);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->SetReceiveBufferSize(0));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->SetReceiveBufferSize(-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->SetSendBufferSize(0));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, channel->SetSendBufferSize(-1));

    // And a closed channel takes and answers no setting.
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<IInetSocketAddress> where = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(where != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(where.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    ASSERT_EQ(NOERROR, channel->Close());
    Boolean on = false;
    Integer size = 0;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->GetTcpNoDelay(on));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->SetTcpNoDelay(true));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->GetKeepAlive(on));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->SetKeepAlive(true));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->GetReceiveBufferSize(size));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->SetReceiveBufferSize(4096));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->GetSendBufferSize(size));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->SetSendBufferSize(4096));
    close(peer);
}

//-------------------------------------------------------------------------
// test_configureBlocking / test_isBlocking of harmony's SocketChannelTest,
// ServerSocketChannelTest and DatagramChannelTest: a channel that waits
// answers nothing until what it was asked for is there; one that does not
// wait answers what is there now, which for nothing is nothing at all.
//-------------------------------------------------------------------------

namespace {

/** How long a question took, in milliseconds. */
long Took(long startMicros)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (now.tv_sec * 1000000L + now.tv_nsec / 1000L - startMicros) / 1000L;
}

long NowMicros()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000000L + now.tv_nsec / 1000L;
}

}  // namespace

TEST(SocketChannelTest, AChannelThatDoesNotWaitAnswersWhatIsThere)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(channel.Get());
    ASSERT_TRUE(selectable != nullptr);
    Boolean blocking = true;
    ASSERT_EQ(NOERROR, selectable->IsBlocking(blocking));
    EXPECT_TRUE(blocking);
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(false));
    ASSERT_EQ(NOERROR, selectable->IsBlocking(blocking));
    EXPECT_FALSE(blocking);

    // Nothing has been sent: a channel that waits would stay here, and one
    // that does not answers 0 at once.
    AutoPtr<IByteBuffer> room = RoomFor(8);
    ASSERT_TRUE(room != nullptr);
    long start = NowMicros();
    Integer n = -1;
    ASSERT_EQ(NOERROR, channel->Read(room.Get(), n));
    EXPECT_EQ(0, n);
    EXPECT_GE(1000L, Took(start));

    // What is there is answered, without waiting for more.
    ASSERT_EQ(3, (int)write(peer, "hey", 3));
    start = NowMicros();
    n = -1;
    ASSERT_EQ(NOERROR, channel->Read(room.Get(), n));
    EXPECT_EQ(3, n);
    EXPECT_GE(1000L, Took(start));
    EXPECT_STREQ("hey", WrittenIn(room).c_str());

    // And writing still carries, whether it waits or not.
    ASSERT_EQ(NOERROR, channel->Write(ABufferOf("ok").Get(), n));
    EXPECT_EQ(2, n);

    // Waiting again is what the channel was opened as.
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(true));
    ASSERT_EQ(NOERROR, selectable->IsBlocking(blocking));
    EXPECT_TRUE(blocking);

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, AWaitingChannelTakesNoConnectionThatIsNotThere)
{
    AutoPtr<IServerSocketChannel> server = AWaitingChannel();
    ASSERT_TRUE(server != nullptr);
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, server->Bind(anywhere.Get()));

    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(server.Get());
    ASSERT_TRUE(selectable != nullptr);
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(false));
    Boolean blocking = true;
    ASSERT_EQ(NOERROR, selectable->IsBlocking(blocking));
    EXPECT_FALSE(blocking);

    // Nobody has connected: a channel that waits would stay here, and one
    // that does not answers no channel at once (java answers null).
    long start = NowMicros();
    AutoPtr<ISocketChannel> none;
    ASSERT_EQ(NOERROR, server->Accept(none));
    EXPECT_TRUE(none == nullptr);
    EXPECT_GE(1000L, Took(start));

    // A connection that is there is taken all the same.
    AutoPtr<ISocketChannel> client = AnOpenChannel();
    ASSERT_TRUE(client != nullptr);
    AutoPtr<IInetSocketAddress> stands = WhereItStands(server.Get());
    ASSERT_TRUE(stands != nullptr);
    Integer port = 0;
    ASSERT_EQ(NOERROR, stands->GetPort(port));
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(port);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, client->Connect(place.Get()));
    AutoPtr<ISocketChannel> taken;
    ASSERT_EQ(NOERROR, server->Accept(taken));
    ASSERT_TRUE(taken != nullptr);

    ASSERT_EQ(NOERROR, taken->Close());
    ASSERT_EQ(NOERROR, client->Close());
    ASSERT_EQ(NOERROR, server->Close());
}

TEST(SocketChannelTest, ADatagramChannelThatDoesNotWaitReceivesNothing)
{
    AutoPtr<IDatagramChannel> channel = AnOpenDatagramChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> anywhere = ThePlaceAt(0);
    ASSERT_TRUE(anywhere != nullptr);
    ASSERT_EQ(NOERROR, channel->Bind(anywhere.Get()));

    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(channel.Get());
    ASSERT_TRUE(selectable != nullptr);
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(false));
    Boolean blocking = true;
    ASSERT_EQ(NOERROR, selectable->IsBlocking(blocking));
    EXPECT_FALSE(blocking);

    // No datagram has come: a channel that waits would stay here, and one
    // that does not answers nothing at once.
    AutoPtr<IByteBuffer> room = RoomFor(8);
    ASSERT_TRUE(room != nullptr);
    long start = NowMicros();
    AutoPtr<IInetSocketAddress> from;
    Integer received = -1;
    ASSERT_EQ(NOERROR, channel->Receive(room.Get(), from, received));
    EXPECT_EQ(0, received);
    EXPECT_TRUE(from == nullptr);
    EXPECT_GE(1000L, Took(start));

    ASSERT_EQ(NOERROR, channel->Close());
}

TEST(SocketChannelTest, WhatEachChannelCanBeWatchedFor)
{
    // The numbers are java's own: read, write, connect, accept.
    AutoPtr<ISocketChannel> socket = AnOpenChannel();
    ASSERT_TRUE(socket != nullptr);
    AutoPtr<ISelectableChannel> asSelectable = ISelectableChannel::Probe(socket.Get());
    ASSERT_TRUE(asSelectable != nullptr);
    Integer ops = 0;
    ASSERT_EQ(NOERROR, asSelectable->ValidOps(ops));
    EXPECT_EQ(ISelectableChannel::OP_READ | ISelectableChannel::OP_WRITE |
            ISelectableChannel::OP_CONNECT, ops);

    AutoPtr<IServerSocketChannel> server = AWaitingChannel();
    ASSERT_TRUE(server != nullptr);
    AutoPtr<ISelectableChannel> asWaiting = ISelectableChannel::Probe(server.Get());
    ASSERT_TRUE(asWaiting != nullptr);
    ASSERT_EQ(NOERROR, asWaiting->ValidOps(ops));
    EXPECT_EQ(ISelectableChannel::OP_ACCEPT, ops);

    AutoPtr<IDatagramChannel> datagram = AnOpenDatagramChannel();
    ASSERT_TRUE(datagram != nullptr);
    AutoPtr<ISelectableChannel> asDatagram = ISelectableChannel::Probe(datagram.Get());
    ASSERT_TRUE(asDatagram != nullptr);
    ASSERT_EQ(NOERROR, asDatagram->ValidOps(ops));
    EXPECT_EQ(ISelectableChannel::OP_READ | ISelectableChannel::OP_WRITE, ops);

    // A closed channel changes no way of reading, and still answers what it
    // was opened as.
    ASSERT_EQ(NOERROR, socket->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, asSelectable->ConfigureBlocking(false));
    Boolean blocking = false;
    ASSERT_EQ(NOERROR, asSelectable->IsBlocking(blocking));
    EXPECT_TRUE(blocking);

    ASSERT_EQ(NOERROR, server->Close());
    ASSERT_EQ(NOERROR, datagram->Close());
}

//-------------------------------------------------------------------------
// The multiplexer: what is watched is found ready, what waits cannot be
// watched, what was cancelled is no longer watched, and what it holds is
// answered by place. The core of harmony's SelectorTest.
//-------------------------------------------------------------------------

namespace {

AutoPtr<ISelector> AnOpenSelector()
{
    AutoPtr<ISelector> selector;
    if (FAILED(CSelector::New(IID_ISelector, (IInterface**)&selector))) {
        return nullptr;
    }
    return selector;
}

/** A channel over a loopback connection, not waiting, and its peer. */
struct AConnectedPair
{
    AutoPtr<ISocketChannel> mChannel;
    int mPeer = -1;
    AListener mListener;

    Boolean Make()
    {
        if (!mListener.Make()) {
            return false;
        }
        mChannel = AnOpenChannel();
        if (mChannel == nullptr) {
            return false;
        }
        AutoPtr<IInetSocketAddress> place = ThePlaceAt(mListener.mPort);
        if (place == nullptr || FAILED(mChannel->Connect(place.Get()))) {
            return false;
        }
        mPeer = mListener.Accept();
        if (mPeer < 0) {
            return false;
        }
        AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(mChannel.Get());
        if (selectable == nullptr ||
                FAILED(selectable->ConfigureBlocking(false))) {
            return false;
        }
        return true;
    }

    ~AConnectedPair()
    {
        if (mChannel != nullptr) {
            mChannel->Close();
        }
        if (mPeer >= 0) {
            close(mPeer);
        }
    }
};

}  // namespace

TEST(SelectorTest, WhatIsWatchedIsFoundReady)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);

    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));
    ASSERT_TRUE(key != nullptr);
    Integer interest = 0;
    ASSERT_EQ(NOERROR, key->GetInterestOps(interest));
    EXPECT_EQ(ISelectableChannel::OP_READ, interest);

    // Nothing has been sent: the look finds nothing.
    Integer ready = -1;
    ASSERT_EQ(NOERROR, selector->Select(50, ready));
    EXPECT_EQ(0, ready);
    Integer found = 0;
    ASSERT_EQ(NOERROR, key->GetReadyOps(found));
    EXPECT_EQ(0, found);

    // What is sent is what the look finds, and it is found at once.
    ASSERT_EQ(3, (int)write(pair.mPeer, "hey", 3));
    long start = NowMicros();
    ASSERT_EQ(NOERROR, selector->Select(2000, ready));
    EXPECT_EQ(1, ready);
    EXPECT_GE(1000L, Took(start));
    ASSERT_EQ(NOERROR, key->GetReadyOps(found));
    EXPECT_EQ(ISelectableChannel::OP_READ, found);

    // And the channel does read what was found waiting.
    AutoPtr<IByteBuffer> room = RoomFor(8);
    ASSERT_TRUE(room != nullptr);
    Integer n = 0;
    ASSERT_EQ(NOERROR, pair.mChannel->Read(room.Get(), n));
    EXPECT_EQ(3, n);
    EXPECT_STREQ("hey", WrittenIn(room).c_str());

    ASSERT_EQ(NOERROR, selector->Close());
}

TEST(SelectorTest, AChannelThatWaitsCannotBeWatched)
{
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);

    // What a channel cannot do is not something it is watched for.
    AutoPtr<ISelectionKey> key;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            selector->Register(selectable.Get(), ISelectableChannel::OP_ACCEPT, key));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, selector->Register(selectable.Get(), 0, key));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, selector->Register(nullptr, ISelectableChannel::OP_READ, key));
    EXPECT_TRUE(key == nullptr);

    // A channel that waits decides for itself when asked, and a multiplexer
    // decides that for it: java's IllegalBlockingModeException.
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(true));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION,
            selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(false));
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));
    ASSERT_TRUE(key != nullptr);

    // What no longer stands takes no new interest.
    ASSERT_EQ(NOERROR, key->Cancel());
    Boolean valid = true;
    ASSERT_EQ(NOERROR, key->IsValid(valid));
    EXPECT_FALSE(valid);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, key->SetInterestOps(ISelectableChannel::OP_WRITE));

    ASSERT_EQ(NOERROR, selector->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION,
            selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));
    Integer ready = -1;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, selector->Select(0, ready));
}

TEST(SelectorTest, WhatIsCancelledIsNoLongerWatched)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);
    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));

    // What a cancelled key stood for is not watched any more: the bytes that
    // come in are not found by the look. What it was watched for stays
    // readable from it, the way java's cancel leaves the interest as it was.
    ASSERT_EQ(NOERROR, key->Cancel());
    Integer interest = -1;
    ASSERT_EQ(NOERROR, key->GetInterestOps(interest));
    EXPECT_EQ(ISelectableChannel::OP_READ, interest);
    ASSERT_EQ(3, (int)write(pair.mPeer, "hey", 3));
    Integer ready = -1;
    ASSERT_EQ(NOERROR, selector->Select(50, ready));
    EXPECT_EQ(0, ready);
    Integer keys = -1;
    ASSERT_EQ(NOERROR, selector->GetKeyCount(keys));
    EXPECT_EQ(0, keys);
    Integer chosen = -1;
    ASSERT_EQ(NOERROR, selector->GetSelectedKeyCount(chosen));
    EXPECT_EQ(0, chosen);

    ASSERT_EQ(NOERROR, selector->Close());
}

TEST(SelectorTest, WhatTheSelectorHoldsAndWhatItFound)
{
    AConnectedPair first, second;
    ASSERT_TRUE(first.Make());
    ASSERT_TRUE(second.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> one = ISelectableChannel::Probe(first.mChannel.Get());
    AutoPtr<ISelectableChannel> two = ISelectableChannel::Probe(second.mChannel.Get());
    ASSERT_TRUE(one != nullptr && two != nullptr);
    AutoPtr<ISelectionKey> keyOne, keyTwo;
    ASSERT_EQ(NOERROR, selector->Register(one.Get(), ISelectableChannel::OP_READ, keyOne));
    ASSERT_EQ(NOERROR, selector->Register(two.Get(), ISelectableChannel::OP_READ, keyTwo));

    Integer count = -1;
    ASSERT_EQ(NOERROR, selector->GetKeyCount(count));
    EXPECT_EQ(2, count);
    AutoPtr<ISelectionKey> atPlace;
    ASSERT_EQ(NOERROR, selector->GetKey(0, atPlace));
    EXPECT_TRUE(atPlace == keyOne || atPlace == keyTwo);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, selector->GetKey(2, atPlace));

    // Only one of the two is ready: the look answers one, and the keys it
    // found ready are the ones a caller may walk.
    Integer chosen = -1;
    ASSERT_EQ(NOERROR, selector->GetSelectedKeyCount(chosen));
    EXPECT_EQ(0, chosen);
    ASSERT_EQ(3, (int)write(first.mPeer, "abc", 3));
    Integer ready = -1;
    ASSERT_EQ(NOERROR, selector->Select(2000, ready));
    EXPECT_EQ(1, ready);
    ASSERT_EQ(NOERROR, selector->GetSelectedKeyCount(chosen));
    EXPECT_EQ(1, chosen);
    AutoPtr<ISelectionKey> foundKey;
    ASSERT_EQ(NOERROR, selector->GetSelectedKey(0, foundKey));
    ASSERT_TRUE(foundKey != nullptr);
    Integer ops = 0;
    ASSERT_EQ(NOERROR, foundKey->GetReadyOps(ops));
    EXPECT_EQ(ISelectableChannel::OP_READ, ops);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, selector->GetSelectedKey(1, foundKey));

    // What was found ready is read away here: a channel that still holds
    // what was found would be found again, and would rightly say so.
    AutoPtr<IByteBuffer> room = RoomFor(8);
    ASSERT_TRUE(room != nullptr);
    Integer n = 0;
    ASSERT_EQ(NOERROR, first.mChannel->Read(room.Get(), n));
    EXPECT_EQ(3, n);
    ASSERT_EQ(NOERROR, selector->Select(0, ready));
    EXPECT_EQ(0, ready);

    // Changing what a key is watched for changes what the look finds.
    ASSERT_EQ(NOERROR, keyTwo->SetInterestOps(ISelectableChannel::OP_READ));
    ASSERT_EQ(NOERROR, selector->Select(0, ready));
    EXPECT_EQ(0, ready);

    // Closing the selector takes every key with it.
    Boolean open = false;
    ASSERT_EQ(NOERROR, selector->IsOpen(open));
    EXPECT_TRUE(open);
    ASSERT_EQ(NOERROR, selector->Close());
    ASSERT_EQ(NOERROR, selector->IsOpen(open));
    EXPECT_FALSE(open);
    Boolean valid = true;
    ASSERT_EQ(NOERROR, keyOne->IsValid(valid));
    EXPECT_FALSE(valid);
    ASSERT_EQ(NOERROR, selector->Close());
}

TEST(SelectorTest, AWakeupEndsTheWaiting)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);
    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));

    // Nothing will be sent: the look waits until another thread wakes it.
    std::thread waker([&selector]() {
        usleep(100 * 1000);
        selector->Wakeup();
    });
    long start = NowMicros();
    Integer ready = -1;
    ASSERT_EQ(NOERROR, selector->Select(-1, ready));
    long took = Took(start);
    waker.join();
    EXPECT_EQ(0, ready);
    // It answered because it was woken, not because the time ran out: a look
    // asked to wait forever has no time to run out.
    EXPECT_GE(3000L, took);
    EXPECT_LE(50L, took);

    // What was written at the door is taken out of it, so the next look waits
    // again rather than finding the waking still there.
    start = NowMicros();
    ASSERT_EQ(NOERROR, selector->Select(100, ready));
    EXPECT_EQ(0, ready);
    EXPECT_LE(60L, Took(start));

    ASSERT_EQ(NOERROR, selector->Close());
}

//-------------------------------------------------------------------------
// test_attach* of harmony's SelectionKeyTest, the one-selector-per-channel
// rule (java's IllegalSelectorException), and test_connect* of harmony's
// SocketChannelTest in the form java gives it for a channel that does not
// wait: connect answers whether it is done, finishConnect the rest.
//-------------------------------------------------------------------------

TEST(SelectorTest, WhatIsHungOnAKeyIsAnsweredBack)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);
    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));

    // Nothing is hung on it to begin with.
    AutoPtr<IInterface> hung;
    ASSERT_EQ(NOERROR, key->GetAttachment(hung));
    EXPECT_TRUE(hung == nullptr);

    // What is hung on it is answered back, and hanging something else
    // replaces it.
    IByteBuffer* made = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(4, &made));
    ASSERT_TRUE(made != nullptr);
    AutoPtr<IByteBuffer> mine = made;
    made->Release();
    ASSERT_EQ(NOERROR, key->SetAttachment((IInterface*)(IByteBuffer*)mine.Get()));
    ASSERT_EQ(NOERROR, key->GetAttachment(hung));
    EXPECT_TRUE(hung == (IInterface*)(IByteBuffer*)mine.Get());

    IByteBuffer* other = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(2, &other));
    ASSERT_TRUE(other != nullptr);
    AutoPtr<IByteBuffer> another = other;
    other->Release();
    ASSERT_EQ(NOERROR, key->SetAttachment((IInterface*)(IByteBuffer*)another.Get()));
    ASSERT_EQ(NOERROR, key->GetAttachment(hung));
    EXPECT_TRUE(hung == (IInterface*)(IByteBuffer*)another.Get());

    // What is hung on a key whose watching is over stays readable from it.
    ASSERT_EQ(NOERROR, key->Cancel());
    ASSERT_EQ(NOERROR, key->GetAttachment(hung));
    EXPECT_TRUE(hung == (IInterface*)(IByteBuffer*)another.Get());

    ASSERT_EQ(NOERROR, selector->Close());
}

TEST(SelectorTest, OneSelectorWatchesAChannelAtATime)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);
    AutoPtr<ISelector> first = AnOpenSelector();
    AutoPtr<ISelector> second = AnOpenSelector();
    ASSERT_TRUE(first != nullptr && second != nullptr);

    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, first->Register(selectable.Get(), ISelectableChannel::OP_READ, key));
    ASSERT_TRUE(key != nullptr);

    // A second selector is refused (java's IllegalSelectorException), and the
    // first one asked again is the same key, watched for what was asked now.
    AutoPtr<ISelectionKey> elsewhere;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION,
            second->Register(selectable.Get(), ISelectableChannel::OP_READ, elsewhere));
    EXPECT_TRUE(elsewhere == nullptr);
    AutoPtr<ISelectionKey> again;
    ASSERT_EQ(NOERROR, first->Register(selectable.Get(), ISelectableChannel::OP_WRITE, again));
    EXPECT_TRUE(again == key);
    Integer interest = -1;
    ASSERT_EQ(NOERROR, again->GetInterestOps(interest));
    EXPECT_EQ(ISelectableChannel::OP_WRITE, interest);
    Integer count = -1;
    ASSERT_EQ(NOERROR, first->GetKeyCount(count));
    EXPECT_EQ(1, count);

    // Once the watching is over the channel is free for another selector.
    ASSERT_EQ(NOERROR, key->Cancel());
    ASSERT_EQ(NOERROR, second->Register(selectable.Get(), ISelectableChannel::OP_READ, elsewhere));
    ASSERT_TRUE(elsewhere != nullptr);

    ASSERT_EQ(NOERROR, first->Close());
    ASSERT_EQ(NOERROR, second->Close());
}

TEST(SocketChannelTest, AConnectionIsBegunWithoutWaiting)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);

    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(channel.Get());
    ASSERT_TRUE(selectable != nullptr);
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(false));

    // What connect answers is whether the connection is made: on this machine
    // it is often made before it answers, and sometimes only begun.
    Boolean connected = false;
    ASSERT_EQ(NOERROR, channel->Connect(place.Get(), connected));
    Boolean pending = false;
    ASSERT_EQ(NOERROR, channel->IsConnectionPending(pending));
    if (!connected) {
        EXPECT_TRUE(pending);
        // What a selector watches a connection being made for: the socket
        // becoming writable is the system saying it is done.
        AutoPtr<ISelector> selector = AnOpenSelector();
        ASSERT_TRUE(selector != nullptr);
        AutoPtr<ISelectionKey> key;
        ASSERT_EQ(NOERROR, selector->Register(selectable.Get(),
                ISelectableChannel::OP_CONNECT, key));
        Integer ready = -1;
        ASSERT_EQ(NOERROR, selector->Select(2000, ready));
        EXPECT_EQ(1, ready);
        Integer ops = 0;
        ASSERT_EQ(NOERROR, key->GetReadyOps(ops));
        EXPECT_EQ(ISelectableChannel::OP_CONNECT, ops);
        Boolean done = false;
        ASSERT_EQ(NOERROR, channel->FinishConnect(done));
        EXPECT_TRUE(done);
        ASSERT_EQ(NOERROR, selector->Close());
    }
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    EXPECT_TRUE(connected);
    ASSERT_EQ(NOERROR, channel->IsConnectionPending(pending));
    EXPECT_FALSE(pending);

    // And the connection carries.
    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    Integer n = -1;
    ASSERT_EQ(NOERROR, channel->Write(ABufferOf("hey").Get(), n));
    EXPECT_EQ(3, n);
    char room[8] = {0};
    ASSERT_EQ(3, (int)read(peer, room, sizeof(room)));
    EXPECT_STREQ("hey", room);

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, WhatIsNotAConnectionIsRefused)
{
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);

    Boolean connected = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, channel->Connect(nullptr, connected));
    // Nothing is being made, so there is nothing to finish.
    Boolean done = true;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->FinishConnect(done));
    EXPECT_FALSE(done);

    // A channel that stands nowhere says so, and one that is already
    // connected refuses a second connection.
    Boolean pending = true;
    ASSERT_EQ(NOERROR, channel->IsConnectionPending(pending));
    EXPECT_FALSE(pending);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->Connect(place.Get(), connected));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, channel->FinishConnect(done));

    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SocketChannelTest, AMadeConnectionSaysSo)
{
    // A channel that waits makes the connection before it answers, so what it
    // answers is true; a channel that does not wait may answer false and leave
    // the rest to FinishConnect. Both halves of that are asked here and in
    // AConnectionIsBegunWithoutWaiting.
    AListener listener;
    ASSERT_TRUE(listener.Make());
    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);
    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);

    Boolean connected = false;
    ASSERT_EQ(NOERROR, channel->Connect(place.Get(), connected));
    EXPECT_TRUE(connected);
    Boolean pending = true;
    ASSERT_EQ(NOERROR, channel->IsConnectionPending(pending));
    EXPECT_FALSE(pending);
    Boolean isConnected = false;
    ASSERT_EQ(NOERROR, channel->IsConnected(isConnected));
    EXPECT_TRUE(isConnected);

    int peer = listener.Accept();
    ASSERT_LE(0, peer);
    ASSERT_EQ(NOERROR, channel->Close());
    close(peer);
}

TEST(SelectorTest, WhatTheSelectorAnswersAsASet)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);
    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));

    // What the selector holds, as a set.
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, selector->GetKeys(keys));
    ASSERT_TRUE(keys != nullptr);
    Integer size = -1;
    ASSERT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(1, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, keys->Contains((IInterface*)key.Get(), there));
    EXPECT_TRUE(there);

    // Nothing found ready yet.
    AutoPtr<ISet> chosen;
    ASSERT_EQ(NOERROR, selector->GetSelectedKeys(chosen));
    ASSERT_TRUE(chosen != nullptr);
    ASSERT_EQ(NOERROR, chosen->GetSize(size));
    EXPECT_EQ(0, size);

    // What the look finds is what the selected set holds.
    ASSERT_EQ(3, (int)write(pair.mPeer, "abc", 3));
    Integer ready = -1;
    ASSERT_EQ(NOERROR, selector->Select(2000, ready));
    EXPECT_EQ(1, ready);
    ASSERT_EQ(NOERROR, selector->GetSelectedKeys(chosen));
    ASSERT_EQ(NOERROR, chosen->GetSize(size));
    EXPECT_EQ(1, size);
    ASSERT_EQ(NOERROR, chosen->Contains((IInterface*)key.Get(), there));
    EXPECT_TRUE(there);

    // A view and not a copy, as the contract says: what a set taken before
    // answers is the selector as it stands now, so a key cancelled afterwards
    // is gone from it as well (java's keys() is a view in the same way).
    ASSERT_EQ(NOERROR, key->Cancel());
    ASSERT_EQ(NOERROR, chosen->GetSize(size));
    EXPECT_EQ(0, size);
    ASSERT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(0, size);

    // What a selector holds is not for a caller to add to or take from.
    Boolean changed = true;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            keys->Add((IInterface*)key.Get(), &changed));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, keys->Clear());

    ASSERT_EQ(NOERROR, selector->Close());
}

TEST(SelectorTest, TheFoundSetCanBeTakenFromAndTheKeySetCannot)
{
    AConnectedPair pair;
    ASSERT_TRUE(pair.Make());
    AutoPtr<ISelector> selector = AnOpenSelector();
    ASSERT_TRUE(selector != nullptr);
    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(pair.mChannel.Get());
    ASSERT_TRUE(selectable != nullptr);
    AutoPtr<ISelectionKey> key;
    ASSERT_EQ(NOERROR, selector->Register(selectable.Get(), ISelectableChannel::OP_READ, key));
    ASSERT_EQ(3, (int)write(pair.mPeer, "abc", 3));
    Integer ready = -1;
    ASSERT_EQ(NOERROR, selector->Select(2000, ready));
    ASSERT_EQ(1, ready);

    // What was found ready is walked: the walk answers the key itself.
    AutoPtr<ISet> chosen;
    ASSERT_EQ(NOERROR, selector->GetSelectedKeys(chosen));
    ASSERT_TRUE(chosen != nullptr);
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, chosen->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Boolean hasNext = false;
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    AutoPtr<IInterface> walked;
    ASSERT_EQ(NOERROR, it->Next(walked));
    EXPECT_TRUE(walked == (IInterface*)key.Get());
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    // Taking the key out of what was found ready dereferences it (java's
    // selectedKeys removal does the same); the key itself still stands.
    Boolean modified = false;
    ASSERT_EQ(NOERROR, chosen->Remove((IInterface*)key.Get(), &modified));
    EXPECT_TRUE(modified);
    Integer size = -1;
    ASSERT_EQ(NOERROR, chosen->GetSize(size));
    EXPECT_EQ(0, size);
    Integer ops = -1;
    ASSERT_EQ(NOERROR, key->GetReadyOps(ops));
    EXPECT_EQ(0, ops);
    Boolean valid = false;
    ASSERT_EQ(NOERROR, key->IsValid(valid));
    EXPECT_TRUE(valid);
    Integer standing = -1;
    ASSERT_EQ(NOERROR, selector->GetKeyCount(standing));
    EXPECT_EQ(1, standing);

    // What the selector holds cannot be taken from.
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, selector->GetKeys(keys));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            keys->Remove((IInterface*)key.Get(), &modified));
    // Nor can a walk of it.
    ASSERT_EQ(NOERROR, keys->GetIterator(it));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove());

    // The bytes are still there: nothing was read away by any of this.
    AutoPtr<IByteBuffer> room = RoomFor(8);
    ASSERT_TRUE(room != nullptr);
    Integer n = 0;
    ASSERT_EQ(NOERROR, pair.mChannel->Read(room.Get(), n));
    EXPECT_EQ(3, n);

    ASSERT_EQ(NOERROR, selector->Close());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//---- a fixed run of questions, answered by java first ---------------------
//
// Twenty questions put to java.nio.channels.SocketChannel over the loopback
// (probe in /home/xilong/hd8t/tmp/jprobe/sc2/K.java, JDK 17), answered here one
// by one. The run covers the defaults of the socket options and the state the
// channel says it is in - the two things a hand-written channel most easily
// gets a little different.
//
// Two names differ, and the difference is the tree's: java's
// ClosedChannelException is answered E_ILLEGAL_STATE_EXCEPTION (there is no
// closed-channel code), and java's ConnectException is E_CONNECT_EXCEPTION.
//
// One question of java's cannot be put here: getRemoteAddress(). The interface
// has GetLocalSocketAddress only, so "the remote port is the one asked for" is
// not askable.

TEST(SocketChannelTest, WhatJavaAnswersAboutTheDefaultsAndTheState)
{
    std::vector<String> said;
    auto say = [&said](const String& line) { said.push_back(line); };

    AListener listener;
    ASSERT_TRUE(listener.Make());

    AutoPtr<ISocketChannel> channel = AnOpenChannel();
    ASSERT_TRUE(channel != nullptr);

    Boolean open = false;
    Boolean connected = true;
    Boolean yes = false;
    Integer number = -1;
    AutoPtr<IInetSocketAddress> local;

    ASSERT_EQ(NOERROR, channel->IsOpen(open));
    say(String::Format("open=%d", open ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    say(String::Format("connectedBefore=%d", connected ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->GetLocalSocketAddress(local));
    say(String::Format("localBefore=[%s]", (nullptr == local) ? "null" : "a place"));

    ASSERT_EQ(NOERROR, channel->GetTcpNoDelay(yes));
    say(String::Format("nodelayDefault=%d", yes ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->SetTcpNoDelay(true));
    ASSERT_EQ(NOERROR, channel->GetTcpNoDelay(yes));
    say(String::Format("nodelayAfter=%d", yes ? 1 : 0));

    ASSERT_EQ(NOERROR, channel->GetKeepAlive(yes));
    say(String::Format("keepaliveDefault=%d", yes ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->SetKeepAlive(true));
    ASSERT_EQ(NOERROR, channel->GetKeepAlive(yes));
    say(String::Format("keepaliveAfter=%d", yes ? 1 : 0));

    ASSERT_EQ(NOERROR, channel->GetReceiveBufferSize(number));
    say(String::Format("recvDefaultAtLeast1=%d", (number >= 1) ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->SetReceiveBufferSize(8192));
    ASSERT_EQ(NOERROR, channel->GetReceiveBufferSize(number));
    say(String::Format("recvAfterAtLeast8192=%d", (number >= 8192) ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->SetSendBufferSize(8192));
    ASSERT_EQ(NOERROR, channel->GetSendBufferSize(number));
    say(String::Format("sendAfterAtLeast8192=%d", (number >= 8192) ? 1 : 0));

    AutoPtr<IInetSocketAddress> place = ThePlaceAt(listener.mPort);
    ASSERT_TRUE(place != nullptr);
    ASSERT_EQ(NOERROR, channel->Connect(place.Get()));
    int peer = listener.Accept();
    ASSERT_LE(0, peer);

    ASSERT_EQ(NOERROR, channel->IsConnected(connected));
    say(String::Format("connectedAfter=%d", connected ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->IsConnectionPending(yes));
    say(String::Format("pendingAfter=%d", yes ? 1 : 0));
    ASSERT_EQ(NOERROR, channel->GetLocalSocketAddress(local));
    ASSERT_TRUE(local != nullptr);
    ASSERT_EQ(NOERROR, local->GetPort(number));
    say(String::Format("localPortPositive=%d", (number > 0) ? 1 : 0));

    Integer n = -1;
    ASSERT_EQ(NOERROR, channel->Write(ABufferOf("hello").Get(), n));
    say(String::Format("wrote=%d", n));
    char room[16] = {0};
    Integer took = (Integer)read(peer, room, sizeof(room) - 1);
    say(String::Format("peerGot=[%d:%s]", took, room));

    AutoPtr<ISelectableChannel> selectable = ISelectableChannel::Probe(channel.Get());
    ASSERT_TRUE(selectable != nullptr);
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(false));
    IByteBuffer* empty = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(4, &empty));
    AutoPtr<IByteBuffer> dst = empty;
    empty->Release();
    ASSERT_EQ(NOERROR, channel->Read(dst.Get(), n));
    say(String::Format("nonBlockingReadNothing=%d", n));
    ASSERT_EQ(NOERROR, selectable->ConfigureBlocking(true));

    ASSERT_EQ(NOERROR, channel->ShutdownOutput());
    Integer tail = (Integer)read(peer, room, sizeof(room) - 1);
    /**
     * java answers -1 there and this is a POSIX read, which answers 0 at the
     * end of a stream: the same fact in two conventions, not a difference.
     */
    say(String::Format("peerAfterShutdown=%d", tail));
    close(peer);

    ASSERT_EQ(NOERROR, channel->Close());
    ASSERT_EQ(NOERROR, channel->IsOpen(open));
    say(String::Format("openAfterClose=%d", open ? 1 : 0));
    IByteBuffer* one = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(1, &one));
    AutoPtr<IByteBuffer> single = one;
    one->Release();
    say(String::Format("readAfterClose=!%s",
            (como::core::E_ILLEGAL_STATE_EXCEPTION == channel->Read(single.Get(), n)) ?
            "E_ILLEGAL_STATE_EXCEPTION" : "something else"));

    // Where nothing listens.
    AListener none;
    ASSERT_TRUE(none.Make());
    Integer deadPort = none.mPort;
    (void)none.~AListener();
    AutoPtr<ISocketChannel> dead = AnOpenChannel();
    ASSERT_TRUE(dead != nullptr);
    AutoPtr<IInetSocketAddress> nowhere = ThePlaceAt(deadPort);
    ASSERT_TRUE(nowhere != nullptr);
    say(String::Format("deadPort=!%s",
            (como::net::E_CONNECT_EXCEPTION == dead->Connect(nowhere.Get())) ?
            "E_CONNECT_EXCEPTION" : "something else"));

    static const char* EXPECTED[] = {
        "open=1", "connectedBefore=0", "localBefore=[null]",
        "nodelayDefault=0", "nodelayAfter=1",
        "keepaliveDefault=0", "keepaliveAfter=1",
        "recvDefaultAtLeast1=1", "recvAfterAtLeast8192=1", "sendAfterAtLeast8192=1",
        "connectedAfter=1", "pendingAfter=0", "localPortPositive=1",
        "wrote=5", "peerGot=[5:hello]", "nonBlockingReadNothing=0",
        "peerAfterShutdown=0", "openAfterClose=0",
        "readAfterClose=!E_ILLEGAL_STATE_EXCEPTION",
        "deadPort=!E_CONNECT_EXCEPTION",
    };
    ASSERT_EQ((size_t)(sizeof(EXPECTED) / sizeof(EXPECTED[0])), said.size());
    for (size_t i = 0; i < said.size(); i++) {
        EXPECT_STREQ(EXPECTED[i], said[i].string()) << "question " << (i + 1);
    }
}
