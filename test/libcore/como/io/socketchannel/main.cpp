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

#include "como.io.CServerSocketChannel.h"
#include "como.io.CServerSocketChannel.h"
#include "como.io.CSocketChannel.h"
#include "como/io/ByteBufferFactory.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.channels.IServerSocketChannel.h"
#include "como.io.channels.ISocketChannel.h"
#include "como.net.CInetAddress.h"
#include "como.net.CInetSocketAddress.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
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
using como::io::channels::IServerSocketChannel;
using como::io::channels::IID_IServerSocketChannel;
using como::io::CServerSocketChannel;
using como::io::channels::IServerSocketChannel;
using como::io::channels::IID_IServerSocketChannel;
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

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
