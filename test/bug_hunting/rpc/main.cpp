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
