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

// Bug hunting on the wire: what a request over ZeroMQ is made of, and what a
// service does with one that is not whole.
//
// Every request here is written with CZMQUtils, the way the channel writes
// them, so its head - which channel it is for, how much follows, and the
// checksum of that much - is nobody's concern here. What is asked about is
// what comes after the head, because how much that is was the caller's to
// choose: a request asking whether a peer is there speaks of a Long - eight
// bytes - and there is nothing to stop anybody sending five.
//
// For that to matter, this process has to be the service: the thread that
// takes requests off the endpoint is then one of ours, and what it makes of a
// short one happens where it can be looked at.

#include "como.util.CStringTokenizer.h"
#include "como.util.IStringTokenizer.h"
#include <comoapi.h>
#include <comorpc.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <zmq.h>
#include <pthread.h>
#include <unistd.h>
#include <ComoConfig.h>
#include <CZMQUtils.h>

#include <cstdio>
#include <cstring>
#include <string>

using namespace como;
using como::util::CStringTokenizer;
using como::util::IID_IStringTokenizer;
using como::util::IStringTokenizer;

namespace {

/**
 * An endpoint of our own: nothing answers on this port but this process, so a
 * request answered here was answered by us.
 */
const char* const ENDPOINT = "tcp://127.0.0.1:8291";

/**
 * What comes back for "are you there": whether it is, and the identifier it
 * remembers for whoever asked. Nine bytes, neither of them padded.
 */
#pragma pack(1)
struct PeerState {
    Long state;
    Boolean alive;
};
#pragma pack()

/**
 * What stands between the two halves of this transport: requests that come in
 * on the endpoint are handed across to the threads that answer them, which sit
 * on an inproc socket of their own.
 *
 * It takes a thread of its own because it never comes back: a service hands
 * its main over to it and answers requests for as long as it lives, see
 * test/runtime/rpc/serviceZMQ.
 */
void *RunTheProxy(void *arg)
{
    (void)arg;
    (void)CZMQUtils::CzmqProxy(nullptr, ENDPOINT, nullptr);
    return nullptr;
}

/**
 * Put up a service of our own in this very process: which endpoint it answers
 * on, an object, and the stub that stands for it.
 *
 * The identifier handed back is what a caller puts in the head of a request to
 * say which object it is asking after: it is how the thread that answers is
 * found, see CZMQChannel::StartListening().
 *
 * Says false when there is nothing here to answer requests.
 */
bool PutAServerHere(
    /* [out] */ void*& socket,
    /* [out] */ Long& objectId)
{
    /**
     * Which endpoint this process answers on, by name: the mapping comes back
     * as the name it was given, see every service down to servicemanager.
     */
    std::string taken = ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                                    std::string(ENDPOINT));
    if (std::string("localhost") != taken) {
        Logger::E("PutAServerHere", "no endpoint %s for localhost", ENDPOINT);
        return false;
    }

    AutoPtr<IStringTokenizer> object;
    ECode ec = CStringTokenizer::New(String("a b c"), String(" "), false,
                            IID_IStringTokenizer, (IInterface**)&object);
    if (FAILED(ec) || (nullptr == object)) {
        Logger::E("PutAServerHere", "no object to serve, ec: 0x%X", ec);
        return false;
    }

    /**
     * Handing the object over is what puts up the stub and the worker that
     * stands for it, see CoCreateStub(): from here this process answers
     * requests about that object on that endpoint.
     */
    AutoPtr<IInterfacePack> pack;
    ec = CoMarshalInterface(object, RPCType::Remote, pack);
    if (FAILED(ec) || (nullptr == pack)) {
        Logger::E("PutAServerHere", "CoMarshalInterface ec: 0x%X", ec);
        return false;
    }

    ec = pack->GetServerObjectId(objectId);
    if (FAILED(ec)) {
        Logger::E("PutAServerHere", "no id of the object served, ec: 0x%X", ec);
        return false;
    }

    pthread_t proxy;
    if (0 != pthread_create(&proxy, nullptr, RunTheProxy, nullptr)) {
        Logger::E("PutAServerHere", "no thread for the proxy");
        return false;
    }
    // Nobody joins it: it answers requests until this process is done
    (void)pthread_detach(proxy);

    socket = CZMQUtils::CzmqConnectSocket(nullptr, ENDPOINT, ZMQ_REQ);
    if (nullptr == socket) {
        Logger::E("PutAServerHere", "no socket to %s", ENDPOINT);
        return false;
    }

    /**
     * Wait for nothing ever: an endpoint nobody answers would leave every
     * request below hanging long after it stopped being interesting.
     */
    int waitMs = 2000;
    (void)zmq_setsockopt(socket, ZMQ_RCVTIMEO, &waitMs, sizeof(waitMs));
    (void)zmq_setsockopt(socket, ZMQ_SNDTIMEO, &waitMs, sizeof(waitMs));

    return true;
}

/**
 * One service for all the requests below, put up the first time it is asked
 * for: two requests answered by the same object can then be read together.
 */
bool TheServerHere(
    /* [out] */ void*& socket,
    /* [out] */ Long& objectId)
{
    static void* ours = nullptr;
    static Long oursId = 0;
    static bool up = false;

    if (! up) {
        if (! PutAServerHere(ours, oursId)) {
            return false;
        }
        up = true;
    }

    socket = ours;
    objectId = oursId;
    return true;
}

/**
 * Ask whether the peer is there, handing it `size` bytes of identifier where
 * the request speaks of eight. Says whether it answered with nine bytes.
 */
bool AskIsPeerAlive(
    /* [in] */ void* socket,
    /* [in] */ Long objectId,
    /* [in] */ const char* identifier,
    /* [in] */ size_t size,
    /* [out] */ PeerState& answered)
{
    Integer sent = CZMQUtils::CzmqSendBuf(objectId,
                                          ZmqFunCode::Actor_IsPeerAlive,
                                          socket, (const void *)identifier, size);
    if (sent <= 0) {
        return false;
    }

    zmq_msg_t msg;
    HANDLE hChannel;
    Integer ec;
    Integer got = CZMQUtils::CzmqRecvMsg(hChannel, ec, socket, msg, 0);
    if (got <= 0) {
        return false;
    }

    bool whole = (sizeof(PeerState) == (size_t)got);
    if (whole) {
        answered = *(PeerState*)zmq_msg_data(&msg);
    }
    zmq_msg_close(&msg);

    return whole;
}

/**
 * Asked the way the channel asks it: a whole Long of an identifier. It is made
 * again until something answers - the threads of a service take a moment to be
 * up, and a REQ socket insists on its turns, one request at a time.
 */
bool AskWholePeerIsAlive(
    /* [in] */ void* socket,
    /* [in] */ Long objectId,
    /* [in] */ Long identifier,
    /* [out] */ PeerState& answered)
{
    for (int tries = 0;  tries < 10;  tries++) {
        if (AskIsPeerAlive(socket, objectId, (const char *)&identifier,
                                            sizeof(Long), answered)) {
            return true;
        }
    }
    return false;
}

/**
 * Where the identifier came from: a request of eight bytes whose every byte is
 * this one, so that a byte of it anywhere in what comes back was either sent
 * by this request or was reckoned out of nothing anybody sent.
 */
const Long REMEMBERED = 0xAAAAAAAAAAAAAAAAL;

} // namespace

/**
 * First the thing itself: a service put up in this very process, asked whether
 * a peer is there, answering yes. Without this one nothing below would have
 * been handed to the thread it is meant to reach.
 */
TEST(ZeroMQFraming, AWholeRequestIsAnswered)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId)) << "nothing answers on "
                                                 << ENDPOINT;

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered))
                                          << "no answer on " << ENDPOINT;
    EXPECT_TRUE(answered.alive);
}

/**
 * What such a request is for besides answering: the identifier handed over with
 * it is remembered, and comes back with the answer to the request after it.
 */
TEST(ZeroMQFraming, AnIdentifierThatCameWithEightBytesIsRemembered)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));

    /**
     * Asked again, and this time the answer carries what was remembered: the
     * identifier of the request before it, not of this one.
     */
    Long other = 0x0123456789ABCDEFL;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, other, answered));

    EXPECT_EQ(REMEMBERED, answered.state);
}

/**
 * And five bytes where the request speaks of eight.
 *
 * Nothing about such a request asks for its identifier to be remembered: it did
 * not bring eight bytes of one, and whether the peer is there is answered out
 * of nothing it carries. What is remembered for us is what came with the
 * request that did bring one - eight whole bytes, every one of them sent.
 */
TEST(ZeroMQFraming, FiveBytesWhereTheRequestSpeaksOfEight)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    ASSERT_TRUE(answered.alive);

    const char five[5] = {'f', 'i', 'v', 'e', '!'};
    ASSERT_TRUE(AskIsPeerAlive(socket, objectId, five, sizeof(five), answered));
    EXPECT_FALSE(answered.alive) << "a request with no whole identifier in it"
                                 << " was answered as though it had one";

    /**
     * What it remembers now, asked for with a whole request: its answer carries
     * whatever stands there at that moment.
     */
    Long other = 0x0123456789ABCDEFL;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, other, answered));

    EXPECT_EQ(REMEMBERED, answered.state)
              << "what came back was reckoned out of the five bytes nobody was"
              << " asked to remember";
}
