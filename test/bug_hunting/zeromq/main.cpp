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
#include <time.h>
#include <ComoConfig.h>
#include <CZMQUtils.h>
#include <ThreadPoolZmqActor.h>

#include <cstdio>
#include <cstring>
#include <dirent.h>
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
 * A socket of our own onto the endpoint.
 *
 * It is asked for by name because a caller that asked and was answered nothing
 * cannot ask again on that socket: what the service is still doing afterwards
 * has to be asked on another one.
 */
bool ConnectASocket(
    /* [out] */ void*& socket)
{
    socket = CZMQUtils::CzmqConnectSocket(nullptr, ENDPOINT, ZMQ_REQ);
    if (nullptr == socket) {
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

    if (! ConnectASocket(socket)) {
        Logger::E("PutAServerHere", "no socket to %s", ENDPOINT);
        return false;
    }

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
 * Asked with `size` bytes of our own choosing, for any of the things a channel
 * asks its peer: one frame the way every peer writes one, only what is inside
 * it - and how much - is ours. Says whether it answered, and what it said.
 */
bool Ask(
    /* [in] */ void* socket,
    /* [in] */ Long objectId,
    /* [in] */ Integer whatIsAsked,
    /* [in] */ const char* payload,
    /* [in] */ size_t size,
    /* [out] */ ECode& answered)
{
    Integer sent = CZMQUtils::CzmqSendBuf(objectId, whatIsAsked, socket,
                                                (const void *)payload, size);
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

    answered = (ECode)ec;
    zmq_msg_close(&msg);

    return true;
}

/**
 * Where the identifier came from: a request of eight bytes whose every byte is
 * this one, so that a byte of it anywhere in what comes back was either sent
 * by this request or was reckoned out of nothing anybody sent.
 */
const Long REMEMBERED = 0xAAAAAAAAAAAAAAAAL;

} // namespace


/**
 * Who is holding a worker while a request is being answered with it: the answer
 * is the thread that is answering, and not the list alone.
 *
 * The list gives its own up whenever it likes - the manager expires a worker
 * nobody has asked for in `DBUS_BUS_SESSION_EXPIRES`, `AddTask` takes the place
 * of one whose task is over, `CleanTask` clears one - and a worker nobody holds
 * is deleted right then, while a request is still being answered with it. So
 * what the pick hands the thread is a reference of its own: the worker goes on
 * standing for as long as the request does, whoever else lets it go meanwhile.
 *
 * What is asked here is the ownership, and not a race: the numbers below are
 * read with nothing in flight, so they say what each side holds, and say it the
 * same way every time.
 */
TEST(ZeroMQOwnership, WhoeverIsAnsweringHoldsTheWorkerAndNotTheListAlone)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId)) << "nothing answers on "
                                                 << ENDPOINT;

    /**
     * The worker standing for that object, and the place the list keeps it in:
     * this process has put up nothing else.
     */
    pthread_mutex_lock(&ThreadPoolZmqActor::pthreadMutex);
    int pos = -1;
    for (int i = 0;  i < (int)ThreadPoolZmqActor::mWorkerList.size();  i++) {
        if (nullptr != ThreadPoolZmqActor::mWorkerList[i]) {
            pos = i;
            break;
        }
    }
    Long hChannel = (0 <= pos) ?
                       ThreadPoolZmqActor::mWorkerList[pos]->mChannel : 0;
    Integer heldBefore = (0 <= pos) ?
                       ThreadPoolZmqActor::mWorkerList[pos]->GetStrongCount() : 0;
    pthread_mutex_unlock(&ThreadPoolZmqActor::pthreadMutex);

    ASSERT_LE(0, pos) << "no worker for the object put up on " << ENDPOINT
                      << ", and no worker means nothing to ask about";

    /**
     * Taking a worker the way a request takes one hands out one more: the one
     * the list holds, and the one whoever is answering is given.
     */
    AutoPtr<TPZA_Executor::Worker> answering;
    Boolean found = ThreadPoolZmqActor::PickWorkerByChannelHandle(hChannel,
                                                           true, answering);
    ASSERT_TRUE(found) << "the worker of the object put up was not found by its"
                       << " own channel 0x" << std::hex << hChannel;
    ASSERT_TRUE(nullptr != answering.Get());

    EXPECT_EQ(heldBefore + 1, answering->GetStrongCount())
              << "a worker picked for a request is held by nobody but the list:"
              << " the list holds " << heldBefore << ", and whoever is answering"
              << " has to hold one of its own on top of that";

    /**
     * The list lets it go - which is what it does to a worker whose task is
     * over, or to one nobody has asked for in a long time - and the worker goes
     * on standing: what is left holding it is the request being answered.
     *
     * That is the whole of it, and it is why the read below is one that can be
     * made at all: a worker held by nobody but the list is not there to be
     * counted any more.
     */
    EXPECT_EQ(pos, ThreadPoolZmqActor::CleanTask(pos));
    EXPECT_TRUE(nullptr == ThreadPoolZmqActor::mWorkerList[pos])
              << "the list is still holding the worker it was told to clear";
    EXPECT_EQ(1, answering->GetStrongCount())
              << "the list has let go of this worker and whoever is answering a"
              << " request with it is not holding it: it is gone from under the"
              << " request";

    /**
     * Put it back where it was: the rest of this binary answers its requests
     * with the worker of the object above.
     */
    EXPECT_LE(0, ThreadPoolZmqActor::AddTask(answering))
              << "no place for the worker to go back to";
}

/**
 * First the thing itself: a service put up in this very process, asked whether
 * a peer is there, answering yes. Without this one nothing below would have
 * been handed to the thread it is meant to reach.
 */
/**
 * An endpoint nobody answers on. What is wanted here is a socket that has put
 * its question out and got nothing back, which is what every socket the
 * runtime gives up looks like; a peer that is not listening is the cheapest
 * way to get one, and nothing here depends on who else may be listening.
 */
static const char* kNobodyHome = "tcp://127.0.0.1:59999";

/**
 * What this process holds open, as /proc says it, split the way it matters:
 * every ZeroMQ socket this process has owns the socket itself and the readable
 * end of its mailbox, and that mailbox fd is what says "socket" and what says
 * "eventfd" once the socket is gone.
 */
void CountWhatIsOpen(
    /* [out] */ int& total,
    /* [out] */ int& eventfds)
{
    DIR* fds;
    struct dirent* entry;
    char path[256];
    char link[256];

    total = eventfds = 0;

    fds = opendir("/proc/self/fd");
    ASSERT_TRUE(nullptr != fds);
    while (nullptr != (entry = readdir(fds))) {
        if ('.' == entry->d_name[0]) {
            continue;
        }
        total++;
        snprintf(path, sizeof(path), "/proc/self/fd/%s", entry->d_name);
        ssize_t n = readlink(path, link, sizeof(link) - 1);
        if (n < 0) {
            continue;
        }
        link[n] = '\0';
        if (nullptr != strstr(link, "eventfd")) {
            eventfds++;
        }
    }
    closedir(fds);
}

/**
 * Eight sockets that asked and were never answered, all given up the way the
 * runtime gives them up. Then waited for a second, which is longer than any of
 * this needs.
 */
void AskWithEightSocketsNobodyAnswers()
{
    for (int i = 0;  i < 8;  i++) {
        void* socket = CZMQUtils::CzmqConnectSocket(nullptr, kNobodyHome, ZMQ_REQ);
        ASSERT_TRUE(nullptr != socket) << zmq_strerror(zmq_errno());

        /* asked; nothing will ever come back for it */
        int rc = zmq_send(socket, "asking", 6, ZMQ_DONTWAIT);
        EXPECT_EQ(6, rc) << zmq_strerror(zmq_errno());

        EXPECT_EQ(0, CZMQUtils::CzmqCloseSocket(socket));
    }

    struct timespec waited = { 1, 0 };
    nanosleep(&waited, nullptr);
}

/**
 * Closing a socket is owed nothing but this: whatever it was holding is given
 * back. It did not used to be so, and the socket that shows it is the one this
 * runtime gives up most often - one that has put a request out to a peer that
 * stopped answering. Those sockets were made with libzmq's own ZMQ_LINGER,
 * which is -1: wait for ever for the messages that never went out. Nothing
 * came back from closing one of them, and taking the context down blocked on
 * those same messages, so a client watching a service that had gone climbed in
 * file descriptors and in the end did not come out of its own exit.
 */
TEST(ZeroMQSocket, ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack)
{
    int before = 0, beforeEventfds = 0;
    CountWhatIsOpen(before, beforeEventfds);

    AskWithEightSocketsNobodyAnswers();

    int after = 0, afterEventfds = 0;
    CountWhatIsOpen(after, afterEventfds);

    printf("open before %d (eventfd %d), after %d (eventfd %d)\n",
                            before, beforeEventfds, after, afterEventfds);
    fflush(stdout);

    EXPECT_LE(afterEventfds, beforeEventfds + 1)
            << "eight sockets have been closed and their mailboxes are still"
            << " here: something is holding on to what a closed socket owes";
}

/**
 * The same eight sockets with the linger set to what it was before this was
 * fixed, to show that what holds them really is the linger and not something
 * else that happens to be nearby. Two are enough to say it: eight were given
 * back above and these eight are not, with nothing changed in between but the
 * one number.
 */
TEST(ZeroMQSocket, WhatThoseSameSocketsHoldWhenLingerWaitsForEver)
{
    int saved = ComoConfig::ZMQ_LINGER_MS;
    ComoConfig::ZMQ_LINGER_MS = -1;          // libzmq's own default

    int before = 0, beforeEventfds = 0;
    CountWhatIsOpen(before, beforeEventfds);

    AskWithEightSocketsNobodyAnswers();

    int after = 0, afterEventfds = 0;
    CountWhatIsOpen(after, afterEventfds);

    ComoConfig::ZMQ_LINGER_MS = saved;

    printf("linger -1: open before %d (eventfd %d), after %d (eventfd %d)\n",
                            before, beforeEventfds, after, afterEventfds);
    fflush(stdout);

    EXPECT_GT(afterEventfds, beforeEventfds + 1)
            << "nothing is holding these, which would mean this test is not"
            << " looking at what it thinks it is looking at";
}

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

/**
 * Asked about a component with three bytes, where what such a request brings is
 * a whole CoclassID - a uuid of sixteen bytes and the component behind it.
 *
 * A request that short is not one anybody wrote, and it is answered with the
 * word that it asked for nothing anybody can answer. It does not go on to look
 * for a component: what stands in `cid` after a read that failed is nothing at
 * all, and following the pointer there is following whatever happened to be
 * lying in that bit of the thread's stack.
 *
 * And afterwards the service is still there: one request thrown away is one
 * request, not the end of the ones coming after it.
 */
TEST(ZeroMQFraming, AComponentAskedAboutWithThreeBytes)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    ASSERT_TRUE(answered.alive);

    const char three[3] = {0x01, 0x02, 0x03};
    ECode said = NOERROR;
    ASSERT_TRUE(Ask(socket, objectId, ZmqFunCode::GetComponentMetadata, three,
                                                    sizeof(three), said))
                    << "nothing came back of three bytes nobody asked about";
    EXPECT_TRUE(FAILED(said)) << "three bytes were answered as though they were"
                              << " a component";

    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    EXPECT_TRUE(answered.alive) << "the service went down with that request";
}

/**
 * Asked about a component with a request that is whole, and says there is no
 * component to it.
 *
 * What a CoclassID carries is the uuid of a coclass and, behind it, the
 * component that coclass belongs to; whether there is one is written down as a
 * tag, and a parcel reading such a thing comes back with nothing behind it when
 * the tag says so. Asked with that - a request anybody's own would write - what
 * is to be answered is that nothing was asked after: there is no component here
 * to look for.
 */
TEST(ZeroMQFraming, AComponentAskedAboutWithNoComponentToIt)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    ASSERT_TRUE(answered.alive);

    /**
     * Written the way the channel writes it: a parcel, and into it a CoclassID
     * whose uuid nobody need have heard of, with no component behind it.
     */
    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Remote, parcel));

    CoclassID cid;
    memset(&cid, 0, sizeof(cid));
    cid.mCid = nullptr;
    ASSERT_EQ(NOERROR, parcel->WriteCoclassID(cid));

    HANDLE written = 0;
    Long writtenSize = 0;
    ASSERT_EQ(NOERROR, parcel->GetData(written));
    ASSERT_EQ(NOERROR, parcel->GetDataSize(writtenSize));
    ASSERT_TRUE(writtenSize > 0);

    ECode said = NOERROR;
    ASSERT_TRUE(Ask(socket, objectId, ZmqFunCode::GetComponentMetadata,
                       (const char *)written, writtenSize, said))
                          << "nothing came back of a request with no component";
    EXPECT_TRUE(FAILED(said)) << "a request that says there is no component was"
                              << " answered as though it named one";

    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    EXPECT_TRUE(answered.alive) << "the service went down with that request";
}

/**
 * A call asked of the service that the service cannot carry out.
 *
 * What comes of such a call is an answer all the same. The socket a service
 * answers on is one that has to answer before it may be asked again: one
 * request left unanswered and every request after it comes back EFSM -
 * "Operation cannot be accomplished in current state" - for as long as the
 * service lives, for every peer that was calling on it, while the peer that
 * asked sits waiting for an answer that is not coming.
 *
 * What there is to say when there is nothing to say is one byte, the way every
 * other answer to a call that did not go through says so.
 */
TEST(ZeroMQFraming, ACallThatCannotBeCarriedOutIsAnswered)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    ASSERT_TRUE(answered.alive);

    /**
     * A head the size a caller writes one - three Integers and a Long, see the
     * request a proxy builds - whose magic number is nobody's.
     */
    char asked[24];
    memset(asked, 0xA5, sizeof(asked));

    ECode said = NOERROR;
    ASSERT_TRUE(Ask(socket, objectId, ZmqFunCode::Method_Invoke, asked,
                                                    sizeof(asked), said))
                    << "nothing came back of a call nobody could carry out";
    EXPECT_TRUE(FAILED(said)) << "a call that did not go through was answered"
                              << " as though it had";

    /**
     * Asked on another socket: this one asked and was answered nothing, and
     * such a socket does not ask again.
     */
    void* again = nullptr;
    ASSERT_TRUE(ConnectASocket(again));
    ASSERT_TRUE(AskWholePeerIsAlive(again, objectId, REMEMBERED, answered));
    EXPECT_TRUE(answered.alive) << "one call that could not be carried out was"
                                << " the end of every call after it";
}

/**
 * Every function code, asked with every length: what the service owes is an
 * answer.
 *
 * A service that answers nothing is not one anybody can call: the socket it
 * answers on has to answer before it may be asked again, so one request left
 * behind unanswered is the end of every request after it - for every peer, for
 * as long as the service lives - and the peer that asked is left waiting for an
 * answer that is not coming.
 *
 * So it is asked here with all of them, one at a time, the lengths a caller
 * might send and some it would not: whether a request is one it can carry out
 * is not what decides whether it is answered.
 *
 * ReleasePeer is not among them: it is the request that ends a peer, and the
 * object asked about here is the one every case above asks after.
 */
TEST(ZeroMQFraming, EveryFunctionCodeIsAnswered)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    const Integer codes[] = {ZmqFunCode::GetComponentMetadata,
                             ZmqFunCode::Method_Invoke,
                             ZmqFunCode::Actor_IsPeerAlive,
                             ZmqFunCode::Object_Release,
                             ZmqFunCode::AddService,
                             ZmqFunCode::GetService,
                             ZmqFunCode::RemoveService,
                             ZmqFunCode::RuntimeMonitor,
                             ZmqFunCode::AnswerECode,
                             0xDEAD};

    const size_t sizes[] = {1, 3, 8, 24, 64};

    char asked[64];
    memset(asked, 0xA5, sizeof(asked));

    for (Integer code : codes) {
        for (size_t size : sizes) {
            if (nullptr == socket) {
                ASSERT_TRUE(ConnectASocket(socket));
            }

            PeerState answered;
            ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED,
                                                                  answered))
                    << "the service stopped answering after code 0x" << std::hex
                    << code << " with " << std::dec << size << " bytes";

            ECode said = NOERROR;
            bool itAnswered = Ask(socket, objectId, code, asked, size, said);
            EXPECT_TRUE(itAnswered) << "nothing came back of code 0x" << std::hex
                                    << code << " with " << std::dec << size
                                    << " bytes";

            /**
             * A request the service did not answer leaves this socket unable to
             * ask again, so the requests after it are asked on another one.
             */
            if (! itAnswered) {
                zmq_close(socket);
                socket = nullptr;
            }
        }
    }
}

/**
 * How many threads this very process is running.
 *
 * The runtime keeps no count anybody can ask for, so it is asked of procfs:
 * what matters below is only whether a thread is still there.
 */
int CountOwnThreads()
{
    DIR* tasks = opendir("/proc/self/task");
    if (nullptr == tasks) {
        return -1;
    }

    int n = 0;
    struct dirent* task;
    while (nullptr != (task = readdir(tasks))) {
        if (('.' == task->d_name[0]) &&
                            (('\0' == task->d_name[1]) || ('.' == task->d_name[1]))) {
            continue;    // "." and ".."
        }
        n++;
    }

    closedir(tasks);
    return n;
}

/**
 * Everything is told to stop: what is owed is that they really stopped.
 *
 * The pools below the runtime run threads of their own that loop until they are
 * told otherwise, so CoStopAll() is the way down - and what it promises is that
 * nothing of it is left running afterwards. A thread that is left running does
 * not just outlive what it worked for: it goes on walking objects the process
 * is taking apart on its way out, which is how a process of this runtime once
 * went down with a SIGSEGV while the main thread was busy destroying statics
 * (static teardown, cores in /var/lib/apport/coredump).
 *
 * This case is last: CoStopAll() stops the whole process once and for all, and
 * every case above needs exactly what it stops.
 */
TEST(ZeroMQFraming, EveryThreadIsStoppedWhenEverythingIsToldToStop)
{
    void* socket = nullptr;
    Long objectId = 0;
    ASSERT_TRUE(TheServerHere(socket, objectId));

    PeerState answered;
    ASSERT_TRUE(AskWholePeerIsAlive(socket, objectId, REMEMBERED, answered));
    ASSERT_TRUE(answered.alive) << "the service has to be up here: the ZeroMQ"
                                << " side of the runtime is what is told to stop";

    int before = CountOwnThreads();
    ASSERT_GT(before, 1) << "a process with no thread count tells nothing";

    ECode ec = CoStopAll();
    EXPECT_EQ(NOERROR, ec);

    int after = CountOwnThreads();
    printf("threads before %d, after %d\n", before, after);
    fflush(stdout);

    EXPECT_GT(after, 0) << "everything stopped, itself included";
    EXPECT_LT(after, before) << "nothing stopped when everything was told to:"
                             << " " << before << " threads before, " << after
                             << " after";
}
