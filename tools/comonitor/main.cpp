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
 * comonitor: read what the monitor of a COMO runtime is writing, and go on
 * reading it.
 *
 * There are two doors to that, and the same commands go in by either one:
 *
 *   -t zmq    A peer, named by --service, is asked through its proxy
 *             (IProxy::MonitorRuntime), and that peer alone answers. What is
 *             asked about is the process that serves the calls, and about the
 *             process that makes them - the client side of a command is
 *             answered out of this process' own queue, see CProxy.
 *
 *   -t dbus   A command is a signal on the session bus
 *             (COMO_Monitor_Command), and what is answered comes back on it
 *             under another name (COMO_Monitor_Answer). Nobody in particular
 *             is asked: every COMO process on the bus that is listening
 *             answers, and each answer knows who it came from. Two names
 *             because an answer is not a command - a process that took its own
 *             answer for one would ask itself again, forever.
 *
 * What comes back is not always the same shape, and what is done with it is
 * said by what was asked for: a percentage and two numbers for `cpu`, a text
 * for `log` and the rest of the commands that are asked for by name, and a
 * record of one call for `invoke-*`. See Show().
 *
 * Nothing here is what the runtime would say for itself: every byte that is
 * read out of an answer is read out of a copy of it, and a struct is never
 * read at an address the answer did not come aligned for - RTM_CpuMemoryStatus
 * and RTM_InvokeMethod are both `#pragma pack(4)`, and a Long standing four
 * bytes into one is not eight-aligned.
 */

/**
 * What the monitor is, and what it is asked with, is said in headers that ask
 * for the runtime's own first: an AutoPtr and an IParcel are named in
 * RuntimeMonitor.h, and they are named by comosp.h.
 */
#include <comoapi.h>
#include <comosp.h>
#include <comointfs.h>
#include <ServiceManager.h>

#include "RuntimeMonitor.h"
#include "DbusUtils.h"
#include "ComoConfig.h"
#include "ComoerrorHelper.h"
// MAKE_COMORT_ECODE: what the numbers in KNOWN_ECODES are made of
#include "comoerror.h"
#include "comolog.h"

#include <dbus/dbus.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <getopt.h>
#include <string>
#include <unistd.h>
#include <vector>

using como::Array;
using como::Byte;
using como::DbusUtils;
using como::ECode;
using como::Float;
using como::Integer;
using como::Logger;
using como::Long;
using como::RTM_CommandType;
using como::RuntimeMonitor;
using jing::ServiceManager;

namespace {

/**
 * How long to go on listening after the first answer came: a command on the
 * bus is heard by everybody who is listening, and one answer is not a reason
 * to stop listening for the others.
 */
constexpr int GRACE_AFTER_AN_ANSWER_MS = 60;

/**
 * A command asked once, at the beginning, is asked again until somebody
 * answers: the process that is asked may only just have started listening,
 * and a signal sent before its match rule is on the bus is not one that is
 * delivered to it. Later asks are sent once - by then the other side is
 * listening, or it never was.
 */
constexpr int TRIES_OF_THE_FIRST_ASK = 20;
constexpr int MS_OF_ONE_TRY = 300;

volatile std::sig_atomic_t STOP = 0;

void ToldToStop(int)
{
    STOP = 1;
}

//-------------------------------------------------------------------------
// What a failure is called
//-------------------------------------------------------------------------

/**
 * The numbers an answer can come back with, named here because nobody names
 * them in a process like this one.
 *
 * The library knows these names too - it registers them from
 * ThreadPoolChannelInvoke.cpp, which is also where the three ZeroMQ ones are
 * made (see CZMQUtils.h, where they are said to be registered in that same
 * file) - but a registration is only reached by going through that pool, and
 * this process does not make its calls that way: it asks over the bus, or
 * through a peer's monitor. So a reading whose ECode was one of these came out
 * as `ec 0x800000E1 ()`: `GetEcErrorInfo` answers a number nobody registered
 * with an empty text rather than with nothing at all, and an empty text is
 * still printed.
 *
 * They are kept next to the numbers they stand for, since the headers they
 * are made in are not ones this tool can ask for (they ask for zmq.h and for
 * util/arraylist.h, neither of which is put where this tool looks). The
 * comment beside each one says whose it is.
 */
static como::ComoEcError KNOWN_ECODES[] = {
    {(ECode)MAKE_COMORT_ECODE(1, 0x1),    "RPC_CALL_TIMEOUT"},      // ThreadPoolChannelInvoke.h
    {(ECode)MAKE_COMORT_ECODE(1, 0x2),    "RPC_CALL_OUT_OF_MEMORY"},
    {(ECode)MAKE_COMORT_ECODE(0, 0xE0U),  "E_ZMQ_FUN_CODE_ERROR"},  // CZMQUtils.h
    {(ECode)MAKE_COMORT_ECODE(0, 0xE1U),  "ZMQ_BAD_REPLY_DATA"},
    {(ECode)MAKE_COMORT_ECODE(0, 0xE2U),  "ZMQ_BAD_PACKET"},
};

void NameTheCodesThatCanComeBack()
{
    como::ComoerrorHelper::RegisterEcErrors(KNOWN_ECODES,
                        (int)(sizeof(KNOWN_ECODES) / sizeof(KNOWN_ECODES[0])));
}

//-------------------------------------------------------------------------
// What is asked for
//-------------------------------------------------------------------------

/**
 * What is done with an answer is not something the answer says: what shape it
 * has is known from what was asked for.
 */
enum class Shape {
    NUMBERS,    // one RTM_CpuMemoryStatus
    TEXT,       // a text, ending in a zero byte of its own
    RECORD,     // one RTM_InvokeMethod
    ANY,        // whatever comes back, shown as it stands
};

struct Command {
    const char* name;
    RTM_CommandType type;
    const char* text;       // what a command asked for by name is asked with
    Shape shape;
    const char* what;
};

/**
 * `log` and its like are all the same command: what is asked for is said in
 * the text that goes with it, and it is read as an ini by the monitor
 * (RtmLog, ComoLogger, ExportObject, ImportObject).
 *
 * `activate` and `deactivate` are answered by the peer with nothing at all,
 * and nothing is what they are for: they turn the writing down of calls on and
 * off, which is asked of the channel that serves them.
 */
const Command COMMANDS[] = {
    { "cpu",           RTM_CommandType::CMD_Server_CpuMemoryStatus,
                                            nullptr,        Shape::NUMBERS,
      "the cpu this process is using and the memory it has taken" },
    { "log",           RTM_CommandType::CMD_BY_STRING,
                                            "RtmLog=1",     Shape::TEXT,
      "what RuntimeMonitor_Log(object) wrote down" },
    { "como-log",      RTM_CommandType::CMD_BY_STRING,
                                            "ComoLogger=1", Shape::TEXT,
      "what Logger wrote down" },
    { "export",        RTM_CommandType::CMD_BY_STRING,
                                            "ExportObject=1", Shape::TEXT,
      "the objects this process is serving" },
    { "import",        RTM_CommandType::CMD_BY_STRING,
                                            "ImportObject=1", Shape::TEXT,
      "the objects this process is holding" },
    { "invoke-server", RTM_CommandType::CMD_Server_InvokeMethod,
                                            nullptr,        Shape::RECORD,
      "one record of a call that was served" },
    { "invoke-client", RTM_CommandType::CMD_Client_InvokeMethod,
                                            nullptr,        Shape::RECORD,
      "one record of a call that was made" },
    { "dump-server",   RTM_CommandType::CMD_Server_Dump_InvokeMethod,
                                            nullptr,        Shape::TEXT,
      "every record of a call that was served, as a text" },
    { "dump-client",   RTM_CommandType::CMD_Client_Dump_InvokeMethod,
                                            nullptr,        Shape::TEXT,
      "every record of a call that was made, as a text" },
    { "activate",      RTM_CommandType::CMD_Server_Activate_InvokeMethod,
                                            nullptr,        Shape::ANY,
      "start writing the calls of this service down (zmq only)" },
    { "deactivate",    RTM_CommandType::CMD_Server_Deactivate_InvokeMethod,
                                            nullptr,        Shape::ANY,
      "stop writing the calls of this service down (zmq only)" },
};

const Command* FindCommand(const char* name)
{
    for (const Command& one : COMMANDS) {
        if (0 == strcmp(one.name, name)) {
            return &one;
        }
    }
    return nullptr;
}

//-------------------------------------------------------------------------
// The options
//-------------------------------------------------------------------------

struct Options {
    const char* transport = "dbus";
    const char* command = "cpu";
    const char* text = nullptr;     // not given: what the command says itself
    const char* service = "rpcserviceZMQ";
    int intervalMs = 1000;
    int count = 0;                  // 0: until it is told to stop
    int timeoutMs = 1000;
    int verbose = 0;
    int hex = 0;
    int serve = 0;
};

void SayWhatItIsAskedFor(const Options& opt)
{
    printf("comonitor - read what the monitor of a COMO runtime is writing\n"
           "\n"
           "usage: comonitor [options]\n"
           "\n"
           "  -t, --transport <zmq|dbus>  how to reach the runtime"
                                                       " (default: %s)\n"
           "  -c, --command <name>        what to read        (default: %s)\n"
           "  -x, --text <text>           the text of a command that is asked"
                                                          " for by name\n"
           "  -i, --interval <ms>         how often to ask    (default: %d)\n"
           "  -n, --count <n>             how many times     "
                                             " (default: %d, until stopped)\n"
           "  -w, --timeout <ms>          how long one answer is waited for"
                                                       " (default: %d)\n"
           "  -f, --format <text|hex>     how an answer is shown"
                                                          " (default: text)\n"
           "\n"
           "  zmq:\n"
           "  -s, --service <name>        which service to ask"
                                             " (default: %s)\n"
           "  -e, --endpoint <name=url>   an endpoint to name before asking\n"
           "\n"
           "  dbus:\n"
           "      --serve                 answer the commands that are asked"
                                                              " on the bus\n"
           "\n"
           "  -v, --verbose               leave the logging of the runtime be\n"
           "  -h, --help\n"
           "\n"
           "commands:\n",
           opt.transport, opt.command, opt.intervalMs, opt.count,
           opt.timeoutMs, opt.service);

    for (const Command& one : COMMANDS) {
        printf("  %-14s %s\n", one.name, one.what);
    }

    printf("\nA command that is asked for by name is asked with the text it"
           " says here;\n"
           "--text asks it with another one.\n");
}

/**
 * Whether the options were understood is answered here, and not asked again
 * later: what is left after this is what is used.
 */
int ReadOptions(int argc, char** argv, Options& opt)
{
    static const option LONG[] = {
        { "transport", required_argument, nullptr, 't' },
        { "command",   required_argument, nullptr, 'c' },
        { "text",      required_argument, nullptr, 'x' },
        { "interval",  required_argument, nullptr, 'i' },
        { "count",     required_argument, nullptr, 'n' },
        { "timeout",   required_argument, nullptr, 'w' },
        { "format",    required_argument, nullptr, 'f' },
        { "service",   required_argument, nullptr, 's' },
        { "endpoint",  required_argument, nullptr, 'e' },
        { "serve",     no_argument,       nullptr, 'S' },
        { "verbose",   no_argument,       nullptr, 'v' },
        { "help",      no_argument,       nullptr, 'h' },
        { nullptr, 0, nullptr, 0 }
    };

    std::vector<std::string> endpoints;

    int c;
    while (-1 != (c = getopt_long(argc, argv, "t:c:x:i:n:w:f:s:e:Svh",
                                                            LONG, nullptr))) {
        switch (c) {
            case 't': opt.transport = optarg;                          break;
            case 'c': opt.command = optarg;                            break;
            case 'x': opt.text = optarg;                               break;
            case 'i': opt.intervalMs = atoi(optarg);                   break;
            case 'n': opt.count = atoi(optarg);                        break;
            case 'w': opt.timeoutMs = atoi(optarg);                    break;
            case 'f': opt.hex = (0 == strcmp(optarg, "hex"));          break;
            case 's': opt.service = optarg;                            break;
            case 'e': endpoints.push_back(optarg);                     break;
            case 'S': opt.serve = 1;                                   break;
            case 'v': opt.verbose = 1;                                 break;
            case 'h':
            default:  return -1;
        }
    }

    if ((0 != strcmp(opt.transport, "zmq")) &&
                                        (0 != strcmp(opt.transport, "dbus"))) {
        fprintf(stderr, "comonitor: not a way to reach a runtime: \"%s\"\n",
                                                            opt.transport);
        return -1;
    }

    if (nullptr == FindCommand(opt.command)) {
        fprintf(stderr, "comonitor: not a command: \"%s\"\n", opt.command);
        return -1;
    }

    if (opt.intervalMs < 0) {
        opt.intervalMs = 0;
    }
    if (opt.timeoutMs <= 0) {
        opt.timeoutMs = 1;
    }

    /**
     * What an endpoint is called, and where it is: the runtime keeps no names
     * of its own, and a name that was never given is one it cannot look up -
     * which is answered as a service that is not there.
     */
    for (const std::string& one : endpoints) {
        size_t at = one.find('=');
        if (std::string::npos == at) {
            fprintf(stderr, "comonitor: an endpoint is named"
                            " \"<name>=tcp://<host>:<port>\", not \"%s\"\n",
                                                            one.c_str());
            return -1;
        }
        std::string name = one.substr(0, at);
        std::string url = one.substr(at + 1);
        if (name != ComoConfig::AddZeroMQEndpoint(name, url)) {
            fprintf(stderr, "comonitor: endpoint \"%s\" was not taken\n",
                                                            one.c_str());
            return -1;
        }
    }

    return 0;
}

//-------------------------------------------------------------------------
// What an answer is shown as
//-------------------------------------------------------------------------

/**
 * The time of a reading, as it is read: what the monitor writes is a number of
 * microseconds since 1970, and what is said here is the time it was read.
 */
std::string Now()
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);

    struct tm parts;
    char text[32];
    if ((nullptr == localtime_r(&ts.tv_sec, &parts)) ||
            (0 == strftime(text, sizeof(text), "%H:%M:%S", &parts))) {
        snprintf(text, sizeof(text), "%lld", (long long)ts.tv_sec);
    }

    char stamp[48];
    snprintf(stamp, sizeof(stamp), "%s.%03d", text,
                                        (int)(ts.tv_nsec / 1000000));
    return std::string(stamp);
}

std::string UuidText(const como::UUID& id)
{
    char text[64];
    snprintf(text, sizeof(text),
                    "%08x-%04x-%04x-%04x-%02x%02x%02x%02x%02x%02x",
                    id.mData1, id.mData2, id.mData3, id.mData4,
                    id.mData5[0], id.mData5[1], id.mData5[2],
                    id.mData5[3], id.mData5[4], id.mData5[5]);
    return std::string(text);
}

/**
 * What is not known to be a text is shown as bytes: a record of a call holds
 * the parcel of it, and what stands in a parcel is not said here.
 */
void ShowHex(const Byte* bytes, Integer size, Integer atMost)
{
    if (size > atMost) {
        size = atMost;
    }

    std::string line;
    char one[8];
    for (Integer i = 0;  i < size;  i++) {
        snprintf(one, sizeof(one), "%02x", (unsigned char)bytes[i]);
        line += one;
        if (31 == (i % 32)) {
            printf("      %s\n", line.c_str());
            line.clear();
        }
    }
    if (! line.empty()) {
        printf("      %s\n", line.c_str());
    }
}

/**
 * A text is what the monitor ends with a zero byte of its own, and what is
 * shown here is the whole of it - a run of entries that ends in zero bytes is
 * not one line, and a line is not what it is.
 */
void ShowText(const Byte* bytes, Integer size)
{
    const char* text = reinterpret_cast<const char*>(bytes);

    /**
     * An answer that does not end inside itself is not one that is read as a
     * text here: what is behind it is not part of it.
     */
    if (nullptr == memchr(text, '\0', (size_t)size)) {
        ShowHex(bytes, size, size);
        return;
    }

    /**
     * Each entry is looked for inside what is left of the answer, and not past
     * it: a text that ends in the middle of the answer is one whose last entry
     * is not ended, and asking strlen() where it ends would read on into
     * whatever stands behind the answer.
     */
    Integer at = 0;
    while (at < size) {
        const char* line = text + at;
        if ('\0' == *line) {
            at++;
            continue;
        }

        const char* end = (const char*)memchr(line, '\0', (size_t)(size - at));
        Integer len = (nullptr != end) ? (Integer)(end - line) : (size - at);

        printf("      %.*s\n", (int)len, line);
        at += len + 1;
    }
}

/**
 * One RTM_CpuMemoryStatus. Every field is copied out before it is read: the
 * struct is packed to four bytes, and a Long that stands four bytes into it is
 * not where a Long may be read from.
 */
void ShowNumbers(const Byte* bytes, Integer size)
{
    if ((Integer)sizeof(como::RTM_CpuMemoryStatus) > size) {
        printf("      %d byte(s), which is not one of these\n", (int)size);
        return;
    }

    como::RTM_CpuMemoryStatus status;
    memcpy(&status, bytes, sizeof(status));

    Float cpu = status.cpuUsagePercent;
    Long allocd = status.totalAllocdSpace;
    Long freeSpace = status.totalFreeSpace;

    printf("      cpu %.2f%%   allocd %lld B   free %lld B\n",
                    (double)cpu, (long long)allocd, (long long)freeSpace);
}

/**
 * One record of a call, which is a struct whose coclass is written as an
 * offset from the beginning of it: it is turned back into a pointer here, in
 * this process' own copy of the answer, before anything asks what it says.
 */
void ShowRecord(const Byte* bytes, Integer size)
{
    if ((Integer)sizeof(como::RTM_InvokeMethod) > size) {
        printf("      %d byte(s), which is not one record\n", (int)size);
        return;
    }

    std::vector<Byte> copy(bytes, bytes + size);
    como::RTM_InvokeMethod* record = RuntimeMonitor::DeserializeRtmInvokeMethod(
                        reinterpret_cast<como::RTM_InvokeMethod*>(copy.data()),
                                                            (size_t)size);
    if (nullptr == record) {
        printf("      %d byte(s) that are not a record anybody wrote\n",
                                                                (int)size);
        ShowHex(bytes, size, size);
        return;
    }

    Long time = record->time;
    Long uuid64 = record->uuid64;
    Integer method = record->methodIndexPlus4;
    Integer inOut = record->in_out;
    Long object = record->serverObjectId;
    Long parcel = record->sizeOfParcel;

    struct tm parts;
    char when[48];
    time_t seconds = (time_t)(time / 1000000);
    if ((nullptr == localtime_r(&seconds, &parts)) ||
            (0 == strftime(when, sizeof(when), "%H:%M:%S", &parts))) {
        snprintf(when, sizeof(when), "%lld", (long long)time);
    }

    const char* uri = "";
    if ((nullptr != record->coclassID.mCid) &&
                                (nullptr != record->coclassID.mCid->mUri)) {
        uri = record->coclassID.mCid->mUri;
    }

    printf("      at %s.%03d   %s   coclass %s %s\n",
                    when, (int)((time % 1000000) / 1000),
                    (como::RTM_ParamTransDirection::CALL_METHOD == inOut) ?
                                        "call   " : "return ",
                    uri, UuidText(record->coclassID.mUuid).c_str());
    printf("      interface %s   method %d   object %lld   id %lld"
                                        "   parcel %lld B\n",
                    UuidText(record->interfaceID_mUuid).c_str(),
                    (int)method, (long long)object, (long long)uuid64,
                                                        (long long)parcel);
}

void Show(const Command& command, const Byte* bytes, Integer size)
{
    if (size <= 0) {
        return;
    }

    switch (command.shape) {
        case Shape::NUMBERS: ShowNumbers(bytes, size);                  break;
        case Shape::TEXT:    ShowText(bytes, size);                     break;
        case Shape::RECORD:  ShowRecord(bytes, size);                   break;
        default:             ShowHex(bytes, size, size);                break;
    }
}

//-------------------------------------------------------------------------
// One reading
//-------------------------------------------------------------------------

/**
 * What one ask came back with.
 *
 * `answered` and `bytes` are two different questions, and the difference is
 * what a command that was carried out but had nothing to say is answered
 * with: over ZeroMQ that is a call that came back with no bytes in it, and
 * over D-Bus it is a command that nobody answered at all - a command that
 * found nothing to report is one the monitor says nothing about, and not
 * answering is how it says it.
 */
struct Reading {
    bool answered = false;
    std::vector<Byte> bytes;
    std::string from;
    ECode ec = 0;
};

//-------------------------------------------------------------------------
// ZeroMQ: one peer, named by a service
//-------------------------------------------------------------------------

AutoPtr<IInterface> SERVICE;
como::IProxy* PROXY = nullptr;

/**
 * The endpoints the ZeroMQ clients of this project all name, and which the
 * runtime does not know by itself: a name nobody gave is answered as a service
 * that is not there.
 */
void NameTheUsualEndpoints()
{
    ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                        std::string("tcp://127.0.0.1:8085"));
    ComoConfig::AddZeroMQEndpoint(std::string("Service1"),
                                        std::string("tcp://127.0.0.1:8082"));
    ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                        std::string("tcp://127.0.0.1:8088"));
}

bool OpenTheService(const Options& opt)
{
    if (nullptr != PROXY) {
        return true;
    }

    NameTheUsualEndpoints();

    ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                            como::String("ServiceManager"),
                            como::String(opt.service), SERVICE);
    if (FAILED(ec) || (nullptr == SERVICE)) {
        fprintf(stderr, "comonitor: no service named \"%s\": 0x%X\n"
                        "          (is the service manager running?)\n",
                                                opt.service, (unsigned)ec);
        /**
         * Nothing comes of asking again: a service that is not there is not
         * going to be there the next time either, and this is a tool that
         * asks every few hundred milliseconds.
         */
        STOP = 1;
        return false;
    }

    PROXY = como::IProxy::Probe(SERVICE);
    if (nullptr == PROXY) {
        fprintf(stderr, "comonitor: \"%s\" is not something a command can be"
                        " asked of\n", opt.service);
        STOP = 1;
        return false;
    }

    return true;
}

Reading AskOverZmq(const Options& opt, const Command& command)
{
    Reading reading;
    reading.from = opt.service;

    if (! OpenTheService(opt)) {
        reading.ec = como::E_RUNTIME_EXCEPTION;
        return reading;
    }

    Array<Byte> request;
    const char* text = (nullptr != opt.text) ? opt.text : command.text;
    ECode ec = RuntimeMonitor::GenRtmCommand(command.type, 0,
                        (nullptr != text) ? text : "", request);
    if (FAILED(ec)) {
        reading.ec = ec;
        return reading;
    }

    Array<Byte> response;
    ec = PROXY->MonitorRuntime(request, response);
    if (FAILED(ec)) {
        reading.ec = ec;
        return reading;
    }

    reading.answered = true;
    if ((nullptr != response.GetPayload()) && (0 < response.GetLength())) {
        reading.bytes.assign(response.GetPayload(),
                        response.GetPayload() + response.GetLength());
    }
    return reading;
}

//-------------------------------------------------------------------------
// D-Bus: a signal on the session bus, answered by whoever is listening
//-------------------------------------------------------------------------

DBusConnection* ASKING = nullptr;    // what a command is sent on
DBusConnection* ANSWERS = nullptr;   // what an answer is picked up from

/**
 * Two connections, and not one: a signal is not handed back to whoever sent
 * it, so the side that asks is not the side that hears what was answered.
 * Both are asked for by dbus_bus_get_private(), the way every connection of
 * COMO is: dbus_bus_get() hands the same one to everybody who asks, and a
 * connection shared with somebody else is one whose messages are taken by
 * whoever gets there first.
 */
bool OpenTheBus()
{
    if ((nullptr != ASKING) && (nullptr != ANSWERS)) {
        return true;
    }

    DBusError err;
    dbus_error_init(&err);

    ASKING = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        fprintf(stderr, "comonitor: could not get on the session bus: %s\n",
                                                            err.message);
        dbus_error_free(&err);
        return false;
    }

    ANSWERS = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        fprintf(stderr, "comonitor: could not get on the session bus: %s\n",
                                                            err.message);
        dbus_error_free(&err);
        return false;
    }

    /**
     * A signal is delivered to a connection that has asked for it, and to no
     * other: without a match rule this connection is sent nothing at all, and
     * the wait below runs out its time for an answer that was never coming.
     */
    char rule[512];
    snprintf(rule, sizeof(rule),
             "type='signal',interface='%s',member='%s',path='%s'",
             DbusUtils::MONITOR_INTERFACE_PATH, DbusUtils::MONITOR_ANSWER_SIGNAL,
             DbusUtils::MONITOR_OBJECT_PATH);

    dbus_bus_add_match(ANSWERS, rule, &err);
    if (dbus_error_is_set(&err)) {
        fprintf(stderr, "comonitor: could not ask for the answers: %s\n",
                                                            err.message);
        dbus_error_free(&err);
        return false;
    }
    dbus_connection_flush(ANSWERS);

    return true;
}

bool SendCommandBytes(const Byte* bytes, Integer size)
{
    if (nullptr == ASKING) {
        return false;
    }

    DBusMessage* msg = dbus_message_new_signal(DbusUtils::MONITOR_OBJECT_PATH,
                                              DbusUtils::MONITOR_INTERFACE_PATH,
                                              DbusUtils::MONITOR_COMMAND_SIGNAL);
    if (nullptr == msg) {
        return false;
    }

    DBusMessageIter args, subArg;
    dbus_message_iter_init_append(msg, &args);

    bool sent = false;
    do {
        if (! dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                       DBUS_TYPE_BYTE_AS_STRING, &subArg)) {
            break;
        }
        const void* data = bytes;
        if (! dbus_message_iter_append_fixed_array(&subArg, DBUS_TYPE_BYTE,
                                                       &data, (int)size)) {
            break;
        }
        if (! dbus_message_iter_close_container(&args, &subArg)) {
            break;
        }
        sent = dbus_connection_send(ASKING, msg, nullptr) ? true : false;
    } while (0);

    dbus_connection_flush(ASKING);
    dbus_message_unref(msg);

    return sent;
}

/**
 * What is waiting on the connection, taken out one at a time: a message left
 * in there is one the bus keeps from the next read, and what is not an answer
 * is not what is being waited for - the bus carries more than the monitor.
 */
void TakeTheAnswers(int slice, std::vector<Reading>& answers)
{
    if (! dbus_connection_read_write(ANSWERS, slice)) {
        return;
    }

    DBusMessage* msg;
    while (nullptr != (msg = dbus_connection_pop_message(ANSWERS))) {
        if (dbus_message_is_signal(msg, DbusUtils::MONITOR_INTERFACE_PATH,
                                        DbusUtils::MONITOR_ANSWER_SIGNAL)) {
            DBusMessageIter args;
            if (dbus_message_iter_init(msg, &args) &&
                    (DBUS_TYPE_ARRAY == dbus_message_iter_get_arg_type(&args))) {
                DBusMessageIter subArg;
                dbus_message_iter_recurse(&args, &subArg);

                Reading reading;
                reading.answered = true;
                const char* sender = dbus_message_get_sender(msg);
                reading.from = (nullptr != sender) ? sender : "";

                while (DBUS_TYPE_BYTE == dbus_message_iter_get_arg_type(&subArg)) {
                    unsigned char one;
                    dbus_message_iter_get_basic(&subArg, &one);
                    reading.bytes.push_back((Byte)one);
                    dbus_message_iter_next(&subArg);
                }
                answers.push_back(reading);
            }
        }
        dbus_message_unref(msg);
    }
}

/**
 * One command, asked on the bus, and every answer that came back for it: a
 * command on the bus is heard by everybody who is listening, so one answer is
 * not the end of it. The first answer is waited for the whole of `timeoutMs`;
 * after it, only long enough for the others to be heard.
 */
std::vector<Reading> AskOverDbus(const Options& opt, const Command& command,
                                                    int tries, int waitMs)
{
    std::vector<Reading> answers;

    if (! OpenTheBus()) {
        /**
         * A bus that cannot be got on is not one that will be there the next
         * time either, and asking again is asking every few hundred
         * milliseconds.
         */
        STOP = 1;
        Reading reading;
        reading.ec = como::E_RUNTIME_EXCEPTION;
        answers.push_back(reading);
        return answers;
    }

    const char* text = (nullptr != opt.text) ? opt.text : command.text;

    for (int i = 0;  i < tries;  i++) {
        Array<Byte> request;
        if (FAILED(RuntimeMonitor::GenRtmCommand(command.type, 0,
                        (nullptr != text) ? text : "", request))) {
            continue;
        }
        if (nullptr == request.GetPayload()) {
            continue;
        }

        if (! SendCommandBytes(request.GetPayload(), request.GetLength())) {
            continue;
        }

        int left = waitMs;
        while ((left > 0) && (0 == STOP)) {
            int slice = (left < 50) ? left : 50;
            left -= slice;

            TakeTheAnswers(slice, answers);
            if (! answers.empty()) {
                /**
                 * Not out of the window yet: whoever else is listening has
                 * had the command for as long as this one has.
                 */
                int grace = GRACE_AFTER_AN_ANSWER_MS;
                while ((0 == STOP) && (grace > 0)) {
                    int part = (grace < 20) ? grace : 20;
                    grace -= part;
                    TakeTheAnswers(part, answers);
                }
                return answers;
            }
        }

        if (0 != STOP) {
            break;
        }
    }

    return answers;
}

/**
 * The other half of the bus: answer what is asked on it, the way a process
 * with a monitor of its own does. It is what makes the pair - one comonitor
 * asking, one answering - and what a process of COMO does when it wants its
 * monitor to be asked over the bus.
 */
void ServeUntilToldNotTo()
{
    printf("comonitor: answering what is asked on the bus\n");
    fflush(stdout);

    if (FAILED(RuntimeMonitor::StartMonitorOnce())) {
        fprintf(stderr, "comonitor: the monitor did not start\n");
        return;
    }

    while (0 == STOP) {
        DBusMessage* msg = DbusUtils::ListenForMsg(
                                    DbusUtils::MONITOR_COMMAND_SIGNAL, 100);
        if (nullptr != msg) {
            dbus_message_unref(msg);
        }
    }
}

//-------------------------------------------------------------------------
// The loop
//-------------------------------------------------------------------------

/**
 * What a reading is said as, all in one place so that the two transports say
 * the same thing in the same way.
 */
void SayWhatCameBack(const Options& opt, const Command& command,
                                                        const Reading& reading)
{
    printf("[%s] %s", Now().c_str(), command.name);

    if (! reading.from.empty()) {
        printf(" from %s", reading.from.c_str());
    }

    if (! reading.answered) {
        if (0 != reading.ec) {
            /**
             * What a failure is called is worth saying: over ZeroMQ a command
             * that found nothing to report comes back as one that could not
             * be answered (E_OUT_OF_MEMORY_ERROR is what an empty queue is
             * answered with), and the number alone does not say so.
             */
            const char* what = ComoerrorHelper::GetEcErrorInfo(reading.ec);
            printf("   ec 0x%X", (unsigned)reading.ec);
            /**
             * A number nobody has a name for is answered with an empty text
             * rather than with nothing at all, so the pointer alone does not
             * say whether there was anything in it - asking only about the
             * pointer printed "ec 0x800000E1 ()", a pair of brackets standing
             * where a name was meant to be.
             */
            if ((nullptr != what) && ('\0' != what[0])) {
                printf(" (%s)", what);
            }
        }
        printf("   nothing answered\n");
    }
    else if (reading.bytes.empty()) {
        printf("   answered with nothing\n");
    }
    else {
        printf("   %d byte(s)\n", (int)reading.bytes.size());
        if (opt.hex) {
            ShowHex(reading.bytes.data(), (Integer)reading.bytes.size(),
                                (Integer)reading.bytes.size());
        }
        else {
            Show(command, reading.bytes.data(),
                                (Integer)reading.bytes.size());
        }
    }

    fflush(stdout);
}

/**
 * One ask, wherever it goes. Over ZeroMQ there is one answer and one place it
 * came from; over D-Bus there are as many as there are processes listening.
 */
int AskOnce(const Options& opt, const Command& command, int tries)
{
    if (0 == strcmp(opt.transport, "zmq")) {
        Reading reading = AskOverZmq(opt, command);
        SayWhatCameBack(opt, command, reading);
        return reading.answered ? 1 : 0;
    }

    /**
     * An ask that is made more than once is a short one each time: what is
     * waited for is whether anybody is there at all, and not whether one of
     * them is slow.
     */
    std::vector<Reading> answers = AskOverDbus(opt, command, tries,
                            (tries > 1) ? MS_OF_ONE_TRY : opt.timeoutMs);

    /**
     * Nothing coming back is worth a line of its own, and over the bus it is
     * the line that is easiest to misread: it says nobody answered, and not
     * that there was nothing to report - a command the monitor refuses, and a
     * command asked of a process that is not listening, look the same. So it
     * is said as loudly as an answer is.
     */
    if (answers.empty()) {
        SayWhatCameBack(opt, command, Reading());
        return 0;
    }

    int came = 0;
    for (const Reading& one : answers) {
        SayWhatCameBack(opt, command, one);
        if (one.answered) {
            came++;
        }
    }
    return came;
}

void SleepUntilTheNextAsk(int milliseconds)
{
    int left = milliseconds;
    while ((0 == STOP) && (left > 0)) {
        int part = (left < 50) ? left : 50;
        usleep((useconds_t)part * 1000);
        left -= part;
    }
}

} // namespace

int main(int argc, char** argv)
{
    Options opt;

    /**
     * What the runtime says about itself goes to the same stream that the
     * readings go to, and it starts out at DEBUG, which is a great deal. It is
     * quietened here; what is said while comort.so is being loaded is said
     * before there is anything here to quieten, and is not much.
     */
    Logger::SetLevel(Logger::WARNING);

    /**
     * Before anything can come back with a number on it: what those numbers
     * are called is asked for afterwards, and the looking up cannot be asked
     * to have been done first.
     */
    NameTheCodesThatCanComeBack();

    if (0 != ReadOptions(argc, argv, opt)) {
        SayWhatItIsAskedFor(opt);
        return 1;
    }

    if (opt.verbose) {
        Logger::SetLevel(Logger::DEBUG);
    }

    const Command* command = FindCommand(opt.command);

    signal(SIGINT, ToldToStop);
    signal(SIGTERM, ToldToStop);

    /**
     * The monitor of this process, too: what is asked of it over the bus is
     * answered out of what it has been writing, and it writes nothing before
     * it is started.
     */
    if ((opt.serve) || (0 == strcmp(opt.transport, "dbus"))) {
        if (FAILED(RuntimeMonitor::StartMonitorOnce())) {
            fprintf(stderr, "comonitor: the monitor did not start\n");
            return 1;
        }
    }

    if (opt.serve) {
        ServeUntilToldNotTo();
        return 0;
    }

    /**
     * A peer writes calls down only when it was told to, and it is told to
     * here rather than by hand: `activate` is a command like any other, and
     * what it asks for is a channel, not the queues - so it goes over ZeroMQ
     * and nowhere else.
     */
    if ((0 == strcmp(opt.transport, "zmq")) &&
            ((RTM_CommandType::CMD_Server_InvokeMethod == command->type) ||
             (RTM_CommandType::CMD_Server_Dump_InvokeMethod == command->type))) {
        Command turn = *command;
        turn.name = "activate";
        turn.type = RTM_CommandType::CMD_Server_Activate_InvokeMethod;
        turn.text = nullptr;
        turn.shape = Shape::ANY;

        Reading reading = AskOverZmq(opt, turn);
        if (! reading.answered) {
            fprintf(stderr, "comonitor: the writing down of calls could not be"
                            " turned on: 0x%X\n", (unsigned)reading.ec);
        }
        else {
            printf("[%s] activate   %s was told to write its calls down\n",
                                            Now().c_str(), opt.service);
        }
    }

    int asked = 0;
    int answered = 0;
    int missed = 0;

    for (int n = 0;  ((0 == opt.count) || (n < opt.count)) && (0 == STOP);  n++) {
        /**
         * The first ask is the one the other side may not be ready for: it is
         * asked again until somebody answers. Every ask after it is sent once.
         */
        int tries = (0 == n) ? TRIES_OF_THE_FIRST_ASK : 1;
        int came = AskOnce(opt, *command, tries);
        asked++;
        if (0 == came) {
            missed++;
        }
        else {
            answered += came;
        }

        if ((0 != opt.count) && (n + 1 >= opt.count)) {
            break;
        }
        SleepUntilTheNextAsk(opt.intervalMs);
    }

    printf("\ncomonitor: %d ask(s), %d answer(s), %d time(s) nothing came,"
           " over %s\n", asked, answered, missed, opt.transport);
    return 0;
}
