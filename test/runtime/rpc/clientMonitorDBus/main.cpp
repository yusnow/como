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
 * What a command of the monitor is asked over, when it does not go over a
 * channel: a signal on the session bus, which nobody in particular is sent to,
 * and what is answered comes back the same way - under another name, because
 * an answer is not a command and a process that took its own answer for one
 * would ask itself again.
 *
 * Both halves of that are here: this process listens (DbusUtils::ListenForMsg,
 * on its own thread, which is what a process with a monitor running does), and
 * it asks (on a connection of its own, which is what a tool does). Two
 * connections and not one, because a signal is not handed back to whoever sent
 * it. Nothing else is needed: no service, no service manager, no peer process.
 *
 * What is asserted is what comes back, and what does not:
 *
 *   - what the monitor wrote down about an object is what is answered when the
 *     log is asked for (asked of two coclasses, one after the other, so that
 *     what is answered is seen to be what was written and not a canned reply);
 *   - a command about the cpu and the memory is answered with one of those
 *     structs, and with nothing else;
 *   - a command that is answered somewhere else (turning the watching of a
 *     peer on) is not answered here at all - and that is the whole point of
 *     it, see the last case of RuntimeMonitor::AnswerRtmCommand();
 *   - what is not a command (too few bytes, or not bytes at all) is answered
 *     with nothing, and is not taken for one.
 */

#include "RPCTestUnitMonitor.h"
#include <comoapi.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include "ComoConfig.h"
#include "RuntimeMonitor.h"
#include "DbusUtils.h"
#include <dbus/dbus.h>
#include <atomic>
#include <iostream>
#include <thread>
#include <vector>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

using como::Array;
using como::Byte;
using como::DbusUtils;

/**
 * The component is named outside of any namespace by the generated header, and
 * the interface of it inside one: that is how cdlc writes it.
 */
using como::test::rpc::IID_IServiceMonitor;

namespace {

/**
 * The two coclasses of the component, which are the same coclass but for one
 * thing: CServiceMonitor declares a `monitor` constant in the .cdl and
 * CServiceQuiet does not. What is written into the log names the coclass, so
 * the name is what tells the two apart in an answer.
 */
AutoPtr<IInterface> WATCHED;
AutoPtr<IInterface> QUIET;

DBusConnection *ASKING = nullptr;
std::atomic<bool> LISTENING(false);
std::thread LISTENER;

/**
 * What this process does with a command that comes to it: hand it to the
 * monitor, which is what DbusUtils::ListenForMsg() is for. It is the same
 * thing every process with a monitor does, and it is here on a thread of its
 * own because listening is waiting.
 */
void ListenUntilToldNotTo()
{
    while (LISTENING.load()) {
        DBusMessage *msg = DbusUtils::ListenForMsg(
                                        DbusUtils::MONITOR_COMMAND_SIGNAL, 100);
        if (nullptr != msg) {
            dbus_message_unref(msg);
        }
    }
}

/**
 * The other side of it: a connection to ask on. It is asked for by
 * dbus_bus_get_private(), like every connection of COMO - dbus_bus_get()
 * hands the same one to everybody who asks, and a connection shared with the
 * listening side is one connection, and one connection does not hear its own
 * signals.
 */
Boolean OpenTheAskingSide()
{
    if (nullptr != ASKING) {
        return TRUE;
    }

    DBusError err;
    dbus_error_init(&err);

    ASKING = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        printf("Could not get on the session bus: %s\n", err.message);
        dbus_error_free(&err);
        return FALSE;
    }
    if (nullptr == ASKING) {
        printf("Could not get on the session bus\n");
        return FALSE;
    }

    char rule[512];
    snprintf(rule, sizeof(rule),
             "type='signal',interface='%s',member='%s',path='%s'",
             DbusUtils::MONITOR_INTERFACE_PATH, DbusUtils::MONITOR_ANSWER_SIGNAL,
             DbusUtils::MONITOR_OBJECT_PATH);

    dbus_bus_add_match(ASKING, rule, &err);
    if (dbus_error_is_set(&err)) {
        printf("Could not ask for the answers: %s\n", err.message);
        dbus_error_free(&err);
        return FALSE;
    }
    dbus_connection_flush(ASKING);

    return TRUE;
}

/**
 * What is asked, put on the bus the way a command is: an array of bytes on a
 * signal of the monitor. `bytes` of `size` are put as they are, and a command
 * that is not bytes at all is asked with a string instead - see
 * WhatIsNotACommand below.
 */
Boolean SendCommandBytes(
    /* [in] */ const Byte *bytes,
    /* [in] */ Integer size,
    /* [in] */ Boolean asBytes)
{
    if (nullptr == ASKING) {
        return FALSE;
    }

    DBusMessage *msg = dbus_message_new_signal(DbusUtils::MONITOR_OBJECT_PATH,
                                               DbusUtils::MONITOR_INTERFACE_PATH,
                                               DbusUtils::MONITOR_COMMAND_SIGNAL);
    if (nullptr == msg) {
        return FALSE;
    }

    DBusMessageIter args, subArg;
    dbus_message_iter_init_append(msg, &args);

    Boolean sent = FALSE;
    do {
        if (asBytes) {
            if (! dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                           DBUS_TYPE_BYTE_AS_STRING, &subArg)) {
                break;
            }
            const void *data = bytes;
            if (! dbus_message_iter_append_fixed_array(&subArg, DBUS_TYPE_BYTE,
                                                       &data, (int)size)) {
                break;
            }
            if (! dbus_message_iter_close_container(&args, &subArg)) {
                break;
            }
        }
        else {
            const char *text = reinterpret_cast<const char*>(bytes);
            if (! dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING,
                                                                    &text)) {
                break;
            }
        }

        sent = dbus_connection_send(ASKING, msg, nullptr) ? TRUE : FALSE;
    } while (0);

    dbus_connection_flush(ASKING);
    dbus_message_unref(msg);

    return sent;
}

/**
 * What comes back, if it comes. Nothing comes back as `came == FALSE`, which
 * is the answer to a command that was not carried out as much as to one that
 * was never asked.
 */
struct Answer {
    Boolean came = FALSE;
    std::vector<Byte> bytes;
};

Answer WaitForAnAnswer(
    /* [in] */ int milliseconds)
{
    Answer answer;

    if (nullptr == ASKING) {
        return answer;
    }

    int left = milliseconds;
    while (left > 0) {
        int slice = (left < 50) ? left : 50;
        left -= slice;

        if (! dbus_connection_read_write(ASKING, slice)) {
            break;
        }

        DBusMessage *msg;
        while (nullptr != (msg = dbus_connection_pop_message(ASKING))) {
            if (dbus_message_is_signal(msg, DbusUtils::MONITOR_INTERFACE_PATH,
                                            DbusUtils::MONITOR_ANSWER_SIGNAL)) {
                DBusMessageIter args;
                if (dbus_message_iter_init(msg, &args) &&
                        (DBUS_TYPE_ARRAY == dbus_message_iter_get_arg_type(&args))) {
                    DBusMessageIter subArg;
                    dbus_message_iter_recurse(&args, &subArg);

                    answer.came = TRUE;
                    while (DBUS_TYPE_BYTE ==
                                dbus_message_iter_get_arg_type(&subArg)) {
                        unsigned char one;
                        dbus_message_iter_get_basic(&subArg, &one);
                        answer.bytes.push_back((Byte)one);
                        dbus_message_iter_next(&subArg);
                    }
                }
            }
            dbus_message_unref(msg);

            if (answer.came) {
                return answer;
            }
        }
    }

    /**
     * Whatever else was answered before is not this answer: a command asked
     * once is answered once, and the waits below are long enough that it has
     * come by now.
     */
    return answer;
}

/**
 * One command of the monitor, asked until it is answered: a signal that is
 * sent before the other side has asked the bus for it is not one that is
 * delivered, and the listening side is started at the same time as everything
 * else here.
 */
Answer Ask(
    /* [in] */ como::RTM_CommandType command,
    /* [in] */ const char *text,
    /* [in] */ Integer tries)
{
    for (Integer i = 0;  i < tries;  i++) {
        Array<Byte> request;
        if (FAILED(como::RuntimeMonitor::GenRtmCommand(command, 0, text,
                                                       request))) {
            continue;
        }
        if (nullptr == request.GetPayload()) {
            continue;
        }

        if (! SendCommandBytes(request.GetPayload(), request.GetLength(), TRUE)) {
            continue;
        }

        Answer answer = WaitForAnAnswer(300);
        if (answer.came) {
            return answer;
        }
    }

    return Answer();
}

/**
 * An object of one of the two coclasses, made here and not through any
 * service: what is asked about is what the monitor writes down about an
 * object, and an object is enough for that.
 */
AutoPtr<IInterface> MakeObject(
    /* [in] */ const char *coclassName)
{
    AutoPtr<IMetaComponent> component;
    ECode ec = CoGetComponentMetadata(CID_RPCTestUnitMonitor, nullptr, component);
    if (FAILED(ec) || (nullptr == component)) {
        return nullptr;
    }

    AutoPtr<IMetaCoclass> klass;
    ec = component->GetCoclass(String(coclassName), klass);
    if (FAILED(ec) || (nullptr == klass)) {
        return nullptr;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_IServiceMonitor, &object);
    if (FAILED(ec)) {
        return nullptr;
    }
    return object;
}

/**
 * A method that says it is being watched, the way a method of a component says
 * it: what stands at its first line. Who it is a method of is asked of the
 * object, and goes into the log with it.
 */
void AMethodThatIsWatched(
    /* [in] */ IInterface *object)
{
    RuntimeMonitor_Log(object);
}

String WhatWasSaid(
    /* [in] */ const Answer& answer)
{
    if (answer.bytes.empty()) {
        return String("");
    }
    return String(reinterpret_cast<const char*>(answer.bytes.data()),
                  (Integer)answer.bytes.size());
}

} // namespace

/**
 * The monitor has to be there to be asked: what it answers out of is what it
 * has been writing, and it writes nothing before it is started.
 */
TEST(MonitorOverDbus, WhatIsAnsweredBeforeAnythingIsAsked)
{
    EXPECT_EQ(NOERROR, como::RuntimeMonitor::StartMonitorOnce());

    ASSERT_TRUE(OpenTheAskingSide());

    WATCHED = MakeObject("como::test::rpc::CServiceMonitor");
    QUIET = MakeObject("como::test::rpc::CServiceQuiet");

    ASSERT_TRUE(WATCHED != nullptr)
              << "the component and its coclasses are what is asked about here";
    ASSERT_TRUE(QUIET != nullptr);
}

/**
 * What the log is asked about is answered out of the log, and out of nothing
 * else: what was written down about one coclass is not what comes back about
 * the other one, and the second answer is not the first one again.
 */
TEST(MonitorOverDbus, WhatTheLogSaysIsWhatIsAnswered)
{
    ASSERT_TRUE(WATCHED != nullptr);
    ASSERT_TRUE(QUIET != nullptr);

    AMethodThatIsWatched(WATCHED);
    Answer answer = Ask(como::RTM_CommandType::CMD_BY_STRING, "RtmLog=1", 40);
    ASSERT_TRUE(answer.came)
              << "the log was asked for and nothing was answered";

    String said = WhatWasSaid(answer);
    EXPECT_LT(0, said.GetByteLength())
              << "what was written down about a watched method was asked for,"
                 " and what came back was " << (long long)answer.bytes.size()
              << " byte(s) of nothing at all";
    EXPECT_NE(-1, said.IndexOf("CServiceMonitor"))
              << "a method of CServiceMonitor was watched, and what came back"
                 " does not name it: \"" << said.string() << "\"";
    EXPECT_EQ(-1, said.IndexOf("CServiceQuiet"))
              << "no method of CServiceQuiet was watched yet, and what came"
                 " back names it anyway";

    /**
     * And then the other one, in the same way: what is answered is what was
     * written down last, and not what was written down first.
     */
    AMethodThatIsWatched(QUIET);
    Answer second = Ask(como::RTM_CommandType::CMD_BY_STRING, "RtmLog=1", 40);
    ASSERT_TRUE(second.came);
    EXPECT_NE(-1, WhatWasSaid(second).IndexOf("CServiceQuiet"))
              << "a method of CServiceQuiet was watched, and what came back"
                 " does not name it: \"" << WhatWasSaid(second).string() << "\"";
}

/**
 * A command about the cpu and the memory is answered with one struct of that
 * kind, and with nothing else: what is asked for is two numbers and a
 * percentage, not a text.
 */
TEST(MonitorOverDbus, WhatIsAnsweredToACommandAboutTheCpuAndTheMemory)
{
    ASSERT_TRUE(OpenTheAskingSide());

    Answer answer = Ask(como::RTM_CommandType::CMD_Server_CpuMemoryStatus, "", 40);
    ASSERT_TRUE(answer.came)
              << "the cpu and the memory were asked for and nothing was"
                 " answered";

    ASSERT_EQ((Integer)sizeof(como::RTM_CpuMemoryStatus),
              (Integer)answer.bytes.size())
              << "what came back is not one RTM_CpuMemoryStatus";

    /**
     * What is asserted of the three numbers is only that they are numbers and
     * not nonsense: what they are depends on the machine and on who is being
     * asked - under a sanitizer `mallinfo2()` answers with zeros (the
     * allocator being asked is not the one that answers), and a process that
     * is waiting on a bus is using no cpu at all, which is a percentage of
     * zero and not a failure.
     *
     * They are copied out one at a time because `RTM_CpuMemoryStatus` is
     * `#pragma pack(4)`: a Long standing at offset 4 is not 8-aligned, and
     * UBSan says so about every reference that is bound to it.
     */
    como::RTM_CpuMemoryStatus status;
    memcpy(&status, answer.bytes.data(), sizeof(status));
    como::Long allocdSpace = status.totalAllocdSpace;
    como::Long freeSpace = status.totalFreeSpace;
    como::Float cpuUsagePercent = status.cpuUsagePercent;

    EXPECT_LE(0, cpuUsagePercent);
    EXPECT_LE(0, allocdSpace);
    EXPECT_LE(0, freeSpace);
}

/**
 * A command that is answered somewhere else is not one that was carried out
 * here, and it must not look like one: what is asked of this process is to
 * watch the calls it serves, and that is asked of the channel that serves
 * them, not of the queues. Nothing is answered, and nothing is what has to
 * come back.
 */
TEST(MonitorOverDbus, ACommandThatIsNotAnsweredHereIsNotCarriedOut)
{
    ASSERT_TRUE(OpenTheAskingSide());

    /**
     * First a command that is answered, so that what is asserted below is not
     * "nothing came" for want of anybody listening.
     */
    ASSERT_TRUE(Ask(como::RTM_CommandType::CMD_Server_CpuMemoryStatus, "", 40).came);

    for (como::RTM_CommandType command :
            { como::RTM_CommandType::CMD_Server_Activate_InvokeMethod,
              como::RTM_CommandType::CMD_Server_Deactivate_InvokeMethod,
              como::RTM_CommandType::CMD_Client_Activate_InvokeMethod }) {
        Array<Byte> request;
        ASSERT_EQ(NOERROR, como::RuntimeMonitor::GenRtmCommand(command, 0, "",
                                                               request));
        ASSERT_TRUE(SendCommandBytes(request.GetPayload(), request.GetLength(),
                                                                        TRUE));

        EXPECT_FALSE(WaitForAnAnswer(600).came)
                  << "a command that is answered nowhere here (0x"
                  << std::hex << (unsigned)command << std::dec
                  << ") was answered all the same";
    }
}

/**
 * What is not a command is not taken for one: fewer bytes than a command
 * takes, and an argument that is not bytes at all. Both are answered with
 * nothing - the second one is what a signal that was meant for something else
 * looks like, and there is a bus full of those.
 */
TEST(MonitorOverDbus, WhatIsNotACommandIsAnsweredWithNothing)
{
    ASSERT_TRUE(OpenTheAskingSide());
    ASSERT_TRUE(Ask(como::RTM_CommandType::CMD_Server_CpuMemoryStatus, "", 40).came);

    /**
     * Fewer bytes than the header of a command.
     */
    Byte few[4] = { 0x04, 0x00, 0x00, 0x00 };
    ASSERT_TRUE(SendCommandBytes(few, 4, TRUE));
    EXPECT_FALSE(WaitForAnAnswer(600).came)
              << "four bytes were taken for a command and answered";

    /**
     * And bytes of the right number, given as a string instead of an array.
     */
    Array<Byte> request;
    ASSERT_EQ(NOERROR, como::RuntimeMonitor::GenRtmCommand(
                        como::RTM_CommandType::CMD_Server_CpuMemoryStatus, 0, "",
                                                                request));
    ASSERT_TRUE(SendCommandBytes(request.GetPayload(), request.GetLength(), FALSE));
    EXPECT_FALSE(WaitForAnAnswer(600).came)
              << "a string was taken for a command and answered";
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);

    LISTENING.store(true);
    LISTENER = std::thread(ListenUntilToldNotTo);

    int failed = RUN_ALL_TESTS();

    LISTENING.store(false);
    LISTENER.join();

    if (nullptr != ASKING) {
        dbus_connection_close(ASKING);
        dbus_connection_unref(ASKING);
        ASKING = nullptr;
    }

    return failed;
}
