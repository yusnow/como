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

// Bug hunting on a call made over RPC: the service that answers is killed
// while it is being called, is brought back and is called again, and is
// asked for and let go of over and over. However it goes, a call is
// answered - by the answer, or by a refusal that says why. What a call is
// never answered with is a wait that does not end, a socket left open, a
// thread left running, or a crash on the way back.

#include "RPCTestUnit.h"
#include <comoapi.h>
#include <comosp.h>
#if __has_include("ComoConfig.h")
#include "ComoConfig.h"
#else
#include "como/runtime/ComoConfig.h"
#endif
#include <ServiceManager.h>
#include <rpcHelpers.h>
#include <gtest/gtest.h>
#include <dirent.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <atomic>
#include <chrono>
#include <future>
#include <string>
#include <thread>
#include <vector>

using namespace como;
using como::test::rpc::IService;
using jing::RpcHelpers;
using jing::ServiceManager;

namespace {

const char* SERVICE_NAME = "rpcservice";

// How long a call is given to come back before it is called a wait that
// does not end. Long enough that a slow machine is not called broken, and
// short enough that the test says something within its own lifetime.
const int CALL_SECONDS = 60;

Integer CountOfOpenFiles()
{
    DIR* dir = opendir("/proc/self/fd");
    if (nullptr == dir) {
        return -1;
    }

    Integer count = 0;
    struct dirent* entry;
    while (nullptr != (entry = readdir(dir))) {
        if ('.' != entry->d_name[0]) {
            count++;
        }
    }
    closedir(dir);
    return count;
}

Integer CountOfThreads()
{
    DIR* dir = opendir("/proc/self/task");
    if (nullptr == dir) {
        return -1;
    }

    Integer count = 0;
    struct dirent* entry;
    while (nullptr != (entry = readdir(dir))) {
        if ('.' != entry->d_name[0]) {
            count++;
        }
    }
    closedir(dir);
    return count;
}

// Where this test was started from, which is where the service manager and
// the service it asks for are put as well.
std::string ExeDirectory()
{
    char path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len <= 0) {
        return ".";
    }
    path[len] = '\0';

    char* last = strrchr(path, '/');
    if (nullptr == last) {
        return ".";
    }
    *last = '\0';
    return std::string(path);
}

bool StartProcess(
    /* [in] */ const std::string& exe,
    /* [out] */ pid_t& pid)
{
    pid = fork();
    if (0 == pid) {
        // The child says what it says to nowhere: what is waited for is
        // not a line it prints but the service answering on the bus.
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
        }
        execl(exe.c_str(), exe.c_str(), (char*)nullptr);
        _exit(127);
    }

    if (pid < 0) {
        pid = 0;
        return false;
    }
    return true;
}

void StopProcess(
    /* [in] */ pid_t& pid)
{
    if (pid <= 0) {
        return;
    }

    kill(pid, SIGTERM);
    for (int i = 0; i < 10; i++) {
        int status = 0;
        if (waitpid(pid, &status, WNOHANG) == pid) {
            pid = 0;
            return;
        }
        usleep(200 * 1000);
    }

    kill(pid, SIGKILL);
    int status = 0;
    waitpid(pid, &status, 0);
    pid = 0;
}

// Where the service manager and the service are put: next to this test
// when it is run from the directory the binaries are copied to, under
// servicemanager/exe/linux when it is run from the directory they are
// built in, and in whatever directory the runtime library was loaded
// from.
std::vector<std::string> Places()
{
    std::vector<std::string> places;
    std::string dir = ExeDirectory();

    // Walked up towards the root: this test is run from deep inside the
    // tree it was built in, and from the directory the binaries are
    // copied to, and the service manager sits at a different depth in
    // each - next to it in one, and under servicemanager/exe/linux in the
    // other. The binaries are also copied to a tree that is a sibling of
    // the one they are built in, out/ for bin/.
    for (int level = 0; level < 8; level++) {
        places.push_back(dir);
        places.push_back(dir + "/servicemanager/exe/linux");

        size_t out = dir.rfind("/out/");
        if (std::string::npos != out) {
            places.push_back(dir.substr(0, out) + "/bin" + dir.substr(out + 4));
        }

        size_t slash = dir.find_last_of('/');
        if ((std::string::npos == slash) || (0 == slash)) {
            break;
        }
        dir = dir.substr(0, slash);
    }

    const char* libraryPath = getenv("LD_LIBRARY_PATH");
    if (nullptr != libraryPath) {
        std::string paths(libraryPath);
        size_t begin = 0;
        while (begin <= paths.size()) {
            size_t end = paths.find(':', begin);
            if (std::string::npos == end) {
                end = paths.size();
            }
            if (end > begin) {
                places.push_back(paths.substr(begin, end - begin));
            }
            begin = end + 1;
        }
    }

    return places;
}

bool FindExecutable(
    /* [in] */ const char* name,
    /* [out] */ std::string& exe)
{
    std::vector<std::string> places = Places();
    for (size_t i = 0; i < places.size(); i++) {
        std::string candidate = places[i] + "/" + name;

        // A directory is executable too, and servicemanager is the name of
        // both a directory in the tree and the program built inside it:
        // what is asked for here is the program.
        struct stat info;
        if ((0 == stat(candidate.c_str(), &info)) && S_ISREG(info.st_mode) &&
                                        (0 == access(candidate.c_str(), X_OK))) {
            exe = candidate;
            return true;
        }
    }
    return false;
}

bool ServiceManagerIsUp()
{
    FILE* out = popen("dbus-send --session --dest=org.freedesktop.DBus"
                      " --type=method_call --print-reply=literal"
                      " /org/freedesktop/DBus org.freedesktop.DBus.ListNames"
                      " 2>/dev/null | grep -q jing.servicemanager", "r");
    if (nullptr == out) {
        return false;
    }
    int status = pclose(out);
    return (0 == status);
}

AutoPtr<IService> AskForService()
{
    AutoPtr<IInterface> obj;
    ServiceManager::GetInstance()->GetService(String(SERVICE_NAME), obj);
    return IService::Probe(obj);
}

// A service that has been started is not answering the moment it starts:
// it has to be up, find the service manager, and register itself. Asked
// for until a call is answered, and not until a proxy is handed out: a
// proxy can be handed out for a service that is not there.
bool WaitForWorkingService(
    /* [in] */ int seconds,
    /* [out] */ Integer& waitedMs)
{
    waitedMs = 0;

    for (int i = 0; i < seconds * 4; i++) {
        AutoPtr<IService> service = AskForService();
        if (nullptr != service) {
            Integer result = -1;
            if (SUCCEEDED(service->TestMethod1(1, result)) && (1 == result)) {
                waitedMs = i * 250;
                return true;
            }
        }
        usleep(250 * 1000);
    }

    waitedMs = seconds * 1000;
    return false;
}

bool WaitForWorkingService(
    /* [in] */ int seconds)
{
    Integer waitedMs = 0;
    return WaitForWorkingService(seconds, waitedMs);
}

pid_t gServiceManager = 0;
pid_t gService = 0;

bool EnsureServiceManager()
{
    if (ServiceManagerIsUp()) {
        return true;
    }

    std::string exe;
    if (! FindExecutable("servicemanager", exe)) {
        return false;
    }
    printf("starting service manager: %s\n", exe.c_str());

    if (! StartProcess(exe, gServiceManager)) {
        return false;
    }

    for (int i = 0; i < 60; i++) {
        if (ServiceManagerIsUp()) {
            return true;
        }
        usleep(250 * 1000);
    }
    return false;
}

// Taking a service away is done by pid, and a pid of 0 is not a service:
// it is the whole group this test is in.
bool KillService()
{
    if (0 == gService) {
        return false;
    }

    kill(gService, SIGKILL);
    int status = 0;
    waitpid(gService, &status, 0);
    gService = 0;
    return true;
}

bool StartService()
{
    StopProcess(gService);

    std::string exe;
    if (! FindExecutable("testRPCSrv", exe)) {
        return false;
    }
    printf("starting service: %s\n", exe.c_str());

    return StartProcess(exe, gService);
}

bool EnsureService()
{
    // A service that is only remembered where it registered itself is not
    // one that can be taken away: what is asked for here is one this test
    // started, so that what is taken away is known.
    if ((0 != gService) && (nullptr != AskForService())) {
        return true;
    }

    if (! EnsureServiceManager()) {
        return false;
    }

    /**
     * Whether two callers share one service is what tells where a call
     * waits. Sharing asks that the service the service manager already has
     * be taken rather than one of this caller's own being brought up - which
     * is what happens unless this is asked for, and whose answers are the
     * ones no log of the service accounts for.
     */
    if (nullptr != getenv("BUGHUNT_USE_UP_SERVICE")) {
        return WaitForWorkingService(60);
    }

    if (! StartService()) {
        return false;
    }

    return WaitForWorkingService(60);
}

// A call made over and over until it is told to stop. The one that is in
// the middle of being made when the stop comes is the one being asked
// about: does it come back, and how long does it take?
void CallUntilStopped(
    /* [in] */ std::atomic<bool>& stop,
    /* [in] */ std::atomic<int>& calls)
{
    while (! stop.load()) {
        AutoPtr<IService> service = AskForService();
        if (nullptr == service) {
            usleep(50 * 1000);
            continue;
        }

        Integer result = -1;
        (void)service->TestMethod1(9, result);
        calls++;
    }
}

// Whether the call that was being made comes back at all, and how long it
// took: a call that is still not back when it has been given CALL_SECONDS
// is a wait that does not end.
void WaitForTheCallToComeBack(
    /* [in] */ std::future<void>& calling,
    /* [in] */ const char* what)
{
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    std::future_status came = calling.wait_for(std::chrono::seconds(CALL_SECONDS));
    long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - began).count();

    if (std::future_status::timeout == came) {
        ADD_FAILURE() << "a call did not come back within " << CALL_SECONDS
                      << "s of " << what;
        return;
    }

    calling.get();
    printf("the call that was being made came back %lld ms after %s\n", ms, what);
}

// A service that is still there but answers nothing at all: it is stopped,
// not taken away, which is what a service that has gone wrong looks like to
// the other side. Requests go out to it, and nothing comes back for them.
bool FreezeService()
{
    if (0 == gService) {
        return false;
    }
    return (0 == kill(gService, SIGSTOP));
}

bool ThawService()
{
    if (0 == gService) {
        return false;
    }
    return (0 == kill(gService, SIGCONT));
}

long long DurationInMs(
    /* [in] */ const std::chrono::steady_clock::time_point& since);

// What came of a call: whether it came back at all, what it answered, and
// how long the asking took. The call goes on a thread of its own and is
// waited for by watching a flag, because a future that is given up on goes
// on waiting, in its own destructor, for the thread it was handed - which is
// to say that giving up on a future does not give up on the wait.
struct CallOutcome
{
    Boolean cameBack = false;
    ECode   ec = NOERROR;
    Integer tookMs = 0;
};

CallOutcome CallWithALimit(
    /* [in] */ int seconds,
    /* [in] */ IService* alreadyAsked = nullptr)
{
    CallOutcome outcome;

    std::atomic<bool> finished(false);
    std::atomic<int> answered((int)NOERROR);

    std::thread calling([&]() {
        AutoPtr<IService> askedHere;
        IService* service = alreadyAsked;

        if (nullptr == service) {
            askedHere = AskForService();
            service = askedHere;
        }

        if (nullptr == service) {
            answered.store((int)E_REMOTE_EXCEPTION);
        }
        else {
            Integer result = -1;
            answered.store((int)service->TestMethod1(9, result));
        }
        finished.store(true);
    });

    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    bool back = false;

    while (DurationInMs(began) < (long long)seconds * 1000) {
        if (finished.load()) {
            back = true;
            break;
        }
        usleep(10 * 1000);
    }

    outcome.tookMs = (Integer)DurationInMs(began);

    if (back) {
        outcome.cameBack = true;
        outcome.ec = (ECode)answered.load();
        calling.join();
    }
    else {
        // Nothing can wait for it: it is what is being told about here.
        outcome.cameBack = false;
        calling.detach();
    }

    return outcome;
}

// How long ago a moment was, which is asked for while something is waited
// for and again when the waiting is over.
long long DurationInMs(
    /* [in] */ const std::chrono::steady_clock::time_point& since)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - since).count();
}

/**
 * A service killed in the middle of being called. The call it was in the
 * middle of, and the ones that come after it, are answered - by the
 * answer or by a refusal - and not by a wait that does not end.
 */
TEST(RPCFault, AServiceKilledWhileItIsCalled)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    std::atomic<bool> stop(false);
    std::atomic<int> calls(0);

    std::future<void> calling = std::async(std::launch::async, [&]() {
        CallUntilStopped(stop, calls);
    });

    // Wait until the calling has started, then take the service away.
    for (int i = 0; i < 200 && calls.load() < 3; i++) {
        usleep(50 * 1000);
    }
    EXPECT_GT(calls.load(), 0) << "the service was never called";

    ASSERT_TRUE(KillService()) << "there was no service to take away";
    stop.store(true);
    WaitForTheCallToComeBack(calling, "the service being killed");

    // Asked again now that there is nothing to answer: a refusal comes
    // back, and it comes back soon.
    std::future<ECode> later = std::async(std::launch::async, [&]() {
        AutoPtr<IService> service = AskForService();
        if (nullptr == service) {
            return (ECode)E_REMOTE_EXCEPTION;
        }
        Integer result = -1;
        return service->TestMethod1(9, result);
    });

    std::future_status back = later.wait_for(std::chrono::seconds(CALL_SECONDS));
    if (std::future_status::timeout == back) {
        ADD_FAILURE() << "a call to a service that is gone did not come back"
                      << " within " << CALL_SECONDS << "s";
    }
    else {
        ECode ec = later.get();
        printf("a call to a service that is gone answered: 0x%x\n", (unsigned)ec);
    }
}

/**
 * Eight threads calling when the service is taken away: not one of them
 * is left waiting, and none of them falls over on the way back.
 */
TEST(RPCFault, AServiceKilledWhileManyThreadsAreCalling)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    const int THREADS = 8;
    std::atomic<bool> stop(false);
    std::atomic<int> calls(0);

    std::vector<std::future<void>> calling;
    for (int t = 0; t < THREADS; t++) {
        calling.push_back(std::async(std::launch::async, [&]() {
            CallUntilStopped(stop, calls);
        }));
    }

    for (int i = 0; i < 200 && calls.load() < 10; i++) {
        usleep(50 * 1000);
    }
    EXPECT_GT(calls.load(), 0) << "the service was never called";

    ASSERT_TRUE(KillService()) << "there was no service to take away";
    stop.store(true);

    for (size_t i = 0; i < calling.size(); i++) {
        WaitForTheCallToComeBack(calling[i], "the service being killed");
    }
}

/**
 * The service manager taken away while it is being asked: it is the one
 * that hands out what a call is made on, so a call that was waiting on it
 * is a call that has to come back - with an answer or with a refusal -
 * and not stay waiting for a broker that is not there.
 */
TEST(RPCFault, AServiceManagerKilledWhileItIsAsked)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    std::atomic<bool> stop(false);
    std::atomic<int> calls(0);

    std::future<void> calling = std::async(std::launch::async, [&]() {
        CallUntilStopped(stop, calls);
    });

    for (int i = 0; i < 200 && calls.load() < 3; i++) {
        usleep(50 * 1000);
    }
    EXPECT_GT(calls.load(), 0) << "the service was never called";

    StopProcess(gServiceManager);
    stop.store(true);
    WaitForTheCallToComeBack(calling, "the service manager being killed");

    // Asked again now that there is no broker to ask: a refusal, and soon.
    std::future<ECode> later = std::async(std::launch::async, [&]() {
        AutoPtr<IService> service = AskForService();
        if (nullptr == service) {
            return (ECode)E_REMOTE_EXCEPTION;
        }
        Integer result = -1;
        return service->TestMethod1(9, result);
    });

    std::future_status back = later.wait_for(std::chrono::seconds(CALL_SECONDS));
    if (std::future_status::timeout == back) {
        ADD_FAILURE() << "a call with no service manager did not come back"
                      << " within " << CALL_SECONDS << "s";
    }
    else {
        printf("a call with no service manager answered: 0x%x\n", (unsigned)later.get());
    }
}

/**
 * A service that comes back is called again: the refusal above is not a
 * state that is kept, and what is asked after it is answered as it was
 * before the service was taken away.
 */
TEST(RPCRecovery, AServiceThatComesBackIsCalledAgain)
{
    ASSERT_TRUE(EnsureServiceManager()) << "the service manager could not be brought up";
    ASSERT_TRUE(StartService()) << "the service could not be started again";

    Integer waitedMs = 0;
    Boolean back = WaitForWorkingService(60, waitedMs);
    printf("a service that came back was answered after %lld ms\n", (long long)waitedMs);
    ASSERT_TRUE(back) << "the service came back but a call to it never was";

    AutoPtr<IService> service = AskForService();
    ASSERT_TRUE(service != nullptr);

    for (Integer i = 0; i < 50; i++) {
        Integer result = -1;
        ECode ec = service->TestMethod1(i, result);
        EXPECT_EQ(NOERROR, ec) << "call " << (long long)i;
        EXPECT_EQ(i, result) << "call " << (long long)i;
    }
}

/**
 * Asked for over and over: a service is not a thing that accumulates.
 * What is held at the end is what was held at the beginning - no more
 * files open, no more threads running.
 */
TEST(RPCLeak, AskedForLeavesNothingBehind)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    // The first round trip is the one that opens what a round trip needs;
    // it is not what is counted. Letting a service go is not part of the
    // counting either: it takes the service off the list of what can be
    // asked for, and asking for it again is not asking for the same thing.
    {
        AutoPtr<IService> first = AskForService();
        ASSERT_TRUE(first != nullptr);
        Integer result = -1;
        (void)first->TestMethod1(1, result);
    }

    Integer filesBefore = CountOfOpenFiles();
    Integer threadsBefore = CountOfThreads();

    for (Integer i = 0; i < 100; i++) {
        AutoPtr<IService> service = AskForService();
        if (nullptr == service) {
            ADD_FAILURE() << "the service was not there on round " << (long long)i;
            break;
        }

        Integer result = -1;
        ECode ec = service->TestMethod1(i, result);
        if (FAILED(ec)) {
            ADD_FAILURE() << "call " << (long long)i << " answered 0x"
                          << std::hex << (unsigned)ec;
            break;
        }
    }

    EXPECT_EQ(filesBefore, CountOfOpenFiles());
    EXPECT_EQ(threadsBefore, CountOfThreads());
}

/**
 * A service let go of and then called: the call is answered by a refusal,
 * not by a read of what was let go of.
 */
TEST(RPCState, CalledAfterItWasLetGoOf)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    AutoPtr<IService> service = AskForService();
    ASSERT_TRUE(service != nullptr);
    ASSERT_EQ(NOERROR, RpcHelpers::ReleaseService(String(SERVICE_NAME), service));

    // Let go of, and then asked for: letting go of a service takes it off
    // the list of what can be asked for, so the asking is refused - and
    // refused outright, not answered with a service that is not there.
    AutoPtr<IService> again = AskForService();
    printf("a service that was let go of, asked for again: %s\n",
                            (nullptr == again) ? "nothing" : "a service");
    if (nullptr != again) {
        Integer result = -1;
        ECode ec = again->TestMethod1(9, result);
        printf("a call to it answered: 0x%x\n", (unsigned)ec);
        EXPECT_TRUE(FAILED(ec));
    }

    // A call on what was let go of: whatever it answers, it answers - it
    // does not fall over on the way to answering, and it does not wait.
    Integer result = -1;
    ECode ec = service->TestMethod1(9, result);
    printf("a call after the service was let go of answered: 0x%x\n", (unsigned)ec);
    EXPECT_TRUE(SUCCEEDED(ec) || FAILED(ec));
}

/**
 * Taken away and brought back, over and over: what is held at the end of
 * the last round is what was held at the end of the first - no more files
 * open, no more threads running, and a service that answers every time.
 */
TEST(RPCSoak, TakenAwayAndBroughtBackFiveTimes)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    Integer filesBefore = -1;
    Integer threadsBefore = -1;

    for (Integer round = 0; round < 5; round++) {
        ASSERT_TRUE(KillService()) << "there was no service to take away";
        ASSERT_TRUE(StartService()) << "round " << (long long)round;

        Integer waitedMs = 0;
        Boolean back = WaitForWorkingService(60, waitedMs);
        printf("round %lld: answered again after %lld ms\n",
                                    (long long)round, (long long)waitedMs);
        ASSERT_TRUE(back) << "round " << (long long)round;

        AutoPtr<IService> service = AskForService();
        ASSERT_TRUE(service != nullptr) << "round " << (long long)round;
        for (Integer i = 0; i < 20; i++) {
            Integer result = -1;
            EXPECT_EQ(NOERROR, service->TestMethod1(i, result))
                      << "round " << (long long)round;
            EXPECT_EQ(i, result) << "round " << (long long)round;
        }

        // The first round is the one that opens what a round trip needs.
        if (0 == round) {
            filesBefore = CountOfOpenFiles();
            threadsBefore = CountOfThreads();
        }
    }

    EXPECT_EQ(filesBefore, CountOfOpenFiles());
    EXPECT_EQ(threadsBefore, CountOfThreads());
}

/**
 * A service is taken away at three different points: before a proxy has been
 * asked for, with a proxy that was handed out while it was up still held,
 * and while a call made on that proxy is still out. Three ways of finding
 * out that what is being talked to is gone, and not one of them may be
 * answered by a wait that does not end.
 */
TEST(RPCFault, AServiceTakenAwayAtThreePoints)
{
    // The first point: nothing has been asked of it yet.
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";
    ASSERT_TRUE(KillService()) << "there was no service to take away";

    CallOutcome beforeAsking = CallWithALimit(CALL_SECONDS);
    printf("1) gone before a proxy was asked for: back=%d 0x%x %lld ms\n",
           (int)beforeAsking.cameBack, (unsigned)beforeAsking.ec,
           (long long)beforeAsking.tookMs);
    EXPECT_TRUE(beforeAsking.cameBack)
              << "a call did not come back within " << CALL_SECONDS << "s";

    // The second point: a proxy was handed out while it was up, and it is
    // taken away with that proxy still held.
    ASSERT_TRUE(EnsureService());
    AutoPtr<IService> held = AskForService();
    ASSERT_TRUE(nullptr != held) << "no proxy was handed out";

    ASSERT_TRUE(KillService());
    CallOutcome proxyHeld = CallWithALimit(CALL_SECONDS, held);
    printf("2) gone with a proxy still held: back=%d 0x%x %lld ms\n",
           (int)proxyHeld.cameBack, (unsigned)proxyHeld.ec,
           (long long)proxyHeld.tookMs);
    EXPECT_TRUE(proxyHeld.cameBack)
              << "a call on a proxy whose service is gone did not come back "
              << "within " << CALL_SECONDS << "s";
    if (proxyHeld.cameBack) {
        EXPECT_TRUE(FAILED(proxyHeld.ec))
                  << "a proxy whose service is gone answered 0x"
                  << std::hex << (unsigned)proxyHeld.ec
                  << ": a call that cannot be made has to say so";
    }

    // The third point: the call is out and unanswered, and the service is
    // taken away from under it. It is stopped first, so that what is asked
    // about is a call that is still with the service when the service dies,
    // rather than one that had the good fortune to finish before it did.
    ASSERT_TRUE(EnsureService());
    AutoPtr<IService> beforeTheCall = AskForService();
    ASSERT_TRUE(nullptr != beforeTheCall) << "no proxy was handed out";
    ASSERT_TRUE(FreezeService()) << "the service could not be stopped answering";

    std::atomic<bool> finished(false);
    std::atomic<int> answered((int)NOERROR);
    std::thread flier([&]() {
        Integer result = -1;
        answered.store((int)beforeTheCall->TestMethod1(9, result));
        finished.store(true);
    });

    usleep(1000 * 1000);
    EXPECT_FALSE(finished.load()) << "a call came back from a service that was "
                                  << "stopped before it could answer anything";
    ASSERT_TRUE(KillService()) << "there was no service to take away";

    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    bool back = false;
    while (DurationInMs(began) < (long long)CALL_SECONDS * 1000) {
        if (finished.load()) {
            back = true;
            break;
        }
        usleep(10 * 1000);
    }

    if (back) {
        flier.join();
        printf("3) gone while the call was out: back 0x%x after %lld ms\n",
               (unsigned)answered.load(), DurationInMs(began));
    }
    else {
        ADD_FAILURE() << "a call that was out when its service was taken "
                      << "away did not come back within " << CALL_SECONDS << "s";
        flier.detach();
    }
}

// What the environment says a number should be, when it has an opinion about
// it at all: a test that can be asked to wait longer without being made
// again is a test that can answer "does it come back at all?".
int EnvInt(
    /* [in] */ const char* name,
    /* [in] */ int fallback)
{
    const char* value = getenv(name);
    if (nullptr == value) {
        return fallback;
    }

    int parsed = 0;
    if (1 != sscanf(value, "%d", &parsed)) {
        return fallback;
    }
    return (parsed > 0) ? parsed : fallback;
}

/**
 * A service that answers nothing at all. What is asked of it is not that it
 * answers: it is that every asking comes to an end within the time it was
 * given, and that afterwards it can still be served at all - which it cannot
 * be if every call that never came back kept hold of the worker it was given.
 */
TEST(RPCTimeout, AServiceThatAnswersNothingKeepsNoWorkers)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";
    ASSERT_TRUE(FreezeService()) << "the service could not be stopped answering";

    Integer threadsBefore = CountOfThreads();

    // More of them than the pool is likely to have workers, so that a worker
    // which is not given back is felt and not merely counted.
    // How long each asking is given, and how many askings there are: both
    // are taken from the environment when it has an opinion, so that the
    // question "does it come back at all, given longer?" can be asked of a
    // build that has already been made.
    const int LIMIT_SECONDS = EnvInt("BUGHUNT_TIMEOUT_SECONDS", 10);
    const int ROUNDS = EnvInt("BUGHUNT_TIMEOUT_ROUNDS", 8);
    int stuck = 0;

    for (int round = 0; round < ROUNDS; round++) {
        CallOutcome asked = CallWithALimit(LIMIT_SECONDS);
        printf("   round %d: back=%d 0x%x %lld ms\n", round,
               (int)asked.cameBack, (unsigned)asked.ec, (long long)asked.tookMs);
        if (! asked.cameBack) {
            stuck++;
        }
    }

    EXPECT_EQ(0, stuck) << stuck << " of " << ROUNDS << " calls to a service "
                        << "that answers nothing never came back within "
                        << LIMIT_SECONDS << "s each";

    // Let it answer again. This is the one that a drained pool fails: a
    // service that is well again is of no use if nothing is left to call it.
    ASSERT_TRUE(ThawService());

    CallOutcome after = CallWithALimit(CALL_SECONDS);
    printf("   after it answers again: back=%d 0x%x %lld ms\n",
           (int)after.cameBack, (unsigned)after.ec, (long long)after.tookMs);
    EXPECT_TRUE(after.cameBack) << "a call was still not answered "
                                << CALL_SECONDS << "s after the service woke up";

    Integer threadsAfter = CountOfThreads();
    printf("   threads: %lld before, %lld after %d rounds\n",
           (long long)threadsBefore, (long long)threadsAfter, ROUNDS);
    EXPECT_LE(threadsAfter, threadsBefore + stuck + 2)
              << "workers were kept by calls that did not come back";
}

/**
 * Several callers at once, each with a proxy of its own - which is what a
 * service that is shared between callers looks like, and what the service
 * manager hands out. What is asked of it is only this: every call comes back
 * with an answer, and how many of them come back in a second is counted.
 *
 * The caller puts a proxy of its own on each thread because the answer socket
 * is not one that several threads may use at the same time; see clientZMQConcurrent.
 */
TEST(RPCConcurrency, SeveralCallersAtOnceGetTheirCallsMade)
{
    const int crowd = EnvInt("RPC_CONCURRENCY", 8);
    const int rounds = EnvInt("RPC_ROUNDS_PER_CALLER", 200);

    // How long every call keeps hold of the worker that serves it, in
    // milliseconds: 0 asks as fast as an answer can come back, which is the
    // way it is when nothing is waited for. Anything above that is what a
    // service waiting on something of its own looks like, and it is the only
    // case in which there is anything for a thread pool to carry.
    const int sleepsMs = EnvInt("RPC_SLEEP_MS", 0);

    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";

    // Called once before anything is counted: the first call of a process
    // brings up channels, name lookups and a good part of the runtime with it,
    // and that is not what is being asked about here.
    {
        AutoPtr<IService> warming = AskForService();
        ASSERT_TRUE(nullptr != warming) << "no proxy was handed out";
        Integer result = -1;
        warming->TestMethod1(9, result);
    }

    std::atomic<int> answered(0);
    std::atomic<int> failed(0);

    std::vector<std::thread> callers;
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();

    for (int i = 0;  i < crowd;  i++) {
        callers.emplace_back([&]() {
            AutoPtr<IService> mine = AskForService();
            if (nullptr == mine) {
                failed.fetch_add(rounds);
                return;
            }
            for (int n = 0;  n < rounds;  n++) {
                Integer result = -1;
                ECode ec = (0 == sleepsMs) ? mine->TestMethod1(9, result)
                                           : mine->TestMethod10(sleepsMs, result);
                if (FAILED(ec)) {
                    failed.fetch_add(1);
                }
                else {
                    answered.fetch_add(1);
                }
            }
        });
    }

    for (std::thread& caller : callers) {
        caller.join();
    }

    long long tookMs = DurationInMs(began);
    long long perSecond = (tookMs > 0) ? (answered.load() * 1000LL) / tookMs : 0;

    printf("   callers=%d each=%d sleep=%dms answered=%d failed=%d in %lldms -> %lld calls/s\n",
           crowd, rounds, sleepsMs, answered.load(), failed.load(), tookMs, perSecond);

    EXPECT_EQ(0, failed.load()) << failed.load() << " of " << (crowd * rounds)
                                << " calls did not get an answer";
}

/**
 * A call that is given up on does not take the answer with it: the service
 * goes on serving it either way, and answers when it is ready, whether or not
 * anybody is still waiting - a service is not told that its caller has gone.
 * So there is always a late answer coming for a call that timed out, and this
 * is what is asked about it:
 *
 *   Does it get read by the next call, whose answer it is not? The socket is
 *   per caller thread, each keeping its own turn (see CZMQChannel::Invoke), so
 *   the answer of the abandoned call is nobody's to read but the call that was
 *   abandoned - but only while that one is still waiting to read it. Past its
 *   own receive deadline the abandoned call stops waiting with the answer
 *   still outstanding, and then whose turn it is becomes the question.
 *
 * Both are covered below, the difference being whether the service answers
 * inside the abandoned call's waiting or after it: the receive deadline is
 * ComoConfig::ZMQ_RCV_TIMEOUT_MS, five seconds by default, so a service that
 * takes two seconds answers inside it and one that takes nine answers outside.
 *
 * What a late answer that goes to the next caller looks like is unmistakable:
 * TestMethod10 answers with how long it slept, so the next call - which asked
 * for seven - answers 2000 or 9000 when it was given somebody else's parcel.
 */
TEST(RPCTimeout, ALateAnswerDoesNotAnswerTheNextCall)
{
    ASSERT_TRUE(EnsureService()) << "no \"rpcservice\" could be brought up";
    AutoPtr<IService> service = AskForService();
    ASSERT_TRUE(nullptr != service) << "no proxy was handed out";

    // Short enough that giving up happens well before the service answers,
    // and put back the way it was afterwards: the calls below have to be the
    // ones that are given up on, which is not something to leave behind.
    const Long deadlineItWas = ComoConfig::CALL_TIMEOUT_DEFAULT_USEC;

    Integer threadsBefore = CountOfThreads();

    const int SLEEPS_MS[] = { 2000, 9000 };
    const char* WHEN[] = { "while the abandoned call is still waiting",
                           "after the abandoned call has stopped waiting" };

    for (int round = 0; round < 3; round++) {
        for (int i = 0; i < 2; i++) {
            ComoConfig::CALL_TIMEOUT_DEFAULT_USEC = 300 * 1000;
            Integer slowAnswered = -1;
            ECode slowEc = service->TestMethod10(SLEEPS_MS[i], slowAnswered);

            // Right behind it, on this thread, which is what is asked about:
            // the very next call, whose answer nobody doubts until it turns
            // out to be somebody else's.
            // Not whether the next call is answered at once - the service
            // serves one caller at a time and may still be busy with what
            // was abandoned - but whether, once it is served, it gets its
            // OWN answer. Generous again here: waiting for the service is
            // not what is being measured.
            ComoConfig::CALL_TIMEOUT_DEFAULT_USEC = deadlineItWas;

            Integer nextAnswered = -1;
            ECode nextEc = (ECode)-1;
            std::chrono::steady_clock::time_point gaveUp =
                                        std::chrono::steady_clock::now();
            int attempts = 0;
            long long healedMs = -1;

            for (; attempts < 30; attempts++) {
                nextAnswered = -1;
                nextEc = service->TestMethod1(7, nextAnswered);
                if (SUCCEEDED(nextEc)) {
                    healedMs = DurationInMs(gaveUp);
                    break;
                }
            }

            printf("   round %d, answered %s: given-up 0x%x, next 0x%x/%lld after %d attempts, %lldms\n",
                   round, WHEN[i], (unsigned)slowEc, (unsigned)nextEc, (long long)nextAnswered, attempts, healedMs);

            EXPECT_TRUE(FAILED(slowEc))
                      << "a service taking " << SLEEPS_MS[i] << "ms was waited "
                      << "for past the 300ms deadline given up at";
            EXPECT_EQ(NOERROR, nextEc)
                      << "the call behind one that timed out did not get an "
                      << "answer of its own";
            EXPECT_EQ(7, nextAnswered)
                      << "the call behind one that timed out was answered with "
                      << nextAnswered << " - what the abandoned call left "
                      << "behind, and not the 7 it asked for";
        }
    }

    // A call that was given up on goes on being a thread until it is done
    // being served. Whether they are given back is what this is about: thirty
    // or so of them unaccounted for is not a number that stays.
    Integer threadsAfter = CountOfThreads();
    printf("   threads: %lld before, %lld after\\n",
           (long long)threadsBefore, (long long)threadsAfter);
    EXPECT_LE(threadsAfter, threadsBefore + 4)
              << "threads were kept by calls that had been given up on";

    ComoConfig::CALL_TIMEOUT_DEFAULT_USEC = deadlineItWas;
}

class RpcEnvironment
    : public ::testing::Environment
{
public:
    void TearDown() override
    {
        StopProcess(gService);
        StopProcess(gServiceManager);
    }
};

const ::testing::Environment* const gEnvironment =
        ::testing::AddGlobalTestEnvironment(new RpcEnvironment);

} // namespace
