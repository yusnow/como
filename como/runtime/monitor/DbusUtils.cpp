//=========================================================================
// Copyright (C) 2024 The C++ Component Model(COMO) Open Source Project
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

#include "util/comolog.h"
#include <comoapi.h>
#include "DbusUtils.h"
#include "RuntimeMonitor.h"
#include <pthread.h>
#include <time.h>

namespace como {

DBusConnection *DbusUtils::mConn = nullptr;
std::unordered_set<std::string> DbusUtils::mMatchRules;
pthread_mutex_t DbusUtils::mMatchRulesLock = PTHREAD_MUTEX_INITIALIZER;

/**
 * dbus_connection_read_write() is given how long it may wait, and it comes
 * back as soon as there is anything to read - which may be a message that is
 * not the one being waited for. So the time that was given is not spent by one
 * call of it, and what is left of it is what the next one is given: the clock
 * is asked here, and it is the monotonic one, because a wait is a length of
 * time and not a place on the wall clock.
 */
static Long MillisecondsLeft(
    /* [in] */ Long deadline)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    Long now = ts.tv_sec * 1000 + ts.tv_nsec / 1000000;

    return (deadline > now) ? (deadline - now) : 0;
}

static Long DeadlineAfter(
    /* [in] */ int milliseconds)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000 + milliseconds;
}

DBusConnection *DbusUtils::GetConnection()
{
    if (nullptr != mConn) {
        return mConn;
    }

    DBusError err;
    dbus_error_init(&err);

    mConn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("DbusUtils::GetConnection",
                                            "Connection Error: %s", err.message);
        dbus_error_free(&err);
    }
    if (nullptr != mConn) {
        /**
         * A connection nobody reads is one the bus stops writing to: the
         * socket fills up and the daemon drops what it cannot hand over.
         * Whoever listens is asked to call ListenForMsg() often, and this
         * side sends without waiting for an answer of its own either.
         */
        dbus_connection_flush(mConn);
    }

    return mConn;
}

Boolean DbusUtils::AddMatchRule(const char *signalName)
{
    if (nullptr == signalName) {
        return FALSE;
    }

    pthread_mutex_lock(&mMatchRulesLock);
    Boolean asked = 0 != mMatchRules.count(std::string(signalName));
    if (! asked) {
        mMatchRules.insert(std::string(signalName));
    }
    pthread_mutex_unlock(&mMatchRulesLock);

    if (asked) {
        return TRUE;
    }

    /**
     * What is asked for is this one signal: a rule that leaves the sender out
     * (`sender=`) would ask for it from every process but this one, and the
     * monitor is asked about this process as much as about any other.
     */
    char rule[512];
    snprintf(rule, sizeof(rule),
             "type='signal',interface='%s',member='%s',path='%s'",
             MONITOR_INTERFACE_PATH, signalName, MONITOR_OBJECT_PATH);

    DBusError err;
    dbus_error_init(&err);
    dbus_bus_add_match(mConn, rule, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("DbusUtils::AddMatchRule", "Match Error: %s (%s)",
                                                        err.message, rule);
        dbus_error_free(&err);
        return FALSE;
    }

    dbus_connection_flush(mConn);
    return TRUE;
}

/**
 * What the monitor said about a command, put back on the bus for whoever
 * asked. Nothing is put there when the command was not carried out: an answer
 * that says nothing of it looks like one that was, and whoever asked is then
 * told that something happened which did not.
 */
static void AnswerTheCommand(
    /* [in] */ DBusMessage *msg)
{
    Array<Byte> resBuffer;

    ECode ec = RuntimeMonitor::RuntimeMonitorDBusMessageProcessor(*msg,
                                                                  resBuffer);
    if (FAILED(ec)) {
        Logger::E("DbusUtils::AnswerTheCommand",
                  "A command of the monitor was not carried out, ECode: 0x%X",
                  ec);
        return;
    }

    /**
     * What is sent is what the monitor said, which is allowed to be nothing
     * at all: a command that turns a light on is answered by the word that it
     * did, and there are no bytes to that. SendSignalWithArray() refuses to
     * send a pointer that is nothing, so an answer with no bytes in it is
     * given one to stand on.
     */
    const Byte *bytes = resBuffer.GetPayload();
    Integer size = resBuffer.GetLength();
    if (nullptr == bytes) {
        bytes = reinterpret_cast<const Byte*>("");
        size = 0;
    }

    int ret = DbusUtils::SendSignalWithArray(DbusUtils::MONITOR_ANSWER_SIGNAL,
                                             bytes, (int)size);
    if (ret < 0) {
        Logger::E("DbusUtils::AnswerTheCommand",
                  "The answer of a command was not sent: %d", ret);
    }
}

/**
 * SendSignalWithArray
 */
int DbusUtils::SendSignalWithArray(const char *signalName, const void* data, int size)
{
    DBusMessage    *msg;
    DBusMessageIter args, subArg;

    if ((nullptr == signalName) || (nullptr == data)) {
        return -1;
    }

    if (nullptr == GetConnection()) {
        return -2;
    }

    msg = dbus_message_new_signal(MONITOR_OBJECT_PATH,
                                            MONITOR_INTERFACE_PATH, signalName);
    if (nullptr == msg) {
        Logger::E("DbusUtils::SendSignalWithArray", "Message Null");
        return -3;
    }

    dbus_message_iter_init_append(msg, &args);

    int iRet = 0;
    do {
        if (size < 0) {
            if (! dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &data)) {
                Logger::E("DbusUtils::SendSignalWithArray", "Out of Memory!");
                iRet = -4;
                break;
            }
        }
        else {
            if (! dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                           DBUS_TYPE_BYTE_AS_STRING, &subArg)) {
                Logger::E("DbusUtils::SendSignalWithArray", "Out of Memory!");
                iRet = -4;
                break;
            }
            if (! dbus_message_iter_append_fixed_array(&subArg,
                                                 DBUS_TYPE_BYTE, &data, size)) {
                Logger::E("DbusUtils::SendSignalWithArray", "Out of Memory!");
                iRet = -4;
                break;
            }

            if (! dbus_message_iter_close_container(&args, &subArg)) {
                Logger::E("DbusUtils::SendSignalWithArray", "Out of Memory!");
                iRet = -4;
                break;
            }
        }

        if (! dbus_connection_send(mConn, msg, nullptr)) {
            Logger::E("DbusUtils::SendSignalWithArray", "Out of Memory!");
            iRet = -5;
            break;
        }
    } while(0);

    dbus_connection_flush(mConn);
    dbus_message_unref(msg);

    return iRet;
}

/**
 * ListenForMessages
 */
DBusMessage *DbusUtils::ListenForMsg(const char *signalName, int milliseconds)
{
    if (nullptr == signalName) {
        return nullptr;
    }

    if (nullptr == GetConnection()) {
        return nullptr;
    }

    if (! AddMatchRule(signalName)) {
        return nullptr;
    }

    Long deadline = DeadlineAfter(milliseconds);

    while (true) {
        int left = (int)MillisecondsLeft(deadline);

        if (! dbus_connection_read_write(mConn, left)) {
            /**
             * FALSE is said when there is nothing to write to any more: the
             * connection is closed, and waiting on it is waiting for
             * something that cannot come.
             */
            return nullptr;
        }

        DBusMessage *msg;
        while (nullptr != (msg = dbus_connection_pop_message(mConn))) {
            if (dbus_message_is_signal(msg, MONITOR_INTERFACE_PATH, signalName)) {
                AnswerTheCommand(msg);
                return msg;
            }

            /**
             * A message that is not the one being waited for is one this
             * connection was given all the same, and it is this connection's
             * to give back. It used to be left here instead, which is one
             * message lost for every message that came by - and the waiting
             * ended at the first of them, though the time was not up.
             */
            dbus_message_unref(msg);
        }

        if (0 == left) {
            return nullptr;
        }
    }
}

} // namespace como
