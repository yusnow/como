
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

#include <comoobj.h>
#include <comoobjapi.h>
#include <comoreflapi.h>
#include <comorpc.h>
#include <comointfs.h>
#include <RuntimeMonitor.h>
#include <como/core/CoreUtils.h>
#include <gtest/gtest.h>
#include <cstring>
#include <string>

#ifdef RPC_OVER_ZeroMQ_SUPPORT
#include <zmq.h>
#endif

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;

namespace {

/**
 * A command of the monitor comes in a message, and only these bytes are the
 * message: not one byte more of whatever stands behind them in the heap.
 */
#ifdef RPC_OVER_ZeroMQ_SUPPORT
class MonitorMessage
{
public:
    explicit MonitorMessage(
        /* [in] */ size_t size)
    {
        if (zmq_msg_init_size(&mMessage, size) != 0) {
            mThere = false;
            return;
        }
        mThere = true;
        mSize = size;

        /** Nothing in it ends anything until it is made to. */
        if (size > 0) {
            memset(zmq_msg_data(&mMessage), 0, size);
        }
    }

    ~MonitorMessage()
    {
        if (mThere) {
            zmq_msg_close(&mMessage);
        }
    }

    Boolean IsWritten()
    {
        return mThere;
    }

    zmq_msg_t& TheMessage()
    {
        return mMessage;
    }

    /** Twelve bytes of this are what stands in front of what it says. */
    void SayCommandIs(
        /* [in] */ RTM_CommandType command)
    {
        if (mSize < sizeof(RTM_Command)) {
            return;
        }
        RTM_Command* said = reinterpret_cast<RTM_Command*>(
                                                    zmq_msg_data(&mMessage));
        said->length = (Long)mSize;
        said->command = command;
        said->param = 0;
    }

    /** What is asked for by name, ending inside this message. */
    void SayTextIs(
        /* [in] */ const char* text)
    {
        size_t len = strlen(text) + 1;
        if (mSize < sizeof(RTM_Command) + len) {
            return;
        }
        memcpy(reinterpret_cast<Byte*>(zmq_msg_data(&mMessage)) +
                                                sizeof(RTM_Command), text, len);
    }

private:
    zmq_msg_t mMessage;
    size_t mSize = 0;
    Boolean mThere = false;
};

/**
 * What the monitor answers to a command: an answer it can be asked about, and
 * one that ends where it says it does.
 */
ECode AskTheMonitor(
    /* [in] */ RTM_CommandType command,
    /* [in] */ const char* text,
    /* [out] */ Array<Byte>& answered)
{
    size_t size = sizeof(RTM_Command) +
                        ((nullptr == text) ? 0 : (strlen(text) + 1));
    MonitorMessage question(size);
    if (! question.IsWritten()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    question.SayCommandIs(command);
    if (nullptr != text) {
        question.SayTextIs(text);
    }
    return RuntimeMonitor::RuntimeMonitorMsgProcessor(question.TheMessage(),
                                                                  answered);
}

/**
 * What comes back from CMD_BY_STRING is text, and it has to end inside what was
 * handed over: an answer that does not end is not one that can be read.
 */
Boolean AnswerIsText(
    /* [in] */ const Array<Byte>& answered)
{
    const Byte* bytes = answered.GetPayload();
    if (nullptr == bytes) {
        return false;
    }
    Integer length = answered.GetLength();
    if (length < 1) {
        return false;
    }
    return (nullptr != memchr(bytes, '\0', (size_t)length));
}

#endif // RPC_OVER_ZeroMQ_SUPPORT

/**
 * A method that says it is being watched, the way a method of a component says
 * it: what stands at its first line, and what it leaves behind is what RtmLog
 * is asked about. Who it is a method of goes in too, and a watcher that is
 * given nothing to ask about says nothing about that - it does not ask about
 * itself.
 */
void AMethodThatIsWatched(
    /* [in] */ IInterface* object)
{
    RuntimeMonitor_Log(object);
}

} // namespace

#ifdef RPC_OVER_ZeroMQ_SUPPORT

/**
 * The monitor is started the first time something asks it for something, and
 * until then there is nothing of it: no log, and no queues. Everything a
 * command reads is what that would have been, so what is asked here is asked
 * in a process where nothing has asked the monitor for anything yet - which is
 * why it is the first thing in this binary, and why it has a binary of its own.
 */
TEST(MonitorCommand, AskedBeforeAnythingHasAskedItForAnything)
{
    /**
     * A method watched in a process where the monitor was never asked for
     * anything: what it writes has nowhere to go, and saying so is not the
     * same as writing into nothing.
     */
    AMethodThatIsWatched(nullptr);

    Array<Byte> answered;
    ECode ec = AskTheMonitor(RTM_CommandType::CMD_BY_STRING, "RtmLog=1",
                             answered);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(AnswerIsText(answered));

    /**
     * The same question asked of the queues of the calls: nothing is in them,
     * and "nothing is in them" is not a question anybody asked in vain.
     */
    Array<Byte> dumped;
    EXPECT_EQ(NOERROR, AskTheMonitor(
                  RTM_CommandType::CMD_Server_Dump_InvokeMethod, nullptr,
                  dumped));
    if (nullptr != dumped.GetPayload()) {
        EXPECT_STREQ("[]", (const char*)dumped.GetPayload());
    }
}

/**
 * A command the monitor does not answer is not one it carried out. Whether the
 * monitor of a peer is to be started or stopped is asked of the peer and not of
 * the queues here, and a command of the client is a command of the client:
 * neither may be answered with the word that it was done.
 */
TEST(MonitorCommand, ACommandItDoesNotAnswerIsRefused)
{
    const RTM_CommandType notAnsweredHere[] = {
        RTM_CommandType::CMD_Server_Activate_InvokeMethod,
        RTM_CommandType::CMD_Server_Deactivate_InvokeMethod,
        RTM_CommandType::CMD_Client_Activate_InvokeMethod,
        RTM_CommandType::CMD_Client_Deactivate_InvokeMethod,
        RTM_CommandType::CMD_Client_InvokeMethod,
        RTM_CommandType::CMD_Client_Dump_InvokeMethod,
    };

    for (RTM_CommandType command : notAnsweredHere) {
        Array<Byte> answered;
        ECode ec = AskTheMonitor(command, nullptr, answered);
        EXPECT_TRUE(FAILED(ec)) << "command 0x" << std::hex
                                << (unsigned)command;
    }
}

/**
 * What the commands it does answer say: the log of the methods that were
 * watched, the log of what the runtime said while it ran, and the two tables
 * of the objects this process holds.
 */
TEST(MonitorCommand, WhatWasWatchedComesBackWhenItIsAskedFor)
{
    ASSERT_EQ(NOERROR, RuntimeMonitor::StartMonitorOnce());

    AMethodThatIsWatched(nullptr);

    Array<Byte> answered;
    ASSERT_EQ(NOERROR, AskTheMonitor(RTM_CommandType::CMD_BY_STRING,
                                     "RtmLog=1", answered));
    ASSERT_TRUE(AnswerIsText(answered));
    std::string said = (const char*)answered.GetPayload();
    EXPECT_NE(std::string::npos, said.find("\"tag\"")) << said;
    EXPECT_NE(std::string::npos, said.find("AMethodThatIsWatched")) << said;
}

TEST(MonitorCommand, WhatWasLoggedWhileItRanComesBackWhenItIsAskedFor)
{
    ASSERT_EQ(NOERROR, RuntimeMonitor::StartMonitorOnce());

    /**
     * What the runtime says while it runs is what the monitor takes down, and
     * it is taken down by the same door a command of the monitor reads it
     * through.
     */
    const char* saidByTheRuntime = "said by the runtime while it ran";
    RuntimeMonitor::WriteLog(saidByTheRuntime, strlen(saidByTheRuntime));

    Array<Byte> answered;
    ASSERT_EQ(NOERROR, AskTheMonitor(RTM_CommandType::CMD_BY_STRING,
                                     "ComoLogger=1", answered));
    ASSERT_TRUE(AnswerIsText(answered));
    EXPECT_NE(std::string::npos,
              std::string((const char*)answered.GetPayload()).find(
                                                        saidByTheRuntime));
}

/**
 * The two tables of the objects this process holds: what it has put up for
 * others, and what it is holding of theirs. Nothing may be in either of them,
 * and that is an answer like any other - what is asked here is that it is
 * answered, and answered in words that end.
 *
 * A name nobody knows is not refused by the text of a command: it is a name
 * nobody knows, and there is nothing of it to say.
 */
TEST(MonitorCommand, TheObjectsItKnowsOfAreAnsweredFor)
{
    ASSERT_EQ(NOERROR, RuntimeMonitor::StartMonitorOnce());

    const char* asked[] = { "ExportObject=1", "ImportObject=1",
                            "NoSuchThing=1" };

    for (const char* one : asked) {
        Array<Byte> answered;
        ECode ec = AskTheMonitor(RTM_CommandType::CMD_BY_STRING, one,
                                 answered);
        EXPECT_EQ(NOERROR, ec) << one;
        EXPECT_TRUE(AnswerIsText(answered)) << one;
        printf("monitor answered %-16s : %s\n", one,
               (nullptr == answered.GetPayload()) ? "(nothing)"
                        : (const char*)answered.GetPayload());
    }
}

#endif // RPC_OVER_ZeroMQ_SUPPORT

/**
 * A command of the monitor that goes out over a channel: what is asked of the
 * channel is to carry it to the other side and bring back what that one
 * answers. Over DBus there is no door it goes through, and the one thing that
 * may not be said about it is that it was carried out - a caller cannot tell
 * "done, with nothing to say" from "never went anywhere", and what it asked
 * for here is the monitor of a peer being turned on.
 */
TEST(MonitorCommand, AServerCommandOverDBusIsRefusedAndNotPretended)
{
    AutoPtr<IInterface> object = CoreUtils::Box((Integer)7);
    ASSERT_TRUE(nullptr != object);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(nullptr != stub);

    AutoPtr<IInterfacePack> ipack;
    ASSERT_EQ(NOERROR, CoMarshalInterface(object, RPCType::Local, ipack));
    ASSERT_TRUE(nullptr != ipack);

    AutoPtr<IProxy> proxy;
    ASSERT_EQ(NOERROR, CoCreateProxy(ipack, RPCType::Local, nullptr, proxy));
    ASSERT_TRUE(nullptr != proxy);

    Array<Byte> request;
    ASSERT_EQ(NOERROR, RuntimeMonitor::GenRtmCommand(
                           RTM_CommandType::CMD_Server_Activate_InvokeMethod,
                           0, (const char*)"", request));

    Array<Byte> response;
    ECode ec = proxy->MonitorRuntime(request, response);
    EXPECT_TRUE(FAILED(ec)) << "answered 0x" << std::hex << ec;
    if (SUCCEEDED(ec)) {
        /**
         * What was said back, if it was said at all, cannot be told from a
         * command that never went anywhere.
         */
        printf("the channel said 0x%X and answered %lld byte(s)\n", ec,
                                                        response.GetLength());
    }
}


int main(
    int argc,
    char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
