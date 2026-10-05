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

#ifndef __COMO_DBUSUTILS_H__
#define __COMO_DBUSUTILS_H__

#include <dbus/dbus.h>
#include "comodef.h"
#include "comotypes.h"
#include <string>
#include <unordered_set>

namespace como {

/**
 * What the monitor of a process is asked, and what it says back, go over the
 * session bus: there is no one in particular to send a message to, so both of
 * them are signals - one to ask, one to answer - and everyone who is listening
 * hears both. Which is which is said by the name of the signal.
 */
/**
 * COM_PUBLIC because a process that asks the monitor over the bus asks it
 * through this class: in a tree built with hidden visibility (which is what is
 * shipped) a class that is not marked is not one anybody outside comort.so can
 * link against.
 */
class COM_PUBLIC DbusUtils {
public:
    static int SendSignalWithArray(const char *signalName, const void* data, int size);

    /**
     * Wait up to `milliseconds` for a signal named `signalName`, and when one
     * comes, hand it to the monitor of this process to be answered: what the
     * monitor says back is put on the bus under MONITOR_ANSWER_SIGNAL, for
     * whoever asked to pick up. A command that was not carried out is not
     * answered at all, see AnswerTheCommand() in DbusUtils.cpp.
     *
     * What comes back is the message that was answered, and it belongs to
     * whoever called: dbus_message_unref() it when it is no longer asked
     * about. Nothing comes back (nullptr) when nothing was asked within the
     * time that was given.
     */
    static DBusMessage *ListenForMsg(const char *signalName, int milliseconds);

    static constexpr const char* MONITOR_OBJECT_PATH = "/como/monitor/CRuntime";
    static constexpr const char* MONITOR_INTERFACE_PATH = "como.monitor.IRuntime";

    /**
     * The one a command is asked by, and the one it is answered by. They are
     * two: what is answered is heard by everyone who is listening for
     * commands, and an answer is not a command - a process that took its own
     * answer for one would ask itself again, forever.
     */
    static constexpr const char* MONITOR_COMMAND_SIGNAL = "COMO_Monitor_Command";
    static constexpr const char* MONITOR_ANSWER_SIGNAL = "COMO_Monitor_Answer";

private:
    /**
     * The connection this side of the monitor speaks on. It is asked for by
     * dbus_bus_get_private(), the way every other connection of COMO is
     * (see CDBusChannel.cpp): dbus_bus_get() hands the same connection to
     * everybody who asks, and a connection shared with somebody else is one
     * whose messages are taken by whoever gets there first.
     */
    static DBusConnection *GetConnection();

    /**
     * A signal is delivered to a connection that has asked for it, and to no
     * other: without a match rule this connection is sent nothing at all, and
     * ListenForMsg() waits out its time for a signal that was never coming.
     * Asking is done once for every name, because every ask is a message to
     * the bus.
     */
    static Boolean AddMatchRule(const char *signalName);

    static DBusConnection *mConn;
    static std::unordered_set<std::string> mMatchRules;
    static pthread_mutex_t mMatchRulesLock;
};

} // namespace como

#endif // __COMO_DBUSUTILS_H__
