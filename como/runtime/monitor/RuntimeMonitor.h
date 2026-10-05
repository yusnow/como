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

#ifndef __COMO_RUNTIMEMONITOR_H__
#define __COMO_RUNTIMEMONITOR_H__

#include <cstdint>
#include <queue>
#include <circular_buffer.h>
#ifdef RPC_OVER_ZeroMQ_SUPPORT
#include "zmq.h"
#endif
#include "mutex.h"
#include "comodef.h"
#include "comotypes.h"
#include "lwrb.h"

/**
 * A message of the session bus. What it is made of is not asked here: this
 * header goes to everything that is built against the runtime, and a process
 * that asks nothing of D-Bus is not one to be given its headers.
 *
 * It is said outside of `namespace como`, where D-Bus itself names it: a
 * `struct DBusMessage` of COMO's own would be a different type, and a
 * declaration of one inside the namespace is what every `DBusMessage` written
 * there is then taken to mean.
 */
struct DBusMessage;

namespace como {

/**
 * Explicitly declaring a bit-field unsigned prevents unexpected sign extension,
 * overflows and implementation-defined behavior. Note that if a bit-field has
 * enumeration type, then the enumeration base needs to be declared of an
 * explicitly unsigned type.
 *
 * align to Short type
 */
enum RTM_CommandType : std::uint16_t {
    CMD_BY_STRING                      = 0x0001U,

    CMD_Server_Activate_InvokeMethod   = 0x0101U,
    CMD_Server_Deactivate_InvokeMethod = 0x0102U,
    CMD_Server_InvokeMethod            = 0x0103U,
    CMD_Server_Dump_InvokeMethod       = 0x0104U,

    CMD_Client_Activate_InvokeMethod   = 0x0201U,
    CMD_Client_Deactivate_InvokeMethod = 0x0202U,
    CMD_Client_InvokeMethod            = 0x0203U,
    CMD_Client_Dump_InvokeMethod       = 0x0204U,

    CMD_Server_CpuMemoryStatus         = 0x0301U,
};

// align to Byte type
enum RTM_ParamTransDirection : std::uint8_t {
    CALL_METHOD                        = 0x01U,
    RETURN_FROM_METHOD                 = 0x02U,
};

enum RTM_WhichQueue : std::uint8_t {
    InvokeMethodClientQueue            = 0x1U,
    InvokeMethodServerQueue            = 0x2U,
};

#pragma pack(4)
typedef struct tagRTM_InvokeMethod {
    Long            length;             // total length of this struct
    Long            uuid64;
    Long            time;               // Unit: microseconds, from January 1, 1970.
    CoclassID       coclassID;
    UUID            interfaceID_mUuid;
    Long            serverObjectId;
    Integer         methodIndexPlus4;
    RTM_ParamTransDirection in_out:8;
    Byte            reserved[3];
    /**
     * How much of the record is the parcel of the call, counted from parcel[].
     *
     * It is written because it is not the rest of the record minus what is known
     * about the rest of the record: the ComponentID stands behind the parcel
     * data, with padding in front of it so that it lands where one can be read
     * (see WriteRtmInvokeMethod()), and those bytes of padding are bytes the
     * parcel of the call never had.
     */
    Long            sizeOfParcel;
    Byte            parcel[0];          // from here, Byte *parcel;
} RTM_InvokeMethod;

typedef struct tagRTM_Command {
    Long            length;             // total length of this struct
    RTM_CommandType command:16;
    Short           param;
    Byte            parcel[0];          // from here, Byte *;
} RTM_Command;

typedef struct tagRTM_CpuMemoryStatus {
    Float           cpuUsagePercent;    // CPU usage percentage
    Long            totalAllocdSpace;   // Total allocated space (uordblks)
    Long            totalFreeSpace;     // Total free space (fordblks)
} RTM_CpuMemoryStatus;

#pragma pack()

class COM_PUBLIC RuntimeMonitor
{
public:
    RuntimeMonitor();
    ~RuntimeMonitor();

    ECode StartRuntimeMonitor();

    /**
     * Start the monitor the first time something asks it for something, and do
     * nothing every time after that, see StartMonitorOnce() in RuntimeMonitor.cpp
     * for why it is started here and not where it is set up.
     *
     * A command of the monitor calls this before it reads a queue: without it
     * the queues are not there to be read.
     */
    static ECode StartMonitorOnce();

#ifdef RPC_OVER_ZeroMQ_SUPPORT
    static ECode RuntimeMonitorMsgProcessor(zmq_msg_t& msg, Array<Byte>& resBuffer);
#endif

    /**
     * The same commands, asked over D-Bus: a signal on the session bus holds
     * one, and what is answered is put back on the bus by
     * DbusUtils::ListenForMsg(). This is not a call of anything - a signal has
     * nobody in particular to go to, and what is asked about is the process
     * that hears it, which is why the two are not the same function.
     *
     * A message that is not a command, or one that holds fewer bytes than a
     * command takes, is answered with E_ILLEGAL_ARGUMENT_EXCEPTION: what is
     * read out of a message shorter than a header is whatever stood beside it.
     */
    static ECode RuntimeMonitorDBusMessageProcessor(DBusMessage& msg,
                                                    Array<Byte>& resBuffer);

    static constexpr int RTM_LOG_BUFFER_SIZE = 32 * 1024;
    static constexpr int RTM_INVOKEMETHOD_QUEUE_SIZE = 16 * 1024;
    static constexpr int RTM_MAX_PARCEL_SIZE = 4 * 1024;

    static ECode GetMethodFromRtmInvokeMethod(RTM_InvokeMethod *rtm_InvokeMethod,
                                 IInterface *intf, AutoPtr<IMetaMethod>& method);

    static ECode WriteRtmInvokeMethod(Long uuid64,
                                      Long serverObjectId, CoclassID& clsId,
                                      InterfaceID iid, RTM_ParamTransDirection in_out,
                                      Integer methodIndexPlus4, IParcel *parcel,
                                      RTM_WhichQueue whichQueue);

    /**
     * A record of a call holds the ComponentID of its coclass behind the parcel
     * data, as an offset from the beginning of the record, and what is asked of
     * this one is to turn that offset back into the pointer it was before it was
     * written.
     *
     * How many bytes there are to turn an offset into a pointer in is not
     * something the record can be asked: both the offset and the length are
     * numbers that came in with it, and a record is not always the record it
     * says it is. The size is told by whoever holds the bytes.
     *
     * A record that cannot be read is answered with nullptr, and is not one to
     * be dumped: what it holds is not a ComponentID, whatever it says.
     */
    static RTM_InvokeMethod* DeserializeRtmInvokeMethod(
                                            RTM_InvokeMethod *rtm_InvokeMethod,
                                            size_t bufferSize);

    static ECode DumpRtmInvokeMethod(RTM_InvokeMethod *rtm_InvokeMethod,
                                                             String& strBuffer);

    static int WriteLog(const char *log, size_t strLen);

    static RTM_Command* GenRtmCommand(RTM_CommandType command, Short param,
                                        const Byte *buffer, size_t bufferSize,
                                        Byte *bytesRtmCommand, size_t bytesSize);

    static RTM_Command* GenRtmCommand(RTM_CommandType command, Short param,
                                        const char *cstr,
                                        Byte *bytesRtmCommand, size_t bytesSize);

    static ECode GenRtmCommand(RTM_CommandType command, Short param,
                                          const Byte *buffer, size_t bufferSize,
                                          Array<Byte>& arrayRtmCommand);

    static ECode GenRtmCommand(RTM_CommandType command, Short param,
                                const char *cstr, Array<Byte>& arrayRtmCommand);

    static lwrb_t *rtmLwRB_ServerQueue;
    static lwrb_t *rtmLwRB_ClientQueue;
    static Mutex rtmInvokeMethodServerQueue_Lock;
    static Mutex rtmInvokeMethodClientQueue_Lock;

};

/**
 * What is watched is a method of an object, and the object is what says which
 * coclass and which interface it is a method of - the watcher itself is no
 * object at all, and asking reflection about it asks about whatever stands in
 * its place. So the object goes in where it is known, at the first line of the
 * method.
 */
#define RuntimeMonitor_Log(object)  \
           RuntimeMonitor_Log_ __runtimeMonitor_Log_((const char*)__FUNCTION__,\
                                                     (IInterface*)(object));

class COM_PUBLIC RuntimeMonitor_Log_
{
public:
    // define at the first line of a Function
    RuntimeMonitor_Log_(const char *functionName, IInterface *object);

    ~RuntimeMonitor_Log_();
};

} // namespace como

#endif // __COMO_RUNTIMEMONITOR_H__
