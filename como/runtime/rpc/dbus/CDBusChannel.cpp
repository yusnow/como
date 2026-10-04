//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include <vector>
#include <atomic>
#include <algorithm>
#include <unistd.h>
#include <time.h>
#include "comorpc.h"
#include "CDBusChannel.h"
#include "CDBusParcel.h"
#include "InterfacePack.h"
#include "util/comolog.h"
#include "ComoConfig.h"
#include "registry.h"
#include "ComoConfig.h"

namespace como {

typedef struct tagDBusConnectionContainer {
    DBusConnection* conn;
    void* user_data;
    struct timespec lastAccessTime;
} DBusConnectionContainer;

/**
 * The connections being served. Nobody lets this table go.
 *
 * A dispatcher thread walks it for as long as the process lives, and a
 * dispatcher is asked to stop by nobody except CoStopAll() - ShutdownDBusService()
 * plus WaitDBusServiceShutdown(), which is what it calls. A process that never
 * asks therefore reaches its own static destructors with these threads still
 * running, and the main thread destroys this very vector while one of them is
 * reading it: AddressSanitizer answers here with heap-use-after-free, a 128-byte
 * region freed by thread T0 and read from ServiceRunnable::Run below.
 *
 * So this one is handed out of anybody's hands on purpose, and stays until the
 * process is gone. What it costs is these bytes never coming back; the lock and
 * the entries are all still answered for, and a vector nobody destroys is a
 * vector every dispatcher can go on reading. Nothing else here is touched: what
 * a thread may do to this list is the lock's business, and the lock is unchanged.
 *
 * Initialising a reference from a pointer like this keeps every line below
 * reading as it always did, and within one file the static initialisations run
 * in the order they are written, so what `conns` is made of exists before `conns`
 * itself is made.
 */
static std::vector<DBusConnectionContainer*>* sConnsKept =
                            new std::vector<DBusConnectionContainer*>();
static std::vector<DBusConnectionContainer*>& conns = *sConnsKept;

static int num_DBUS_DISPATCHER = 0;
static struct timespec lastCheckConnExpireTime = {0,0};

/**
 * `conns` is shared by every dispatcher thread, so the lock protecting it has
 * to live here too: a Mutex declared inside Run() would be a different object
 * in each thread and would protect nothing.
 */
static Mutex sConnsLock;

/**
 * Set by ShutdownDBusService(). It is what lets a dispatcher thread
 * leave its loop and close its connection, instead of being cancelled in the
 * middle of a dispatch when the process goes down.
 */
static std::atomic<bool> sDBusShutdown(false);

/**
 * Close the connection `*it` points to, drop the reference `conns` holds on
 * the runnable that owns it, and remove the entry from `conns`.
 *
 * `sConnsLock` must be held. Since erase() invalidates the iterator, the one
 * returned here is the one to carry on with.
 */
static std::vector<DBusConnectionContainer*>::iterator
CloseAndEraseConnLocked(std::vector<DBusConnectionContainer*>::iterator it)
{
    IInterface* intf = reinterpret_cast<IInterface*>((*it)->user_data);
    REFCOUNT_RELEASE(intf);

    DBusConnection* conn_dbus = (*it)->conn;
    dbus_connection_close(conn_dbus);
    dbus_connection_unref(conn_dbus);

    free(*it);
    return conns.erase(it);
}

CDBusChannel::ServiceRunnable::ServiceRunnable(
    /* [in] */ CDBusChannel* owner,
    /* [in] */ IStub* target)
    : mOwner(owner)
    , mTarget(target)
    , mRequestToQuit(false)
    , mConnsNeedCheck(false)
    , mInvokesInFlight(0)
{}

#define EXIT_dbus_connection_send_with_reply(msg,reply,conn,err)    \
    if (nullptr != msg) {                                           \
        dbus_message_unref(msg);                                    \
    }                                                               \
    if (nullptr != reply) {                                         \
        dbus_message_unref(reply);                                  \
    }                                                               \
    if (nullptr != conn) {                                          \
        dbus_connection_close(conn);                                \
        dbus_connection_unref(conn);                                \
    }                                                               \
    dbus_error_free(&err);

/**
 * The connection the calls this process makes go out on, and what a process
 * needs of the bus: one.
 *
 * It used to be one connection per call - made, and unmade, again for every
 * single one. Making one is not free: measured at three quarters of a
 * millisecond, which is more than half of what a call that waits for nothing
 * costs, and it is the bus daemon that pays for it, once per call, for every
 * process that makes one.
 *
 * They are not one for the whole process, though: a call that waits for its
 * answer - which is what `dbus_connection_send_with_reply_and_block()` does -
 * holds the connection it went out on while it waits, so a process with one
 * connection answers its calls one at a time however many threads ask. How
 * many there are is what ComoConfig::DBUS_CLIENT_CONNECTION_MAX_NUM says -
 * as many as the calls that can be out at once.
 */
static std::vector<DBusConnection*> sBusConns;      // sBusConnsLock
static std::vector<DBusConnection*> sBusConnsOut;   // the ones a call holds now
static Mutex sBusConnsLock;
static Condition sBusConnsFree(sBusConnsLock);

/**
 * Hands out the connection with a reference of the caller's own on it, which
 * is what a call that is still out holds the connection by.
 */
static DBusConnection* AcquireBusConnection(
    /* [in] */ DBusError* err)
{
    Mutex::AutoLock lock(sBusConnsLock);

    while (true) {
        for (DBusConnection* conn : sBusConns) {
            if (std::find(sBusConnsOut.begin(), sBusConnsOut.end(), conn)
                                                    == sBusConnsOut.end()) {
                sBusConnsOut.push_back(conn);
                return dbus_connection_ref(conn);
            }
        }

        /**
         * Every one of them is out, and there may be one more to make.
         */
        if (sBusConns.size() <
                (size_t)ComoConfig::DBUS_CLIENT_CONNECTION_MAX_NUM) {
            DBusConnection* conn = dbus_bus_get_private(DBUS_BUS_SESSION, err);
            if (dbus_error_is_set(err)) {
                if (nullptr != conn) {
                    dbus_connection_close(conn);
                    dbus_connection_unref(conn);
                }
                return nullptr;
            }
            sBusConns.push_back(conn);
            sBusConnsOut.push_back(conn);
            return dbus_connection_ref(conn);
        }

        sBusConnsFree.Wait();
    }
}

static void ReleaseBusConnection(
    /* [in] */ DBusConnection* conn)
{
    {
        Mutex::AutoLock lock(sBusConnsLock);

        for (auto it = sBusConnsOut.begin(); it != sBusConnsOut.end(); ++it) {
            if (*it == conn) {
                sBusConnsOut.erase(it);
                break;
            }
        }

        /**
         * A connection the bus is no longer at the other end of is not one to
         * hand out again: it is closed, and the next call makes a new one. A
         * call still holding a reference of its own is answered with a
         * failure, which is what it would have been answered with anyway.
         */
        if (! dbus_connection_get_is_connected(conn)) {
            for (auto it = sBusConns.begin(); it != sBusConns.end(); ++it) {
                if (*it == conn) {
                    sBusConns.erase(it);
                    break;
                }
            }
            dbus_connection_close(conn);
        }

        sBusConnsFree.Signal();
    }
    dbus_connection_unref(conn);
}

/**
 * The same, for a connection that is kept - see AcquireBusConnection(): what
 * is given back is the reference this call took, not the connection itself.
 */
#define EXIT_bus_connection_reused(msg,reply,conn,err)                 \
    if (nullptr != msg) {                                              \
        dbus_message_unref(msg);                                       \
    }                                                                  \
    if (nullptr != reply) {                                            \
        dbus_message_unref(reply);                                     \
    }                                                                  \
    if (nullptr != conn) {                                             \
        ReleaseBusConnection(conn);                                    \
    }                                                                  \
    dbus_error_free(&err);


/**
 * The connection this stub is answered on, made on the thread that publishes
 * it - see StartListening().
 *
 * It used to be made by Run(), on a thread of the pool the dispatchers run
 * on. A dispatcher's loop is how this process reads every connection it has
 * and it does not return, so a pool whose threads have been given away to
 * dispatchers has none left to make the next connection with, and publishing
 * then waits for a connection that is never made.
 */
ECode CDBusChannel::ServiceRunnable::Listen()
{
    // Read under the lock for the same reason the dispatcher loop counts under
    // it: another dispatcher may be putting an entry into `conns` right now,
    // and a vector asked for size while somebody push_back's it answers with
    // whatever it happens to hold.
    {
        Mutex::AutoLock lock(sConnsLock);
        if (conns.size() >= ComoConfig::DBUS_CONNECTION_MAX_NUM) {
            Logger::E("CDBusChannel::ServiceRunnable::Run",
                                                 "Too many D-Bus connections.");
            return E_TOO_MANY_CONNECTION_EXCEPTION;
        }
    }

    DBusError err;

    dbus_error_init(&err);

    /** dbus_bus_get_private()
     *
     * Connects to a bus daemon and registers the client with it as with
     * dbus_bus_register().
     * Unlike dbus_bus_get(), always creates a new connection. This connection
     * will not be saved or recycled by libdbus. Caller owns a reference to the
     * bus and must either close it or know it to be closed prior to releasing
     * this reference.
     */
    DBusConnection* conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel::ServiceRunnable::Run",
                  "Connect to bus daemon failed, error is \"%s\".", err.message);
        dbus_error_free(&err);
        return E_RUNTIME_EXCEPTION;
    }

    const char* name = dbus_bus_get_unique_name(conn);
    if (nullptr == name) {
        Logger::E("CDBusChannel::ServiceRunnable::Run", "Get unique name failed.");
        if (nullptr != conn) {
            dbus_connection_close(conn);
            dbus_connection_unref(conn);
        }
        dbus_error_free(&err);
        return E_RUNTIME_EXCEPTION;
    }

    mOwner->mName = name;

    DBusObjectPathVTable opVTable;

    opVTable.unregister_function = nullptr;
    opVTable.message_function = CDBusChannel::ServiceRunnable::HandleMessage;

    if (! dbus_connection_register_object_path(conn,
                       STUB_OBJECT_PATH, &opVTable, static_cast<void*>(this))) {

        Logger::E("CDBusChannel::ServiceRunnable::Run",
                                "dbus_connection_register_object_path failed.");
        if (nullptr != conn) {
            dbus_connection_close(conn);
            dbus_connection_unref(conn);
        }
        dbus_error_free(&err);
        return E_RUNTIME_EXCEPTION;
    }

    {
        Mutex::AutoLock lock(mOwner->mLock);
        mOwner->mStarted = true;
    }
    mOwner->mCond.Signal();

    DBusConnectionContainer *conn_;
    {
        Mutex::AutoLock lock(sConnsLock);
        conn_ = (DBusConnectionContainer*)malloc(sizeof(DBusConnectionContainer));
        if (nullptr == conn_) {
            Logger::E("CDBusChannel", "malloc failed.");
            if (nullptr != conn) {
                dbus_connection_close(conn);
                dbus_connection_unref(conn);
            }
            dbus_error_free(&err);
            return E_RUNTIME_EXCEPTION;
        }

        conn_->conn = conn;
        conn_->user_data = static_cast<void*>(this);
        REFCOUNT_ADD(this);
        clock_gettime(CLOCK_MONOTONIC, &conn_->lastAccessTime);
        conns.push_back(conn_);
    }

    return NOERROR;
}

ECode CDBusChannel::ServiceRunnable::Run()
{
    /**
     * Only a runnable that was given one of the dispatcher slots is put on
     * the pool - see StartListening() - so this is the reading of the
     * connections, and nothing else.
     *
     * `conns` is every connection of the process and not the one this
     * runnable made: one dispatcher reads them all, which is why a process
     * needs no more than ComoConfig::ThreadPool_MAX_DBUS_DISPATCHER of them
     * however many stubs it publishes.
     */
    // The only way out of this loop is the shutdown flag: a dispatcher that
    // is cancelled while it is dispatching leaves its connection and the
    // reference `conns` holds on it behind, and the process then trips over
    // them while its static objects are being destroyed.
    while (! sDBusShutdown) {
        DBusDispatchStatus status;
        struct timespec currentTime;
        DBusConnection *conn_dbus;

        clock_gettime(CLOCK_MONOTONIC, &currentTime);

        {
            Mutex::AutoLock lock(sConnsLock);

            //@ `Mechanism CHECK_FOR_FREE`

            // check for free time out connection
            // ns accuracy is not required
            if (conns.size() > ComoConfig::DBUS_CONNECTION_MAX_NUM ||
                     mConnsNeedCheck ||
                     (currentTime.tv_sec - lastCheckConnExpireTime.tv_sec) >
                                ComoConfig::DBUS_BUS_CHECK_EXPIRES_PERIOD) {
                clock_gettime(CLOCK_MONOTONIC, &lastCheckConnExpireTime);

                // The reason why we iterate over conns here is because we want to release the
                // member of conns in the loop
                for (std::vector<DBusConnectionContainer*>::iterator it = conns.begin();
                                                                     it != conns.end(); ) {
                    if (1000000000L * (currentTime.tv_sec - (*it)->lastAccessTime.tv_sec) +
                       /*987654321*/(currentTime.tv_nsec - (*it)->lastAccessTime.tv_nsec) >
                                                    ComoConfig::DBUS_BUS_SESSION_EXPIRES) {

                        it = CloseAndEraseConnLocked(it);
                    }
                    else {
                        it++;
                    }
                }
            }
        }

        /**
         * How far to count belongs to the lock.
         *
         * `conns.size()` is asked about the same list that i is used to
         * index, and between two rounds another dispatcher may take entries
         * out of it - the size asked for outside the lock, then used down
         * here as if the list had not changed, is an index past the end.
         * So the count is made inside the lock, and so is taking the entry
         * itself out of the list: once this round has its own pointer it no
         * longer needs the list, and nothing below reads `conns` again.
         *
         * The lock is let go before any dispatching starts - what a message
         * handler does may bring a component up, and nothing else should
         * have to wait for that. That is also why every dispatcher may
         * dispatch every connection here without them queueing up on each
         * other.
         */
        for (size_t i = 0; ; i++) {
            DBusConnectionContainer* container;
            {
                Mutex::AutoLock lock(sConnsLock);
                if (i >= conns.size()) {
                    break;
                }
                container = conns[i];
            }

            conn_dbus = container->conn;

            do {
                // dbus_connection_read_write_dispatch() return TRUE if the
                // disconnect message has not been processed
                if (! dbus_connection_read_write_dispatch(conn_dbus, 0)) {
                    // `Mechanism CHECK_FOR_FREE` will release the DBusConnection
                    container->lastAccessTime.tv_sec = 0;
                    mConnsNeedCheck = true;
                }

                status = dbus_connection_get_dispatch_status(conn_dbus);
                if (DBUS_DISPATCH_DATA_REMAINS == status) {
                // DBUS_DISPATCH_DATA_REMAINS indicates that the message queue may contain messages.
                // Note, DBUS_DISPATCH_DATA_REMAINS really means that either we have messages in the
                // queue, or we have raw bytes buffered up that need to be parsed. When these bytes
                // are parsed, they may not add up to an entire message. Thus, it's possible to see
                // a status of DBUS_DISPATCH_DATA_REMAINS but not have a message yet.
                    clock_gettime(CLOCK_MONOTONIC, &(container->lastAccessTime));
                }
                else {
                    break;
                }
            } while (! mRequestToQuit);

            if (mRequestToQuit) {
                // `Mechanism CHECK_FOR_FREE` will release the DBusConnection
                container->lastAccessTime.tv_sec = 0;
                mConnsNeedCheck = true;
            }

            if (status == DBUS_DISPATCH_NEED_MEMORY) {
            // DBUS_DISPATCH_NEED_MEMORY indicates that there could be data,
            // but we can't know for sure without more memory.
                Logger::E("CDBusChannel", "DBus dispatching needs more memory.");
                break;
            }
        }

        // usleep - suspend execution for microsecond intervals
        // Even if there is no external request, dbus_connection_read_write_dispatch
        // needs to process it circularly
        usleep(20);
    }

    // The loop is left only because the runtime is shutting down. Close the
    // connection this dispatcher registered and drop the reference `conns`
    // keeps on this runnable.
    {
        Mutex::AutoLock lock(sConnsLock);
        num_DBUS_DISPATCHER--;
        for (std::vector<DBusConnectionContainer*>::iterator it = conns.begin();
                                                             it != conns.end(); ) {
            if ((*it)->user_data == static_cast<void*>(this)) {
                it = CloseAndEraseConnLocked(it);
            }
            else {
                it++;
            }
        }
    }

    return NOERROR;
}

void ShutdownDBusService()
{
    sDBusShutdown = true;
}

Boolean WaitDBusServiceShutdown(
    /* [in] */ int milliseconds)
{
    // The dispatchers poll, so they see the flag within one round; the wait
    // here is for the one that is in the middle of handling a message.
    int waited = 0;
    while (true) {
        {
            Mutex::AutoLock lock(sConnsLock);
            if (num_DBUS_DISPATCHER <= 0) {
                return true;
            }
        }
        if (waited >= milliseconds) {
            return false;
        }
        usleep(10000);
        waited += 10;
    }
}

/**
 * The pool the dispatchers run on.
 *
 * It is not the pool every other task of the runtime was put on, and there is
 * no such pool any more: a dispatcher's Run() is the loop that reads every
 * connection of this process and does not return, so a thread given to one is
 * given away for as long as the process lives, and a pool that has given all
 * of its threads away that way has nothing left to run anything else with -
 * which is how publishing one component too many used to hang. A pool of its
 * own is what keeps that to the dispatchers: nothing but a dispatcher is ever
 * put on it, so it is never asked for more threads than it has, and how many
 * components a process publishes has nothing to do with any thread number.
 *
 * How many there are is what ComoConfig::ThreadPool_MAX_DBUS_DISPATCHER says,
 * and it is the whole of the answer: one of them reads every connection.
 */
static ThreadPool* sDispatcherPool = nullptr;

static ThreadPool* DispatcherPool()
{
    if (nullptr == sDispatcherPool) {
        sDispatcherPool = new ThreadPool(ComoConfig::ThreadPool_MAX_DBUS_DISPATCHER);
        if ((nullptr != sDispatcherPool) && (sDispatcherPool->mThreadNum <= 0)) {
            delete sDispatcherPool;
            sDispatcherPool = nullptr;
        }
    }
    return sDispatcherPool;
}

/**
 * The threads that answer the `Invoke`s the dispatchers hand over.
 *
 * A dispatcher is not one of them: its Run() is the loop that reads the
 * connection and it does not return, so the pool the dispatchers were
 * started on keeps a thread for each of them for as long as the process
 * lives. These are the ones that are left to answer with, and they are
 * given a pool of their own for the same reason: how many of them there are
 * is then how many invokes are answered at one time, which is the whole of
 * what a service can do about a caller that is waiting.
 */
static ThreadPool* sStubInvokePool = nullptr;

static ThreadPool* StubInvokePool()
{
    if (nullptr == sStubInvokePool) {
        sStubInvokePool = new ThreadPool(ComoConfig::ThreadPool_MAX_STUB_INVOKE);
        if ((nullptr != sStubInvokePool) && (sStubInvokePool->mThreadNum <= 0)) {
            delete sStubInvokePool;
            sStubInvokePool = nullptr;
        }
    }
    return sStubInvokePool;
}

void StopDBusPools()
{
    /**
     * The dispatchers are asked to leave their loops first - see
     * ShutdownDBusService() - and CoStopAll() waits until they have. What is
     * left is the threads themselves: they are joined here, so that no thread
     * of the runtime is still running while the static objects below are
     * destroyed.
     */
    if (nullptr != sDispatcherPool) {
        (void)sDispatcherPool->StopAll();
    }
    if (nullptr != sStubInvokePool) {
        (void)sStubInvokePool->StopAll();
    }
}

static void SendInvokeReply(
    /* [in] */ DBusConnection* conn,
    /* [in] */ DBusMessage* msg,
    /* [in] */ ECode ec,
    /* [in] */ IParcel* resParcel)
{
    DBusMessageIter args;
    DBusMessageIter subArg;
    HANDLE resData;
    Long resSize;

    DBusMessage* reply = dbus_message_new_method_return(msg);
    if (nullptr == reply) {
        dbus_connection_flush(conn);
        return;
    }

    dbus_message_iter_init_append(reply, &args);
    dbus_message_iter_append_basic(&args, DBUS_TYPE_INT32, &ec);

    dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                     DBUS_TYPE_BYTE_AS_STRING, &subArg);
    resParcel->GetData(resData);
    resParcel->GetDataSize(resSize);
    dbus_message_iter_append_fixed_array(&subArg, DBUS_TYPE_BYTE,
                                                     &resData, resSize);
    dbus_message_iter_close_container(&args, &subArg);

    dbus_uint32_t serial = 0;
    if (! dbus_connection_send(conn, reply, &serial)) {
        Logger::E("CDBusChannel", "Send reply message failed.");
    }
    dbus_connection_flush(conn);
    dbus_message_unref(reply);
}

CDBusChannel::ServiceRunnable::InvokeTask::InvokeTask(
    /* [in] */ ServiceRunnable* runnable,
    /* [in] */ DBusConnection* conn,
    /* [in] */ DBusMessage* msg,
    /* [in] */ IParcel* argParcel,
    /* [in] */ IParcel* resParcel)
    : mRunnable(runnable)
    , mConn(dbus_connection_ref(conn))
    , mMsg(dbus_message_ref(msg))
    , mArgParcel(argParcel)
    , mResParcel(resParcel)
{}

CDBusChannel::ServiceRunnable::InvokeTask::~InvokeTask()
{
    // What is given back here is what an invoke that was never run - nobody
    // was left to run it - still owes the connection and the message.
    if (nullptr != mMsg) {
        dbus_message_unref(mMsg);
        mMsg = nullptr;
    }
    if (nullptr != mConn) {
        dbus_connection_unref(mConn);
        mConn = nullptr;
    }
}

ECode CDBusChannel::ServiceRunnable::InvokeTask::Run()
{
    ECode ec = mRunnable->mTarget->Invoke(mArgParcel, mResParcel);

    SendInvokeReply(mConn, mMsg, ec, mResParcel);

    // The answer is on its way, so this one is no longer one that a `Release`
    // has to wait for.
    dbus_message_unref(mMsg);
    mMsg = nullptr;
    dbus_connection_unref(mConn);
    mConn = nullptr;

    mRunnable->mInvokesInFlight.fetch_sub(1);

    return NOERROR;
}

DBusHandlerResult CDBusChannel::ServiceRunnable::HandleMessage(
    /* [in] */ DBusConnection* conn,
    /* [in] */ DBusMessage* msg,
    /* [in] */ void* arg)
{
    CDBusChannel::ServiceRunnable* thisRunnable = static_cast<CDBusChannel::ServiceRunnable*>(arg);

    /**
     * What lets an object go waits for the calls that came before it.
     *
     * The `Invoke`s themselves are not made to keep the order they came in:
     * a caller that is waiting for one to come back has no second one of its
     * own on the way, and callers that are not waiting for each other have
     * no order between them to keep. An object is different - a call that is
     * still in it when it is let go of is a call in something that is gone -
     * and so `Release` and `ReleaseObject` are answered only after every
     * `Invoke` taken off this connection before them has been answered.
     */
    if (dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "Release") ||
        dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "ReleaseObject")) {
        int waited = 0;
        while (0 != thisRunnable->mInvokesInFlight.load()) {
            usleep(1000);
            waited++;
            if (waited > ComoConfig::DBUS_METHOD_CALL_TIMEOUT) {
                Logger::E("CDBusChannel", "An invoke is still unanswered, and"
                                          " the object is let go of anyway.");
                break;
            }
        }
    }

    if (dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "GetComponentMetadata")) {
        Logger::D("CDBusChannel", "Handle GetComponentMetadata message");

        DBusMessageIter args;
        DBusMessageIter subArg;
        void* data = nullptr;
        Integer size = 0;

        if (! dbus_message_iter_init(msg, &args)) {
            Logger::E("CDBusChannel", "HandleMessage dbus_message_iter_init() error");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        if (DBUS_TYPE_ARRAY != dbus_message_iter_get_arg_type(&args)) {
            Logger::E("CDBusChannel", "HandleMessage dbus_message_iter_get_arg_type() error");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        dbus_message_iter_recurse(&args, &subArg);
        dbus_message_iter_get_fixed_array(&subArg, &data, (int*)&size);

#ifdef COMO_FUNCTION_SAFETY_RTOS
        void *buf = CDBusParcel::MemPoolAlloc(sizeof(CDBusParcel));
        if (nullptr == buf) {
            Logger::E("CDBusChannel", "MemPoolAlloc return nullptr.");
            return DBUS_HANDLER_RESULT_HANDLED;
        }

        CDBusParcel *cdbusParcel = new(buf) CDBusParcel();
        AutoPtr<IParcel> argParcel = cdbusParcel;
        cdbusParcel->SetFunFreeMem(CDBusParcel::MemPoolFree, 0);
#else
        AutoPtr<IParcel> argParcel = new CDBusParcel();
        if (nullptr == argParcel) {
            Logger::E("CDBusChannel", "HandleMessage new CDBusParcel() error");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
#endif

        argParcel->SetData(reinterpret_cast<HANDLE>(data), size);

        /**
         * What a CoclassID carries is the uuid of a coclass and, behind it, the
         * component that coclass belongs to - and there need not be one:
         * whether there is is written down as a tag, and a request anybody's
         * own writes says TAG_NULL when there is not, which is read back as
         * nothing behind the uuid. What comes out of a read that failed is not
         * anything anybody put there at all.
         */
        CoclassID cid;
        ECode ec = argParcel->ReadCoclassID(cid);
        Array<Byte>* metadata = nullptr;
        if (SUCCEEDED(ec) && (nullptr == cid.mCid)) {
            ec = E_NOT_FOUND_EXCEPTION;
        }
        if (SUCCEEDED(ec)) {
            AutoPtr<IMetaComponent> mc;
            ec = CoGetComponentMetadata(*cid.mCid, nullptr, mc);
            if (SUCCEEDED(ec)) {
                ec = mc->GetSerializedMetadata(metadata);
            }
        }
        ReleaseCoclassID(cid);

        DBusMessage* reply = dbus_message_new_method_return(msg);
        if (nullptr != reply) {
            dbus_message_iter_init_append(reply, &args);
            dbus_message_iter_append_basic(&args, DBUS_TYPE_INT32, &ec);

            HANDLE resData;
            Long resSize;
            if (SUCCEEDED(ec)) {
                resData = reinterpret_cast<HANDLE>(metadata->GetPayload());
                resSize = metadata->GetLength();
            }
            else {
                resData = reinterpret_cast<HANDLE>("");
                resSize = 1;
            }

            dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                             DBUS_TYPE_BYTE_AS_STRING, &subArg);
            dbus_message_iter_append_fixed_array(&subArg, DBUS_TYPE_BYTE,
                                                             &resData, resSize);
            dbus_message_iter_close_container(&args, &subArg);

            dbus_uint32_t serial = 0;
            if (! dbus_connection_send(conn, reply, &serial)) {
                Logger::E("CDBusChannel", "Send reply message failed.");
            }
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        }
        else {
            dbus_connection_flush(conn);
        }
        /**
         * The bytes are in the message by now: the answer of an argument the
         * callee looks after is a place, and the room it stands in is this
         * side's to let go of once it has been copied out of.
         */
        delete metadata;
    }
    else if (dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "Invoke")) {
        Logger::D("CDBusChannel", "Handle Invoke message.");

        DBusMessageIter args;
        DBusMessageIter subArg;
        void* data = nullptr;
        Integer size = 0;

        if (! dbus_message_iter_init(msg, &args)) {
            Logger::E("CDBusChannel", "Invoke message has no arguments.");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        if (DBUS_TYPE_ARRAY != dbus_message_iter_get_arg_type(&args)) {
            Logger::E("CDBusChannel", "Invoke message has no ARRAY arguments.");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        dbus_message_iter_recurse(&args, &subArg);
        dbus_message_iter_get_fixed_array(&subArg, &data, (int*)&size);

#ifdef COMO_FUNCTION_SAFETY_RTOS
        void *buf = CDBusParcel::MemPoolAlloc(sizeof(CDBusParcel));
        if (nullptr == buf) {
            Logger::E("CDBusChannel", "MemPoolAlloc return nullptr.");
            return DBUS_HANDLER_RESULT_HANDLED;
        }

        CDBusParcel *cdbusParcel = new(buf) CDBusParcel();
        AutoPtr<IParcel> argParcel = cdbusParcel;
        cdbusParcel->SetFunFreeMem(CDBusParcel::MemPoolFree, 0);
#else
        AutoPtr<IParcel> argParcel = new CDBusParcel();
        if (argParcel == nullptr) {
            Logger::E("CDBusChannel", "HandleMessage new CDBusParcel() error");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
#endif

        argParcel->SetData(reinterpret_cast<HANDLE>(data), size);

#ifdef COMO_FUNCTION_SAFETY_RTOS
        buf = CDBusParcel::MemPoolAlloc(sizeof(CDBusParcel));
        if (nullptr == buf) {
            Logger::E("CDBusChannel", "MemPoolAlloc return nullptr.");
            return DBUS_HANDLER_RESULT_HANDLED;
        }

        cdbusParcel = new(buf) CDBusParcel();
        AutoPtr<IParcel> resParcel = cdbusParcel;
        cdbusParcel->SetFunFreeMem(CDBusParcel::MemPoolFree, 0);
#else
        AutoPtr<IParcel> resParcel = new CDBusParcel();
        if (resParcel == nullptr) {
            Logger::E("CDBusChannel", "HandleMessage new CDBusParcel() error");
            return DBUS_HANDLER_RESULT_HANDLED;
        }
#endif

        /**
         * Handed over, so that the dispatcher goes back to the connection:
         * what is left to do with this call is entirely the object's, and
         * the connection is read while the object is busy with it.
         */
        AutoPtr<InvokeTask> task = new InvokeTask(thisRunnable, conn, msg,
                                                       argParcel, resParcel);
        if (nullptr != task) {
            ThreadPool* pool = StubInvokePool();

            thisRunnable->mInvokesInFlight.fetch_add(1);
            if (nullptr != pool) {
                AutoPtr<ThreadPoolExecutor::Worker> worker =
                                    new ThreadPoolExecutor::Worker(task);
                if ((nullptr != worker) && (0 == pool->AddTask(worker))) {
                    return DBUS_HANDLER_RESULT_HANDLED;
                }
            }
            thisRunnable->mInvokesInFlight.fetch_sub(1);
        }

        // Nobody to answer it but the dispatcher itself, then.
        ECode ec = thisRunnable->mTarget->Invoke(argParcel, resParcel);
        SendInvokeReply(conn, msg, ec, resParcel);
    }
    else if (dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "IsPeerAlive")) {
        Logger::D("CDBusChannel", "Handle IsPeerAlive message.");

        DBusMessageIter args;
        Boolean pong;
        RPCType type;
        AutoPtr<IStub> stub;

        ((CStub*)(thisRunnable->mTarget.Get()))->GetChannel()->GetRPCType(type);
        IObject* obj = ((CStub*)(thisRunnable->mTarget.Get()))->GetTarget();
        ECode ec = FindExportObject(type, obj, stub);
        if (SUCCEEDED(ec) && (stub == thisRunnable->mTarget)) {
            pong = true;
        }
        else {
            pong = false;
        }

        DBusMessage* reply = dbus_message_new_method_return(msg);
        if (nullptr != reply) {
            ECode ec = NOERROR;
            dbus_bool_t val = pong;

            dbus_message_iter_init_append(reply, &args);
            dbus_message_iter_append_basic(&args, DBUS_TYPE_INT32, &ec);
            dbus_message_iter_append_basic(&args, DBUS_TYPE_BOOLEAN, &val);

            dbus_uint32_t serial = 0;
            if (! dbus_connection_send(conn, reply, &serial)) {
                Logger::E("CDBusChannel", "Send reply message failed.");
            }
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        }
        else {
            dbus_connection_flush(conn);
        }
    }
    else if (dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "Release")) {
        Logger::D("CDBusChannel", "Handle Release message.");

        thisRunnable->mTarget->Release();
        thisRunnable->mRequestToQuit = true;

        DBusMessageIter args;

        DBusMessage* reply = dbus_message_new_method_return(msg);
        if (nullptr != reply) {
            ECode ec = NOERROR;
            dbus_bool_t val = TRUE;

            dbus_message_iter_init_append(reply, &args);
            dbus_message_iter_append_basic(&args, DBUS_TYPE_INT32, &ec);
            dbus_message_iter_append_basic(&args, DBUS_TYPE_BOOLEAN, &val);

            dbus_uint32_t serial = 0;
            if (! dbus_connection_send(conn, reply, &serial)) {
                Logger::E("CDBusChannel", "Send reply message failed.");
            }
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        }
        else {
            dbus_connection_flush(conn);
        }
    }
    else if (dbus_message_is_method_call(msg, STUB_INTERFACE_PATH, "ReleaseObject")) {
        DBusMessageIter args;
        DBusMessageIter subArg;
        Long hash;
        ECode ec = NOERROR;

    do {
        if (! dbus_message_iter_init(msg, &args)) {
            Logger_E("CDBusChannel", "ReleaseObject message has no arguments.");
            // goto ReleaseObjectExit;
            break;
        }
        if (DBUS_TYPE_UINT64 != dbus_message_iter_get_arg_type(&args)) {
            Logger_E("CDBusChannel", "ReleaseObject message has no UINT64 argument.");
            // goto ReleaseObjectExit;
            break;
        }

        dbus_message_iter_get_basic(&args, &hash);

        if (0 != hash) {
            // now, hash is CDBusChannel::mServerObjectId
            ec = UnregisterExportObjectById(RPCType::Local, hash);
            if (FAILED(ec)) {
                Logger::E("threadHandleMessage",
                                       "Object_Release error, ECode: 0x%X", ec);
            }
        }

    } while (0);
    // ReleaseObjectExit:

        DBusMessage* reply = dbus_message_new_method_return(msg);
        if (nullptr != reply) {
            dbus_message_iter_init_append(reply, &args);
            dbus_message_iter_append_basic(&args, DBUS_TYPE_INT32, &ec);
            dbus_uint32_t serial = 0;
            if (! dbus_connection_send(conn, reply, &serial)) {
                Logger_E("CDBusChannel", "Send reply message failed.");
            }
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        }
        else {
            dbus_connection_flush(conn);
        }
    }
    else if (dbus_message_is_method_call(msg, DBUS_INTERFACE_INTROSPECTABLE, "Introspect")) {
        DBusMessage* reply = dbus_message_new_method_return(msg);
        if (nullptr != reply) {
            const char *introspection_xml =
"<!DOCTYPE node PUBLIC \"-//freedesktop//DTD D-BUS Object Introspection 1.0//EN\"\n"
"\"http://www.freedesktop.org/standards/dbus/1.0/introspect.dtd\">\n"
"<node name=\"/com/example/sample_object0\">\n"
"  <interface name=\"com.example.SampleInterface0\">\n"
"    <method name=\"Frobate\">\n"
"      <arg name=\"foo\" type=\"i\" direction=\"in\"/>\n"
"      <arg name=\"bar\" type=\"s\" direction=\"out\"/>\n"
"      <arg name=\"baz\" type=\"a{us}\" direction=\"out\"/>\n"
"      <annotation name=\"org.freedesktop.DBus.Deprecated\" value=\"true\"/>\n"
"    </method>\n"
"    <method name=\"Bazify\">\n"
"      <arg name=\"bar\" type=\"(iiu)\" direction=\"in\"/>\n"
"      <arg name=\"bar\" type=\"v\" direction=\"out\"/>\n"
"    </method>\n"
"    <method name=\"Mogrify\">\n"
"      <arg name=\"bar\" type=\"(iiav)\" direction=\"in\"/>\n"
"    </method>\n"
"    <signal name=\"Changed\">\n"
"      <arg name=\"new_value\" type=\"b\"/>\n"
"    </signal>\n"
"    <property name=\"Bar\" type=\"y\" access=\"readwrite\"/>\n"
"  </interface>\n"
"  <node name=\"child_of_sample_object\"/>\n"
"  <node name=\"another_child_of_sample_object\"/>\n"
"</node>";
            dbus_message_append_args(reply, DBUS_TYPE_STRING, &introspection_xml,
                                                                DBUS_TYPE_INVALID);

            dbus_uint32_t serial = 0;
            if (! dbus_connection_send(conn, reply, &serial)) {
                Logger::E("CDBusChannel", "Send Introspect reply message failed.");
            }
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        }
        else {
            dbus_connection_flush(conn);
        }
    }
    else {
        const char* name = dbus_message_get_member(msg);
        if (nullptr != name) {
            Logger::D("CDBusChannel",
                 "The message which name is \"%s\" does not be handled.", name);
        }
    }

    return DBUS_HANDLER_RESULT_HANDLED;
}

//-------------------------------------------------------------------------------

const CoclassID CID_CDBusChannel =
        {{0x8efc6167,0xe82e,0x4c7d,0x89aa,{0x66,0x8f,0x39,0x7b,0x23,0xcc}}, &CID_COMORuntime};

COMO_INTERFACE_IMPL_1(CDBusChannel, Object, IRPCChannel);

COMO_OBJECT_IMPL(CDBusChannel);

CDBusChannel::CDBusChannel(
    /* [in] */ RPCType type,
    /* [in] */ RPCPeer peer)
    : mType(type)
    , mPeer(peer)
    , mStarted(false)
    , mServerObjectId(0)
    , mCond(mLock)
    , mServerName(nullptr)
    , mPubSocket(0)
{}

CMemPool *CDBusChannel::memPool = new CMemPool(nullptr, ComoConfig::POOL_SIZE_Channel,
                                               sizeof(CDBusChannel));
void *CDBusChannel::MemPoolAlloc(size_t ulSize)
{
    return memPool->Alloc(ulSize, MUST_USE_MEM_POOL);
}

void CDBusChannel::MemPoolFree(Short id, const void *p)
{
    memPool->Free((void *)p);
}

ECode CDBusChannel::Apply(
    /* [in] */ IInterfacePack* ipack)
{
    mName = InterfacePack::From(ipack)->GetDBusName();
    return NOERROR;
}

ECode CDBusChannel::GetRPCType(
    /* [out] */ RPCType& type)
{
    type = mType;
    return NOERROR;
}

ECode CDBusChannel::GetServerName(
    /* [out] */ String& serverName)
{
    serverName = mServerName;
    return NOERROR;
}

ECode CDBusChannel::SetServerName(
    /* [in] */ const String& serverName)
{
    mServerName = serverName;
    return NOERROR;
}

ECode CDBusChannel::SetServerObjectId(
        /* [out] */ Long serverObjectId)
{
    mServerObjectId = serverObjectId;
    return NOERROR;
}

ECode CDBusChannel::GetServerObjectId(
    /* [out] */ Long& serverObjectId)
{
    serverObjectId = mServerObjectId;
    return NOERROR;
}

ECode CDBusChannel::IsPeerAlive(
    /* [in, out] */ Long& lvalue,
    /* [out] */ Boolean& alive)
{
    ECode ec = NOERROR;
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args;
    alive = false;

    dbus_error_init(&err);

    /** dbus_bus_get_private(), see above.
     */
    conn = AcquireBusConnection(&err);

do {
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel",
                 "Connect to bus daemon failed, error is \"%s\".", err.message);
        alive = false;
        ec = E_RUNTIME_EXCEPTION;
        dbus_error_free(&err);
        // goto Exit;
        break;
    }

    msg = dbus_message_new_method_call(mName, STUB_OBJECT_PATH,
                                            STUB_INTERFACE_PATH, "IsPeerAlive");
    if (msg == nullptr) {
        Logger::E("CDBusChannel", "Fail to create dbus message.");
        alive = false;
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    Logger::D("CDBusChannel", "Send message.");

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel.IsPeerAlive()",
                          "Fail to send message, error is \"%s\"", err.message);
        alive = false;
        ec = E_REMOTE_EXCEPTION;
        dbus_error_free(&err);
        // goto Exit;
        break;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger::E("CDBusChannel", "Reply has no results.");
        alive = false;
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger::E("CDBusChannel", "The first result is not Integer.");
        alive = false;
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (SUCCEEDED(ec)) {
        if (! dbus_message_iter_next(&args)) {
            Logger::E("CDBusChannel", "Reply has no out arguments.");
            alive = false;
            ec = E_REMOTE_EXCEPTION;
            // goto Exit;
            break;
        }
        if (DBUS_TYPE_BOOLEAN != dbus_message_iter_get_arg_type(&args)) {
            Logger::E("CDBusChannel", "Reply arguments is not BOOLEAN.");
            alive = false;
            ec = E_REMOTE_EXCEPTION;
            // goto Exit;
            break;
        }

        dbus_bool_t val;
        dbus_message_iter_get_basic(&args, &val);
        alive = ((val == TRUE) ? true : false);
    }
    else {
        Logger::D("CDBusChannel", "Remote call failed with ec = 0x%X.", ec);
        alive = false;
    }

} while (0);
// Exit:

    EXIT_bus_connection_reused(msg, reply, conn, err);
    return ec;
}

ECode CDBusChannel::ReleasePeer(
    /* [out] */ Boolean& alive)
{
    ECode ec = NOERROR;
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args;
    alive = false;

    dbus_error_init(&err);

    /** dbus_bus_get_private(), see above.
     */
    conn = AcquireBusConnection(&err);

do {
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel",
                 "Connect to bus daemon failed, error is \"%s\".", err.message);
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    msg = dbus_message_new_method_call(mName, STUB_OBJECT_PATH,
                                                STUB_INTERFACE_PATH, "Release");
    if (nullptr == msg) {
        Logger::E("CDBusChannel", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    Logger::D("CDBusChannel", "Send message.");

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel.IsPeerAlive()",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger::E("CDBusChannel", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger::E("CDBusChannel", "The first result is not Integer.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (SUCCEEDED(ec)) {
        if (! dbus_message_iter_next(&args)) {
            Logger::E("CDBusChannel", "Reply has no out arguments.");
            ec = E_REMOTE_EXCEPTION;
            // goto Exit;
            break;
        }
        if (DBUS_TYPE_BOOLEAN != dbus_message_iter_get_arg_type(&args)) {
            Logger::E("CDBusChannel", "Reply arguments is not BOOLEAN.");
            ec = E_REMOTE_EXCEPTION;
            // goto Exit;
            break;
        }

        dbus_bool_t val;
        dbus_message_iter_get_basic(&args, &val);
        if (TRUE == val) {
            alive = true;
        }
        else {
            alive = false;
        }
    }
    else {
        Logger::D("CDBusChannel", "Remote call failed with ec = 0x%X.", ec);
    }

} while (0);
//Exit:

    EXIT_bus_connection_reused(msg, reply, conn, err);
    return ec;
}

ECode CDBusChannel::LinkToDeath(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ HANDLE cookie,
    /* [in] */ Integer flags)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode CDBusChannel::UnlinkToDeath(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ HANDLE cookie,
    /* [in] */ Integer flags,
    /* [out] */ AutoPtr<IDeathRecipient>* outRecipient)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode CDBusChannel::GetComponentMetadata(
    /* [in] */ const CoclassID& cid,
    /* [out, callee] */ Array<Byte>*& metadata)
{
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args, subArg;
    HANDLE data;
    Long size;
    ECode ec;

do {
    AutoPtr<IParcel> parcel;
    ec = CoCreateParcel(RPCType::Local, parcel);
    if (FAILED(ec)) {
        // goto Exit;
        break;
    }

    ec = parcel->WriteCoclassID(cid);
    if (FAILED(ec)) {
        // goto Exit;
        break;
    }

    dbus_error_init(&err);

    /** dbus_bus_get_private(), see above.
     */
    conn = AcquireBusConnection(&err);

    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel::GetComponentMetadata",
                  "Connect to bus daemon failed, error is \"%s\".", err.message);
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    msg = dbus_message_new_method_call(
            mName, STUB_OBJECT_PATH, STUB_INTERFACE_PATH, "GetComponentMetadata");
    if (nullptr == msg) {
        Logger::E("CDBusChannel", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_init_append(msg, &args);
    dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                             DBUS_TYPE_BYTE_AS_STRING, &subArg);
    parcel->GetData(data);
    parcel->GetDataSize(size);
    dbus_message_iter_append_fixed_array(&subArg, DBUS_TYPE_BYTE, &data, size);
    dbus_message_iter_close_container(&args, &subArg);

    Logger::D("CDBusChannel", "Send message.");

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel.GetComponentMetadata",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger::E("CDBusChannel", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger::E("CDBusChannel", "The first result is not Integer.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (SUCCEEDED(ec)) {
        if (! dbus_message_iter_next(&args)) {
            Logger::E("CDBusChannel", "Reply has no out arguments.");
            ec = E_REMOTE_EXCEPTION;
            // goto Exit;
            break;
        }
        if (DBUS_TYPE_ARRAY != dbus_message_iter_get_arg_type(&args)) {
            Logger::E("CDBusChannel", "Reply arguments is not array.");
            ec = E_REMOTE_EXCEPTION;
            // goto Exit;
            break;
        }

        void* replyData = nullptr;
        Integer replySize;
        dbus_message_iter_recurse(&args, &subArg);
        dbus_message_iter_get_fixed_array(&subArg, &replyData, &replySize);

        metadata = new Array<Byte>(Array<Byte>::Allocate(replySize));
        if (metadata->IsNull()) {
            delete metadata;
            metadata = nullptr;
            Logger::E("CDBusChannel", "Malloc %d size metadata failed.", replySize);
            ec = E_OUT_OF_MEMORY_ERROR;
            // goto Exit;
            break;
        }
        memcpy(metadata->GetPayload(), replyData, replySize);
    }
    else {
        Logger::D("CDBusChannel", "Remote call failed with ec = 0x%X.", ec);
    }

} while (0);
// Exit:

    EXIT_bus_connection_reused(msg, reply, conn, err);
    return ec;
}

ECode CDBusChannel::Invoke(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    ECode ec = NOERROR;
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args, subArg;
    HANDLE data;
    Long size;

    dbus_error_init(&err);

    /** dbus_bus_get_private(), see above.
     */
    conn = AcquireBusConnection(&err);

do {
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel::Invoke",
                  "Connect to bus daemon failed, error is \"%s\"", err.message);
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    msg = dbus_message_new_method_call(mName, STUB_OBJECT_PATH,
                                                 STUB_INTERFACE_PATH, "Invoke");
    if (msg == nullptr) {
        Logger::E("CDBusChannel", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_init_append(msg, &args);
    dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY,
                                             DBUS_TYPE_BYTE_AS_STRING, &subArg);
    argParcel->GetData(data);
    argParcel->GetDataSize(size);
    dbus_message_iter_append_fixed_array(&subArg, DBUS_TYPE_BYTE, &data, size);
    dbus_message_iter_close_container(&args, &subArg);

    Logger::D("CDBusChannel", "Send message.");

    /**
     * How long this call may take: what the caller asked for, when it asked
     * for something (see `CallTimeout`), and what D-Bus answers for when it
     * did not. A caller that asked for a shorter wait than the transport's
     * own gets the shorter one, so a call made on the caller's own thread is
     * bounded by the same moment a worker's would have been.
     */
    int timeoutMs = ComoConfig::DBUS_METHOD_CALL_TIMEOUT;
    Integer asked = GetThreadCallTimeoutMs();
    if ((asked >= 0) && (asked < timeoutMs)) {
        timeoutMs = (asked > 0) ? asked : 1;
    }

    reply = dbus_connection_send_with_reply_and_block(conn, msg, timeoutMs, &err);
    if (dbus_error_is_set(&err)) {
        Logger::E("CDBusChannel.Invoke",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger::E("CDBusChannel", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger::E("CDBusChannel", "The first result is not Integer.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (SUCCEEDED(ec)) {
#ifdef COMO_FUNCTION_SAFETY_RTOS
        void *buf = CDBusParcel::MemPoolAlloc(sizeof(CDBusParcel));
        if (nullptr == buf) {
            Logger::E("CDBusChannel", "MemPoolAlloc return nullptr.");
            ec = E_OUT_OF_MEMORY_ERROR;
            // goto Exit;
            break;
        }

        CDBusParcel *cdbusParcel = new(buf) CDBusParcel();
        resParcel = cdbusParcel;
        cdbusParcel->SetFunFreeMem(CDBusParcel::MemPoolFree, 0);
#else
        resParcel = new CDBusParcel();
        if (nullptr == resParcel) {
            Logger::E("CDBusChannel.Invoke", "Fail to new CDBusParcel()");
            ec = E_OUT_OF_MEMORY_ERROR;
            // goto Exit;
            break;
        }
#endif

        Integer hasOutArgs;
        method->GetOutArgumentsNumber(hasOutArgs);
        if (0 != hasOutArgs) {
            if (! dbus_message_iter_next(&args)) {
                Logger::E("CDBusChannel", "Reply has no out arguments.");
                ec = E_REMOTE_EXCEPTION;
                // goto Exit;
                break;
            }
            if (DBUS_TYPE_ARRAY != dbus_message_iter_get_arg_type(&args)) {
                Logger::E("CDBusChannel", "Reply arguments is not ARRAY.");
                ec = E_REMOTE_EXCEPTION;
                // goto Exit;
                break;
            }

            void* replyData = nullptr;
            Integer replySize;
            dbus_message_iter_recurse(&args, &subArg);
            dbus_message_iter_get_fixed_array(&subArg, &replyData, &replySize);
            if (nullptr != replyData) {
                resParcel->SetData(reinterpret_cast<HANDLE>(replyData), replySize);
            }
        }
    }
    else {
        Logger::D("CDBusChannel", "Remote call failed with ec = 0x%X.", ec);
    }

} while (0);
// Exit:

    EXIT_bus_connection_reused(msg, reply, conn, err);
    return ec;
}

ECode CDBusChannel::StartListening(
    /* [in] */ IStub* stub)
{
    if (mPeer != RPCPeer::Stub) {
        return NOERROR;
    }

    /**
     * Although the argument `stub` is bare pointer, but the object `runable`
     * stores `stub` in a smart pointer (AutoPtr): attribute mTarget of the
     * object `stub`.
     */
    AutoPtr<ThreadPoolExecutor::Runnable> runable = new ServiceRunnable(this, stub);
    if (nullptr == runable) {
        Logger::E("CDBusChannel::StartListening", "new ServiceRunnable error");
        return E_OUT_OF_MEMORY_ERROR;
    }

    /**
     * The connection is made here, on this thread, and not on a pool's.
     *
     * It used to be made by the runnable on the pool the dispatchers ran on,
     * and that pool is given away: a dispatcher's Run() is the loop that reads
     * every connection of this process and does not return, so a pool with
     * every thread of it given to a dispatcher has none left to make the next
     * connection with - and publishing then waits for a connection that is
     * never made. Nothing here needs a thread of its own but the reading.
     */
    ECode ec = static_cast<ServiceRunnable*>(runable.Get())->Listen();
    if (FAILED(ec)) {
        Logger::E("CDBusChannel::StartListening", "Listen failed with ec is 0x%X", ec);
        return ec;
    }

    /**
     * Whether this process wants one more thread to read its connections with.
     *
     * What is counted is dispatchers and not stubs: one dispatcher reads every
     * connection of the process, the ones this stub made included, so a
     * process that publishes a dozen of them still asks for one. Taking the
     * slot has to be one step with the test: two threads that test the counter
     * outside the lock would both take the last slot, and `conns` would then
     * be served - and cleaned up - by more threads than it is meant to have.
     */
    bool dispatchConnections = false;
    {
        Mutex::AutoLock lock(sConnsLock);
        if (num_DBUS_DISPATCHER < ComoConfig::ThreadPool_MAX_DBUS_DISPATCHER) {
            num_DBUS_DISPATCHER++;
            dispatchConnections = true;
        }
    }

    if (! dispatchConnections) {
        // Somebody is reading already, and reads this connection too. The
        // entry `conns` holds keeps what this one needs alive.
        return NOERROR;
    }

    ThreadPool* pool = DispatcherPool();
    if (nullptr == pool) {
        Mutex::AutoLock lock(sConnsLock);
        num_DBUS_DISPATCHER--;
        Logger::E("CDBusChannel::StartListening", "No pool to dispatch with.");
        return E_RUNTIME_EXCEPTION;
    }

    /**
     * Although the argument to the Worker is bare pointer, but it remembers
     * the task through a smart pointer (AutoPtr) before returning back.
     */
    AutoPtr<ThreadPoolExecutor::Worker> worker =
                                new ThreadPoolExecutor::Worker(runable);
    if ((nullptr == worker) || (0 != pool->AddTask(worker))) {
        Mutex::AutoLock lock(sConnsLock);
        num_DBUS_DISPATCHER--;
        Logger::E("CDBusChannel::StartListening", "Give the dispatcher to the pool failed.");
        return E_RUNTIME_EXCEPTION;
    }

    return NOERROR;
}

ECode CDBusChannel::Match(
    /* [in] */ IInterfacePack* ipack,
    /* [out] */ Boolean& matched)
{
    IDBusInterfacePack* idpack = IDBusInterfacePack::Probe(ipack);
    if (idpack != nullptr) {
        InterfacePack* pack = (InterfacePack*)idpack;
        if (pack->GetDBusName().Equals(mName)) {
            matched = true;
            return NOERROR;
        }
    }
    matched = false;
    return NOERROR;
}

ECode CDBusChannel::ReleaseObject(
    /* [in] */ Long objectId)
{
    ECode ec = NOERROR;
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args;

do {
    dbus_error_init(&err);

    /** dbus_bus_get_private(), see above.
     */
    conn = AcquireBusConnection(&err);
    if (dbus_error_is_set(&err)) {
        Logger_E("CDBusChannel::ReleaseObject",
                 "Connect to bus daemon failed, error is \"%s\".", err.message);
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    msg = dbus_message_new_method_call(mName, STUB_OBJECT_PATH,
                                           STUB_INTERFACE_PATH, "ReleaseObject");
    if (nullptr == msg) {
        Logger_E("CDBusChannel::ReleaseObject", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_init_append(msg, &args);

    dbus_message_iter_append_basic(&args, DBUS_TYPE_UINT64, &objectId);

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("CDBusChannel::ReleaseObject",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger_E("CDBusChannel::ReleaseObject", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger_E("CDBusChannel::ReleaseObject",
                                              "The first result is not INT32.");
        ec = E_REMOTE_EXCEPTION;
        // goto Exit;
        break;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (FAILED(ec)) {
        Logger_E("CDBusChannel::ReleaseObject",
                                       "Remote call failed with ec = 0x%X", ec);
    }

} while (0);
//Exit:

    EXIT_bus_connection_reused(msg, reply, conn, err);
    return ec;
}

ECode CDBusChannel::MonitorRuntime(
    /* [in] */ const Array<Byte>& request,
    /* [out] */ Array<Byte>& response)
{
    /**
     * What is asked of a channel here is to carry a command of the monitor to
     * whoever is on the other side of it, and to bring back what that one
     * answers. Over DBus there is no door it goes through: the calls a peer
     * takes are method calls of its own, and none of them is this one.
     *
     * It used to be answered with NOERROR and nothing, which told the caller
     * that what it asked for had been done. It had not, and there is no way
     * for a caller to tell "carried out, and there was nothing to say" from
     * "never went anywhere" - so the truth is what is said here.
     */
    Logger::E("CDBusChannel::MonitorRuntime",
              "A command of the monitor is not carried over DBus: %d byte(s)",
                                                        request.GetLength());
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode CDBusChannel::SetPubSocket(
    /* [in] */ HANDLE pubSocket)
{
    mPubSocket = pubSocket;
    return NOERROR;
}

} // namespace como
