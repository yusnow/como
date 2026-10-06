//=========================================================================
// Copyright (C) 2022 The C++ Component Model(COMO) Open Source Project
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

#include <malloc.h>
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <ini.h>
#include <comoapi.h>
#include "comolog.h"
#include "reflHelpers.h"
#include "registry.h"
#include "CircleBuffer.h"
#include "comorpc.h"
#include "RuntimeMonitor.h"
#include "MarshalUtils.h"
#include "CpuCoreUtils.h"
#ifdef COMO_WITH_RPC
#include "DbusUtils.h"
#endif

namespace como {

// If the definitions of these two global variables are placed in class
// RuntimeMonitor, it will require references to the header CircleBuffer.h,
// which will make header RuntimeMonitor.h cumbersome
static CircleBuffer<char> *logCircleBuf = nullptr;
static CircleBuffer<char> *loggerOutputCircleBuf = nullptr;

Mutex RuntimeMonitor::rtmInvokeMethodServerQueue_Lock;
Mutex RuntimeMonitor::rtmInvokeMethodClientQueue_Lock;

/**
 * What the two queues are kept in. lwrb_init() asks for the struct and the room
 * for the records separately, and only the room was ever asked for, so the
 * struct is here. One for the calls served by this process and one for the calls
 * it makes, shared by every stub and proxy of it, see StartMonitorOnce().
 */
static lwrb_t sServerQueue;
static lwrb_t sClientQueue;

lwrb_t *RuntimeMonitor::rtmLwRB_ServerQueue = &sServerQueue;
lwrb_t *RuntimeMonitor::rtmLwRB_ClientQueue = &sClientQueue;

/**
 * The monitor writes calls into the two queues and reads them back out, and
 * StartRuntimeMonitor() is what sets all of that up. Nothing called it, so the
 * queues stayed empty and a command of the monitor found nothing to report how
 * ever many calls had been made. It is started here, the first time something
 * asks the monitor for something, and left running for the rest of the process:
 * the queues are shared, and starting it twice would drop what is in them.
 */
static RuntimeMonitor sMonitor;
static Boolean sMonitorStarted = false;
static Mutex sMonitorStartLock;

ECode RuntimeMonitor::StartMonitorOnce()
{
    Mutex::AutoLock lock(sMonitorStartLock);

    if (sMonitorStarted) {
        return NOERROR;
    }

    ECode ec = sMonitor.StartRuntimeMonitor();
    if (FAILED(ec)) {
        Logger::E("RuntimeMonitor",
                  "StartRuntimeMonitor error, ECode: 0x%X", ec);
        return ec;
    }

    sMonitorStarted = true;
    return NOERROR;
}

RuntimeMonitor::RuntimeMonitor()
{
    logCircleBuf = nullptr;
    loggerOutputCircleBuf = nullptr;
}

RuntimeMonitor::~RuntimeMonitor()
{
    if (nullptr == logCircleBuf) {
        return;
    }

    delete logCircleBuf;
    delete loggerOutputCircleBuf;

    logCircleBuf = nullptr;
    loggerOutputCircleBuf = nullptr;

    free(rtmLwRB_ServerQueue->buff);
    free(rtmLwRB_ClientQueue->buff);

    // just set buffer handle to `NULL`
    lwrb_free(rtmLwRB_ServerQueue);
    lwrb_free(rtmLwRB_ClientQueue);
}

/**
 * If the current environment is COMO_FUNCTION_SAFETY_RTOS, applying for dynamic
 * memory in this function does not matter, because it is the job of the system
 * initialization phase.
 */
ECode RuntimeMonitor::StartRuntimeMonitor()
{
    logCircleBuf = new CircleBuffer<char>(RTM_LOG_BUFFER_SIZE);
    if (nullptr != logCircleBuf) {
        ECode ec = ECode_CircleBuffer(logCircleBuf);
        if (FAILED(ec)) {
            return ec;
        }
    }
    else {
        return E_OUT_OF_MEMORY_ERROR;
    }

    loggerOutputCircleBuf = new CircleBuffer<char>(RTM_LOG_BUFFER_SIZE);
    if (nullptr != loggerOutputCircleBuf) {
        ECode ec = ECode_CircleBuffer(loggerOutputCircleBuf);
        if (FAILED(ec)) {
            delete logCircleBuf;
            logCircleBuf = nullptr;

            return ec;
        }
    }
    else {
        delete logCircleBuf;
        logCircleBuf = nullptr;

        return E_OUT_OF_MEMORY_ERROR;
    }

    // Collect the logs generated during COMO running for monitoring by RuntimeMonitor
    Logger::SetLoggerWriteLog(WriteLog);

    void *buff_data;
    buff_data = malloc(RTM_INVOKEMETHOD_QUEUE_SIZE);
    if (nullptr == buff_data) {
        delete logCircleBuf;
        delete loggerOutputCircleBuf;

        logCircleBuf = nullptr;
        loggerOutputCircleBuf = nullptr;

        return E_OUT_OF_MEMORY_ERROR;
    }
    (void)lwrb_init(rtmLwRB_ServerQueue, buff_data, RTM_INVOKEMETHOD_QUEUE_SIZE);

    void *buff_data2;
    buff_data2 = malloc(RTM_INVOKEMETHOD_QUEUE_SIZE);
    if (nullptr == buff_data2) {
        delete logCircleBuf;
        delete loggerOutputCircleBuf;

        logCircleBuf = nullptr;
        loggerOutputCircleBuf = nullptr;
        free(buff_data);

        return E_OUT_OF_MEMORY_ERROR;
    }
    (void)lwrb_init(rtmLwRB_ClientQueue, buff_data2, RTM_INVOKEMETHOD_QUEUE_SIZE);

    return NOERROR;
}

static RTM_CpuMemoryStatus GetRtmCpuMemoryStatus()
{
    RTM_CpuMemoryStatus status;
    status.cpuUsagePercent = CpuCoreUtils::GetProcCpuUsagePercent(getpid());

#if defined __GLIBC__ && defined __linux__
#if __GLIBC__ >= 2 && __GLIBC_MINOR__ >= 33
    struct mallinfo2 mi;
    mi = mallinfo2();
    status.totalAllocdSpace = mi.uordblks;
    status.totalFreeSpace = mi.fordblks;
#else
    struct mallinfo mi;
    mi = mallinfo();
    status.totalAllocdSpace = mi.uordblks;
    status.totalFreeSpace = mi.fordblks;
#endif
#endif
    return status;
}

/**
 * What was read out of a log, put into the answer.
 *
 * CircleBuffer::ReadString() reads into room the String was asked to reserve,
 * and a String is not told that it has grown: what it says about its own
 * length afterwards is what it said before, which is nothing. What was read is
 * how many bytes there are, and that is what the answer is made of here - the
 * log is a run of entries ending in zero bytes of their own, so the count is
 * the only thing that knows how far it goes.
 *
 * Answering from the length the String claims hands out one byte: the first of
 * the text, and not even ended. Whoever is given an answer like that reads past
 * it, looking for the end of it.
 */
static void AppendWhatWasRead(
    /* [in, out] */ String& answer,
    /* [in] */ const String& read,
    /* [in] */ int howMany)
{
    if (howMany <= 0) {
        return;
    }
    const char* bytes = (const char*)read;
    if (nullptr == bytes) {
        return;
    }
    answer += String(bytes, (Integer)howMany);
}

static int handler(void* user, const char* section, const char* name, const char* value)
{
    if (/*strcmp(section, "") == 0 && */strcmp(name, "ExportObject") == 0) {
        WalkExportObject(RPCType::Remote, *(String*)user);
    }
    else if (/*strcmp(section, "") == 0 && */strcmp(name, "ImportObject") == 0) {
        WalkImportObject(RPCType::Remote, *(String*)user);
    }
    else if (/*strcmp(section, "") == 0 && */strcmp(name, "RtmLog") == 0) {
        String string;
        int read = logCircleBuf->ReadString(string);
        AppendWhatWasRead(*(String*)user, string, read);
    }
    else if (/*strcmp(section, "") == 0 && */strcmp(name, "ComoLogger") == 0) {
        String string;
        int read = loggerOutputCircleBuf->ReadString(string);
        AppendWhatWasRead(*(String*)user, string, read);
    }

    return 1;
}

/**
 * RTM_CommandType::COMMAND_BY_STRING:
 *      RtmLog:
 *          RuntimeMonitor_Log(), RuntimeMonitor_Log_()
 *      ComoLogger:
 *          Logger::E(), Logger::D(), Logger::V()
 *      ImportObject:
 *          registry.sLocalImportRegistry, registry.sRemoteImportRegistry
 * RTM_CommandType::COMMAND_InvokeMethod
 *      RuntimeMonitor::WriteRtmInvokeMethod()
 */
/**
 * What a command asks for, answered out of what the monitor has been writing.
 *
 * A command is answered out of what the monitor has been writing, and
 * nothing of that is there before the monitor is started: the log and the
 * queues are set up by StartRuntimeMonitor(), and what a command reads
 * before that is nothing at all to read. Whoever hands a command in has
 * no way to know whether anybody has asked the monitor for anything yet,
 * so it is started here - see StartMonitorOnce() for why that is once.
 *
 * It is asked of the bytes of the command and of how many there are, and not
 * of a message of one channel or another: the same commands come in over
 * ZeroMQ and over D-Bus, and what they are answered with is the same.
 *
 * `size` is how many bytes there are to the whole thing, header and all: the
 * text of a command stands behind the header, and only the one who took the
 * bytes out of the message knows how far they go.
 */
/**
 * How long the record standing at the front of a queue is, which is what the
 * first eight bytes of it say.
 *
 * A record is written into a queue whole or not at all (see
 * WriteRtmInvokeMethod()), so a length that is not one a record can have -
 * shorter than its header, or longer than everything standing in the queue -
 * says the queue is not standing at the beginning of a record, and what is
 * behind those eight bytes is not a length. Asking for that many bytes is not
 * something to do: the number came out of the queue, and an allocation of it
 * is an allocation of whatever those bytes happened to say - which is a size
 * nobody asked for and no record has. What stands in the queue is given up
 * instead, so that what is asked next is asked of records and not of the
 * bytes of one.
 */
static ECode LengthOfTheRecordInFront(
    /* [in] */ lwrb_t* queue,
    /* [out] */ size_t& len)
{
    size_t full = lwrb_get_full(queue);
    if (full < sizeof(size_t)) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    if (lwrb_peek(queue, 0, &len, sizeof(size_t)) != sizeof(size_t)) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    if ((len < sizeof(RTM_InvokeMethod)) || (len > full) ||
                        (len > RuntimeMonitor::RTM_INVOKEMETHOD_QUEUE_SIZE)) {
        Logger::E("RuntimeMonitor",
                  "The queue is not standing at a record: its first eight bytes"
                  " say %zu, and %zu byte(s) stand in it. What stands in it is"
                  " given up.", len, full);
        (void)lwrb_skip(queue, full);
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

/**
 * The command and what stands behind it are asked for apart: `rtmCommand` is a
 * copy of the header, made by whoever called, and `parcel` is where the bytes
 * behind that header came from. They are not always two halves of one span -
 * the header is copied out of a ZeroMQ message because such a message starts
 * where libzmq pleased, and reading a struct out of an address that is not one
 * of its own is not a read at all (UBSan on every command over ZeroMQ:
 * "member access within misaligned address ... for type 'struct
 * RTM_Command'"). A caller that already holds the bytes somewhere a struct
 * may be read from copies nothing and hands that room over in `parcel`.
 */
static ECode AnswerRtmCommand(
    /* [in] */ const RTM_Command& rtmCommand,
    /* [in] */ const Byte* parcel,
    /* [in] */ size_t sizeParcel,
    /* [out] */ Array<Byte>& resBuffer)
{
    FAIL_RETURN(RuntimeMonitor::StartMonitorOnce());

    switch (rtmCommand.command) {
        case RTM_CommandType::CMD_BY_STRING: {
            String string;

            /**
             * What is asked for by this command is text standing behind the
             * header, and text ends at a zero byte of its own: asked where the
             * message has run out, it is looked for past the end of it, in
             * whatever memory stands there, and said back to whoever asked -
             * however far from themselves that happened to be. So the text has
             * to end inside this message, or there is no text here at all.
             */
            size_t sizeText = sizeParcel;
            if (nullptr == memchr(parcel, '\0', sizeText)) {
                Logger::E("RuntimeMonitor",
                          "The text of the command does not end in the"
                          " message: %zu byte(s)", sizeText);
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }

            // parse monitor commands
            if (ini_parse_string((const char*)parcel, handler, &string) < 0) {
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }

            Integer len = string.GetByteLength() + 1;
            resBuffer = Array<Byte>(len);
            if (! resBuffer.IsNull()) {
                /** Nothing said back is not the same as a place to copy it
                 * from: there is no text behind a String that holds none, and
                 * nothing is what memcpy is given then unless it is said so. */
                const char* whatWasSaid = (const char*)string;
                if (nullptr == whatWasSaid) {
                    whatWasSaid = "";
                }
                // resBuffer.Copy works very slowly
                memcpy(resBuffer.GetPayload(), whatWasSaid, len);
            }
            else {
                return E_OUT_OF_MEMORY_ERROR;
            }

            break;
        }
        case RTM_CommandType::CMD_Server_InvokeMethod: {
            Mutex::AutoLock lock(RuntimeMonitor::rtmInvokeMethodServerQueue_Lock);

            /**
             * What is asked is whether a record is waiting in the queue, which
             * is what the queue holds (full), not whether there is room left to
             * put one in (free): asked the wrong way round, an empty queue
             * looks readable and the peek below answers E_OUT_OF_MEMORY_ERROR.
             */
            if (lwrb_get_full(RuntimeMonitor::rtmLwRB_ServerQueue) != 0) {
                size_t len;
                FAIL_RETURN(LengthOfTheRecordInFront(
                                    RuntimeMonitor::rtmLwRB_ServerQueue, len));

                resBuffer = Array<Byte>(len);
                if (! resBuffer.IsNull()) {
                    if (lwrb_read(RuntimeMonitor::rtmLwRB_ServerQueue, resBuffer.GetPayload(), len)!= len) {
                        return E_OUT_OF_MEMORY_ERROR;
                    }
                }
                else {
                    return E_OUT_OF_MEMORY_ERROR;
                }
            }
            break;
        }
        case RTM_CommandType::CMD_Server_Dump_InvokeMethod: {
            Mutex::AutoLock lock(RuntimeMonitor::rtmInvokeMethodServerQueue_Lock);

            String strBuffer = "[";

            while (lwrb_get_full(RuntimeMonitor::rtmLwRB_ServerQueue) != 0) {
                size_t len;
                FAIL_RETURN(LengthOfTheRecordInFront(
                                    RuntimeMonitor::rtmLwRB_ServerQueue, len));

                Array<Byte> buffer = Array<Byte>(len);
                if (! buffer.IsNull()) {
                    if (lwrb_read(RuntimeMonitor::rtmLwRB_ServerQueue, buffer.GetPayload(), len) != len) {
                        return E_OUT_OF_MEMORY_ERROR;
                    }
                }
                else {
                    return E_OUT_OF_MEMORY_ERROR;
                }

                /**
                 * A record that holds no ComponentID to be read is not one to
                 * be dumped: the queue has given it up, and the record after it
                 * is what is asked about.
                 */
                if (nullptr == RuntimeMonitor::DeserializeRtmInvokeMethod(
                            reinterpret_cast<RTM_InvokeMethod*>(buffer.GetPayload()),
                                                                            len)) {
                    continue;
                }

                String str;
                ECode ec = RuntimeMonitor::DumpRtmInvokeMethod(reinterpret_cast<como::RTM_InvokeMethod*>(
                                                                buffer.GetPayload()), str);
                if (SUCCEEDED(ec)) {
                    strBuffer += (str + ",");
                }
                else {
                    return ec;
                }
            }

            if (strBuffer.GetByteLength() > 1) {
                // replace the last ',' with ']'
                char* str = (char*)strBuffer.string();
                str[strBuffer.GetByteLength() - 1] = ']';
            }
            else {
                strBuffer += "]";
            }

            resBuffer = Array<Byte>(strBuffer.GetByteLength()+1);
            if (! resBuffer.IsNull()) {
                resBuffer.CopyRaw((Byte*)strBuffer.string(), strBuffer.GetByteLength()+1);
            }
            else {
                return E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case RTM_CommandType::CMD_Server_CpuMemoryStatus: {
            RTM_CpuMemoryStatus status = GetRtmCpuMemoryStatus();
            resBuffer = Array<Byte>(sizeof(RTM_CpuMemoryStatus));
            if (! resBuffer.IsNull()) {
                // resBuffer.Copy works very slowly
                memcpy(resBuffer.GetPayload(), &status,
                                                   sizeof(RTM_CpuMemoryStatus));
            }
            else {
                return E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        default: {
            /**
             * A command this does not answer is not one it carried out. Some
             * of them are answered somewhere else - whether the monitor of a
             * peer is to be started or stopped is asked of the peer, not of
             * the queues here - and a caller has to be told which it was, so
             * that what it asked for is not taken for done.
             */
            Logger::E("RuntimeMonitor", "Not a command answered here: 0x%04X",
                                                (unsigned)rtmCommand.command);
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
    }

    return NOERROR;
}

#ifdef RPC_OVER_ZeroMQ_SUPPORT
ECode RuntimeMonitor::RuntimeMonitorMsgProcessor(zmq_msg_t& msg, Array<Byte>& resBuffer)
{
    /**
     * A command comes in a message, and how far it goes is not asked for before
     * it is read: twelve bytes of it say what is wanted, and what was read out
     * of a message that does not hold them is whatever stood beside that
     * message in the heap - which then asks whatever that happened to say. A
     * message shorter than the header is not a command anybody wrote.
     */
    size_t size = zmq_msg_size(&msg);
    if (size < sizeof(RTM_Command)) {
        Logger::E("RuntimeMonitor", "Too short to be a command: %zu byte(s)",
                                                                        size);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * The header is copied into room of its own, because the room the bytes
     * are in is one libzmq chose; what stands behind the header is read where
     * it stands, which asks nothing of the address (it is bytes being walked
     * through, not a struct laid over them).
     */
    RTM_Command command;
    memcpy(&command, zmq_msg_data(&msg), sizeof(RTM_Command));

    const Byte* parcel = reinterpret_cast<Byte*>(zmq_msg_data(&msg))
                                                        + sizeof(RTM_Command);

    return AnswerRtmCommand(command, parcel,
                                    size - sizeof(RTM_Command), resBuffer);
}
#endif

#ifdef COMO_WITH_RPC
ECode RuntimeMonitor::RuntimeMonitorDBusMessageProcessor(DBusMessage& msg,
                                                         Array<Byte>& resBuffer)
{
    /**
     * What is asked of the monitor is a signal, and it is not the only thing
     * that goes by on a bus: this one is looked at before any of it is read.
     */
    if (DBUS_MESSAGE_TYPE_SIGNAL != dbus_message_get_type(&msg)) {
        Logger::E("RuntimeMonitor", "Not a signal: %d",
                                            (int)dbus_message_get_type(&msg));
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    DBusMessageIter args;
    if (! dbus_message_iter_init(&msg, &args)) {
        Logger::E("RuntimeMonitor", "A command was asked with no argument");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (DBUS_TYPE_ARRAY != dbus_message_iter_get_arg_type(&args)) {
        Logger::E("RuntimeMonitor",
                  "What a command is asked with is an array of bytes, not type"
                  " %d", (int)dbus_message_iter_get_arg_type(&args));
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    DBusMessageIter subArg;
    dbus_message_iter_recurse(&args, &subArg);

    /**
     * An array of something wider than a byte is not the same bytes: it is
     * asked for as one, and read as one, so what is asked for is what the
     * bytes of a command are.
     */
    if (DBUS_TYPE_BYTE != dbus_message_iter_get_arg_type(&subArg)) {
        /**
         * An array with nothing in it is one of these too: there is no type
         * of element to be told of it. It is not a command either way.
         */
        Logger::E("RuntimeMonitor",
                  "The array a command came in holds type %d, not bytes",
                                (int)dbus_message_iter_get_arg_type(&subArg));
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * A byte of D-Bus is an unsigned one, and a Byte of COMO is not: nothing
     * is read through the pointer but copied out of it, so the two never meet
     * except in the memcpy() below.
     */
    unsigned char *data;
    int count;
    dbus_message_iter_get_fixed_array(&subArg, (void*)&data, &count);
    if ((nullptr == data) || (count < (int)sizeof(RTM_Command))) {
        Logger::E("RuntimeMonitor", "Too short to be a command: %d byte(s)",
                                                                    count);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * The bytes are the bus's, and they are not held: a command is answered
     * after this returns. They are also not known to begin where a
     * RTM_Command can be read (its first field is a Long), so they are taken
     * into room of their own, which is where a struct may be read from.
     */
    Array<Byte> command(count);
    if (command.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    memcpy(command.GetPayload(), data, (size_t)count);

    RTM_Command header;
    memcpy(&header, command.GetPayload(), sizeof(RTM_Command));

    return AnswerRtmCommand(header,
                            command.GetPayload() + sizeof(RTM_Command),
                            (size_t)count - sizeof(RTM_Command), resBuffer);
}
#endif

RuntimeMonitor_Log_::RuntimeMonitor_Log_(const char *functionName,
                                                         IInterface *object)
{
    /**
     * A method that says it is being watched says so into the log of the
     * monitor, and the log is not there before the monitor has been asked for
     * something: a method watched in a process where nobody ever asked is
     * asked about here first, rather than written into nothing.
     */
    if (nullptr == logCircleBuf) {
        return;
    }

    String strClassInfo, strInterfaceInfo, methodSignature;

    /**
     * Which coclass and which interface a method belongs to is asked of the
     * object it was called on, and of nothing else: what this watcher stands
     * in for is itself, and it is not an object of any kind.
     */
    if (nullptr != object) {
        reflHelpers::intfGetObjectInfo(object, functionName, strClassInfo,
                                              strInterfaceInfo, methodSignature);
    }
    char buffer[256];
    Logger::Monitor(buffer, sizeof(buffer), "RM_log_");
    String string = "{\"tag\":\"";
    string += buffer;
    string += "\",\"coclass\":\""   + strClassInfo +
              "\",\"interface\":\"" + strInterfaceInfo +
              "\",\"method\":\""    + functionName +
              "\",\"signature\":\"" + methodSignature  +
              "\"}\n";
    logCircleBuf->Write(string);
}

RuntimeMonitor_Log_::~RuntimeMonitor_Log_()
{}

ECode RuntimeMonitor::GetMethodFromRtmInvokeMethod(RTM_InvokeMethod *rtm_InvokeMethod,
                                       IInterface *intf, AutoPtr<IMetaMethod>& method)
{
    InterfaceID iid;
    intf->GetInterfaceID(intf, iid);

    AutoPtr<IMetaCoclass> klass;
    FAIL_RETURN(IObject::Probe(intf)->GetCoclass(klass));
    AutoPtr<IMetaInterface> imintf;
    FAIL_RETURN(klass->GetInterface(iid, imintf));
    FAIL_RETURN(imintf->GetMethod(rtm_InvokeMethod->methodIndexPlus4, method));

    return NOERROR;
}

int RuntimeMonitor::WriteLog(const char *log, size_t strLen)
{
    return loggerOutputCircleBuf->Write(log, strLen+1);
}

static ECode SerializeComponentID(
    /* [in] */ const ComponentID* cid,
    /* [out] */ Array<Byte>& arrCid)
{
    const char* mUri_ = cid->mUri;
    if (nullptr == mUri_) {
        mUri_ = "";
    }

    Array<Byte> arrCid_(sizeof(ComponentID) + strlen(mUri_) + 1);
    Byte *pByte = arrCid_.GetPayload();
    if (nullptr == pByte) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    memcpy(pByte, cid, sizeof(ComponentID));
    strcpy((char*)(pByte + sizeof(ComponentID)), mUri_);

    arrCid = arrCid_;

    return NOERROR;
}

/**
 * Write Runtime Invoke Method information into rtmLwRB_Client(/Server)Queue
 */
ECode RuntimeMonitor::WriteRtmInvokeMethod(Long uuid64,
                                      Long serverObjectId, CoclassID& clsId,
                                      InterfaceID iid, RTM_ParamTransDirection in_out,
                                      Integer methodIndexPlus4, IParcel *parcel,
                                      RTM_WhichQueue whichQueue)
{
    Array<Byte> arrCid;
    SerializeComponentID(clsId.mCid, arrCid);

    Long sizeParcel;
    parcel->GetDataSize(sizeParcel);

    /**
     * The ComponentID is written after the parcel data, and it is read back
     * through a ComponentID*, so it has to land where one can be: the parcel
     * data ahead of it is padded up to that alignment, and room for the padding
     * is part of the message.
     */
    size_t len = sizeof(RTM_InvokeMethod) + sizeParcel + alignof(ComponentID) - 1 +
                                                            arrCid.GetLength();
    if (len > RTM_INVOKEMETHOD_QUEUE_SIZE / 2) {
        // Too much parameter data to monitor
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    RTM_InvokeMethod *rtm_InvokeMethod;
#ifdef COMO_FUNCTION_SAFETY_RTOS
    char buf[RTM_MAX_PARCEL_SIZE];
    if (len > RTM_MAX_PARCEL_SIZE) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    rtm_InvokeMethod = reinterpret_cast<RTM_InvokeMethod *>(buf);
#else
    rtm_InvokeMethod = (RTM_InvokeMethod *)malloc(len);
    if (nullptr == rtm_InvokeMethod) {
        return E_OUT_OF_MEMORY_ERROR;
    }
#endif

    /**
     * Every byte of the record is said here before anything is put in it: a
     * field nobody writes (reserved[]) is not asked to go out over DBus with
     * whatever the heap happened to be holding.
     */
    memset(rtm_InvokeMethod, 0, len);

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    // The time from January 1, 1970. Unit: microseconds
    rtm_InvokeMethod->time = ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
                                       // 654321
    rtm_InvokeMethod->length = len;
    rtm_InvokeMethod->sizeOfParcel = sizeParcel;
    rtm_InvokeMethod->uuid64 = uuid64;
    rtm_InvokeMethod->serverObjectId = serverObjectId;
    rtm_InvokeMethod->coclassID = clsId;
    rtm_InvokeMethod->interfaceID_mUuid = iid.mUuid;
    rtm_InvokeMethod->in_out = in_out;
    rtm_InvokeMethod->methodIndexPlus4 = methodIndexPlus4;

    HANDLE parcelData;
    Byte *pByte = (Byte*)rtm_InvokeMethod + sizeof(RTM_InvokeMethod);
    parcel->GetData(parcelData);
    memcpy(pByte, (Byte*)parcelData, sizeParcel);

    /**
     * The offset that is left in coclassID.mCid is turned back into a pointer by
     * DeserializeRtmInvokeMethod(), and what is at that place is then used as a
     * ComponentID, so the place has to be aligned for one. It is the address
     * that is rounded up here, and not the offset, because where the message
     * itself starts is not known to be aligned either - see the buf[] of the
     * RTOS case above. The padding is zeroed, so that it is not heap garbage
     * that goes into the message with it.
     */
    Byte *pParcelEnd = pByte + sizeParcel;
    Byte *pCid = (Byte*)(((uintptr_t)pParcelEnd + alignof(ComponentID) - 1) &
                                                ~((uintptr_t)alignof(ComponentID) - 1));
    memset(pParcelEnd, 0, pCid - pParcelEnd);
    memcpy(pCid, (Byte*)arrCid.GetPayload(), arrCid.GetLength());
    rtm_InvokeMethod->coclassID.mCid = (ComponentID*)(pCid - (Byte*)rtm_InvokeMethod);
    rtm_InvokeMethod->length = arrCid.GetLength() + (pCid - (Byte*)rtm_InvokeMethod);
    if (RTM_WhichQueue::InvokeMethodClientQueue == whichQueue) {
        Mutex::AutoLock lock(rtmInvokeMethodClientQueue_Lock);

        /**
         * Room is made by giving up the oldest record, and giving one up is
         * done from the end it is read from: lwrb_skip() moves the read
         * pointer past it. lwrb_advance() is not the same thing - it moves
         * the *write* pointer, to say that many bytes have been written into
         * the room that was there, and what it claims here is room that is
         * still holding the records that were not given up. Asked for how
         * much stands in the queue afterwards, the queue answers with those
         * bytes, and the first eight of them are read as the length of a
         * record - which is where a length of eight bytes of heap garbage
         * comes from, and where an allocation of it ends.
         */
        while ((lwrb_get_free(rtmLwRB_ClientQueue) < rtm_InvokeMethod->length) &&
                            (lwrb_get_full(rtmLwRB_ClientQueue) > sizeof(size_t))) {
            size_t lenOfTheOldest;
            ECode ecOfTheQueue = LengthOfTheRecordInFront(rtmLwRB_ClientQueue,
                                                          lenOfTheOldest);
            if (FAILED(ecOfTheQueue)) {
#ifndef COMO_FUNCTION_SAFETY_RTOS
                free(rtm_InvokeMethod);
#endif
                return ecOfTheQueue;
            }

            if (lwrb_skip(rtmLwRB_ClientQueue, lenOfTheOldest) != lenOfTheOldest) {
#ifndef COMO_FUNCTION_SAFETY_RTOS
                free(rtm_InvokeMethod);
#endif
                return E_OUT_OF_MEMORY_ERROR;
            }
        }

        if (lwrb_write(rtmLwRB_ClientQueue, rtm_InvokeMethod,
                       rtm_InvokeMethod->length) < rtm_InvokeMethod->length) {
#ifndef COMO_FUNCTION_SAFETY_RTOS
            free(rtm_InvokeMethod);
#endif
            return E_OUT_OF_MEMORY_ERROR;
        }

#ifdef COMO_WITH_RPC
        int ret = DbusUtils::SendSignalWithArray("COMO_Monitor",
                                    rtm_InvokeMethod, rtm_InvokeMethod->length);
        if (ret < 0) {
            ;
        }
#endif

#ifndef COMO_FUNCTION_SAFETY_RTOS
        free(rtm_InvokeMethod);
#endif
    }
    else {
        Mutex::AutoLock lock(rtmInvokeMethodServerQueue_Lock);

        /** The same as the client queue above, and for the same reason. */
        while ((lwrb_get_free(rtmLwRB_ServerQueue) < rtm_InvokeMethod->length) &&
                            (lwrb_get_full(rtmLwRB_ServerQueue) > sizeof(size_t))) {
            size_t lenOfTheOldest;
            ECode ecOfTheQueue = LengthOfTheRecordInFront(rtmLwRB_ServerQueue,
                                                          lenOfTheOldest);
            if (FAILED(ecOfTheQueue)) {
#ifndef COMO_FUNCTION_SAFETY_RTOS
                free(rtm_InvokeMethod);
#endif
                return ecOfTheQueue;
            }

            if (lwrb_skip(rtmLwRB_ServerQueue, lenOfTheOldest) != lenOfTheOldest) {
#ifndef COMO_FUNCTION_SAFETY_RTOS
                free(rtm_InvokeMethod);
#endif
                return E_OUT_OF_MEMORY_ERROR;
            }
        }

        if (lwrb_write(rtmLwRB_ServerQueue, rtm_InvokeMethod,
                       rtm_InvokeMethod->length) < rtm_InvokeMethod->length) {
#ifndef COMO_FUNCTION_SAFETY_RTOS
            free(rtm_InvokeMethod);
#endif
            return E_OUT_OF_MEMORY_ERROR;
        }

#ifdef COMO_WITH_RPC
        int ret = DbusUtils::SendSignalWithArray("COMO_Monitor",
                                    rtm_InvokeMethod, rtm_InvokeMethod->length);
        if (ret < 0) {
            ;
        }
#endif

#ifndef COMO_FUNCTION_SAFETY_RTOS
        free(rtm_InvokeMethod);
#endif
    }

    return NOERROR;
}

/**
 * See the note on the declaration in RuntimeMonitor.h for what this is asked
 * of, and for why the size of the bytes is handed to it.
 *
 * Two numbers come in with the record and both are used to be trusted: where
 * the ComponentID is, and how long the record is. The mUri of it is written
 * through below, which is eight bytes at offset 16 of it - so it is not enough
 * that the ComponentID starts inside the record, it has to end inside it too.
 * And what it names is read as a string afterwards (see DumpRtmInvokeMethod()),
 * so the string has to end inside the record as well.
 */
RTM_InvokeMethod* RuntimeMonitor::DeserializeRtmInvokeMethod(
                                             RTM_InvokeMethod *rtm_InvokeMethod,
                                             size_t bufferSize)
{
    if (nullptr == rtm_InvokeMethod) {
        return nullptr;
    }

    Long length = rtm_InvokeMethod->length;
    if ((length <= (Long)sizeof(RTM_InvokeMethod)) ||
                                            ((size_t)length > bufferSize)) {
        return nullptr;
    }

    /**
     * The ComponentID is put behind the parcel data by WriteRtmInvokeMethod(),
     * so it never lies inside the header; an offset that says otherwise is not
     * one that was written, and turning it into a pointer would write over the
     * header itself.
     */
    HANDLE offset = (HANDLE)rtm_InvokeMethod->coclassID.mCid;
    if ((offset < (HANDLE)sizeof(RTM_InvokeMethod)) ||
                        (offset > (HANDLE)length - sizeof(ComponentID))) {
        return nullptr;
    }

    HANDLE hp = (HANDLE)rtm_InvokeMethod + offset;
    Byte *uri = (Byte*)(hp + sizeof(ComponentID));
    if (nullptr == memchr(uri, '\0',
                    (HANDLE)length - offset - sizeof(ComponentID))) {
        return nullptr;
    }

    rtm_InvokeMethod->coclassID.mCid = (ComponentID*)hp;
    *(HANDLE*)&(rtm_InvokeMethod->coclassID.mCid->mUri) = (HANDLE)uri;
    return rtm_InvokeMethod;
}

ECode RuntimeMonitor::DumpRtmInvokeMethod(RTM_InvokeMethod *rtm_InvokeMethod,
                                                               String& strBuffer)
{
    char buf[64];

    AutoPtr<IMetaCoclass> klass;
    ECode ec = CoGetCoclassMetadata(rtm_InvokeMethod->coclassID, nullptr, klass);
    if (FAILED(ec)) {
        return ec;
    }

    strBuffer = "{\"tag\":\"RM_IM_\",";

    snprintf(buf, sizeof(buf), "\"id\":%llu,", (unsigned long long)rtm_InvokeMethod->uuid64);
    strBuffer += buf;

    struct timeval curTime;                  // 123456
    curTime.tv_sec = rtm_InvokeMethod->time /  1000000;
    curTime.tv_usec = rtm_InvokeMethod->time % 1000000;
    int milli = curTime.tv_usec / 1000;

    // format examlpe: "2021-11-30 12:34:56"
    char ymdhms[32];
    // The +hhmm or -hhmm numeric timezone
    char timezone[8];
    struct tm nowTime;
    /**
     * Nineteen characters such a date takes, and twenty bytes was all it was
     * ever given: none too many for it, and a year with more figures in it - one
     * further than eight thousand years either side of this one - is one that
     * strftime does not put there. Nor does it put any part of one there, nor
     * say so: it answers 0 and leaves the buffer exactly as this stack left it.
     * And what stood there was then read out as a string, and went on being read
     * while there was no zero byte in it - which is not necessarily inside it.
     *
     * Six figures is the most a year can ask for in any time this record can
     * hold, so there is room for that plus the nineteen characters around it. And
     * both answers are asked: localtime_r answers nullptr (and writes nothing
     * into nowTime) when there is no calendar in the number it was given, and
     * strftime answers 0 when what it made does not fit. Nothing below reads a
     * buffer nobody wrote.
     */
    Boolean timeShown = false;
    if (nullptr != localtime_r(&curTime.tv_sec, &nowTime)) {
        timeShown = (0 != strftime(ymdhms, sizeof(ymdhms), "%Y-%m-%d %H:%M:%S",
                                                                    &nowTime)) &&
                    (0 != strftime(timezone, sizeof(timezone), "%z", &nowTime));
    }
    if (! timeShown) {
        /**
         * No date was made of it - there is no calendar in the number, or what it
         * asks for does not fit - so the number itself is said, which is in the
         * record either way. What is not said is what this stack was holding.
         */
        snprintf(ymdhms, sizeof(ymdhms), "%lld",
                                        (long long)rtm_InvokeMethod->time);
        timezone[0] = '\0';
    }
    snprintf(buf, sizeof(buf), "\"time\":\"%s.%03d %s\",", ymdhms, milli, timezone);
    strBuffer += buf;

    snprintf(buf, sizeof(buf), "\"direction\":%d,", rtm_InvokeMethod->in_out);
    strBuffer += buf;

    InterfaceID iid;
    AutoPtr<IMetaInterface> intf;
    AutoPtr<IMetaMethod> method;
    String name, ns;

    FAIL_RETURN(klass->GetName(name));
    FAIL_RETURN(klass->GetNamespace(ns));
    strBuffer += "\"coclass\":\"" + ns + "::" + name + "\",";

    memcpy(&iid, &(rtm_InvokeMethod->interfaceID_mUuid), sizeof(UUID));
    FAIL_RETURN(klass->GetInterface(iid, intf));
    if (nullptr == intf) {
        return E_INTERFACE_NOT_FOUND_EXCEPTION;
    }
    FAIL_RETURN(intf->GetName(name));
    FAIL_RETURN(intf->GetNamespace(ns));
    strBuffer += "\"interface\":\"" + ns + "::" + name + "\",";

    FAIL_RETURN(intf->GetMethod(rtm_InvokeMethod->methodIndexPlus4, method));
    if (nullptr == method) {
        return E_NOT_FOUND_EXCEPTION;
    }
    String strMethod;
    String methodSignature;
    FAIL_RETURN(method->GetName(strMethod));
    FAIL_RETURN(method->GetSignature(methodSignature));
    strBuffer += "\"method\":\"" + strMethod + "{" + methodSignature + "}\",";

    String strArgBuffer;
    AutoPtr<IParcel> parcel;
    FAIL_RETURN(CoCreateParcel(RPCType::Remote, parcel));

    /**
     * How much parcel data the record carries is written in the record, and it
     * is what is handed over: it is not whatever stands between the header and
     * the ComponentID, because before the ComponentID there is padding, put
     * there so that it lands where one can be read - and those bytes belong to
     * no call. There are at most seven of them, and seven bytes are exactly
     * what a parcel that stopped a little too early is short of: handed over
     * along with the parcel, they answer for it, and a call that was made with
     * four bytes less than it should have been shows its last argument as a
     * zero instead of as what it is - nothing that was asked with.
     *
     * What this used to be is `length - sizeof(RTM_InvokeMethod) -
     * sizeof(ComponentID) - 1 - strlen(uri)`: the arithmetic of a record with no
     * padding in it, asked of a record that has some.
     */
    Long sizeParcel = rtm_InvokeMethod->sizeOfParcel;
    /**
     * The parcel data runs up to the ComponentID behind it, and no further: what
     * stands there was put inside the record by DeserializeRtmInvokeMethod(), so
     * a size that runs past it is a size this record was not given.
     */
    if ((sizeParcel < 0) ||
                (sizeParcel > (Long)((Byte*)rtm_InvokeMethod->coclassID.mCid -
                                        (Byte*)rtm_InvokeMethod->parcel))) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FAIL_RETURN(parcel->SetData((HANDLE)rtm_InvokeMethod->parcel, sizeParcel));

    if (rtm_InvokeMethod->in_out == RTM_ParamTransDirection::CALL_METHOD) {
        FAIL_RETURN(MarshalUtils::UnMarshalArguments(method, parcel, strArgBuffer));
    }
    else {
        FAIL_RETURN(MarshalUtils::UnUnmarshalResults(method, parcel, strArgBuffer));
    }

    strBuffer += "\"parcel\":" + strArgBuffer;

    strBuffer += "}";

    return NOERROR;
}

RTM_Command* RuntimeMonitor::GenRtmCommand(RTM_CommandType command, Short param,
                                        const Byte *buffer, size_t bufferSize,
                                        Byte *bytesRtmCommand, size_t bytesSize)
{
    RTM_Command *rtmCommand;
    Integer len = sizeof(RTM_Command) + bufferSize;

    if (nullptr != bytesRtmCommand) {
        if (len > bytesSize) {
            return nullptr;
        }
        rtmCommand = (RTM_Command*)bytesRtmCommand;
    }
    else {
        rtmCommand = (RTM_Command*)malloc(len);
    }

    if (nullptr != rtmCommand) {
        rtmCommand->length = len;
        rtmCommand->command = command;
        rtmCommand->param = param;
        memcpy(rtmCommand->parcel, buffer, bufferSize);
    }

    return rtmCommand;
}

RTM_Command* RuntimeMonitor::GenRtmCommand(RTM_CommandType command, Short param,
                                        const char *cstr,
                                        Byte *bytesRtmCommand, size_t bytesSize)
{
    RTM_Command *rtmCommand;
    Integer len = sizeof(RTM_Command) + strlen(cstr) + 1;

    if (nullptr != bytesRtmCommand) {
        if (len > bytesSize) {
            return nullptr;
        }
        rtmCommand = (RTM_Command*)bytesRtmCommand;
    }
    else {
        rtmCommand = (RTM_Command*)malloc(len);
    }

    if (nullptr != rtmCommand) {
        rtmCommand->length = len;
        rtmCommand->command = command;
        rtmCommand->param = param;
        strcpy((char*)rtmCommand->parcel, cstr);
    }

    return rtmCommand;
}

ECode RuntimeMonitor::GenRtmCommand(RTM_CommandType command, Short param,
                                          const Byte *buffer, size_t bufferSize,
                                          Array<Byte>& arrayRtmCommand)
{
    Integer len = sizeof(RTM_Command) + bufferSize;
    arrayRtmCommand = Array<Byte>::Allocate(len);
    if (! arrayRtmCommand.IsNull()) {
        RTM_Command *rtmCommand = (RTM_Command*)arrayRtmCommand.GetPayload();
        rtmCommand->length = len;
        rtmCommand->command = command;
        rtmCommand->param = param;
        memcpy(rtmCommand->parcel, buffer, bufferSize);
        return NOERROR;
    }

    return E_OUT_OF_MEMORY_ERROR;
}

ECode RuntimeMonitor::GenRtmCommand(RTM_CommandType command, Short param,
                                const char *cstr, Array<Byte>& arrayRtmCommand)
{
    Integer len = sizeof(RTM_Command) + strlen(cstr) + 1;
    arrayRtmCommand = Array<Byte>::Allocate(len);
    if (! arrayRtmCommand.IsNull()) {
        RTM_Command *rtmCommand = (RTM_Command*)arrayRtmCommand.GetPayload();
        rtmCommand->length = len;
        rtmCommand->command = command;
        rtmCommand->param = param;
        strcpy((char*)rtmCommand->parcel, cstr);
        return NOERROR;
    }

    return E_OUT_OF_MEMORY_ERROR;
}

} // namespace como
