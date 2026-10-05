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
 * rpcStress: one binary, two halves of a sustained RPC stress run.
 *
 *   --mode=service  puts a CService up under a name of its own on a port of
 *                   its own, and answers whatever comes. Many of these run at
 *                   once, so a caller has more than one peer to choose from.
 *
 *   --mode=client   makes calls, and what it asks is chosen by a seed that is
 *                   printed, so everything it did can be done again: which
 *                   peer, which method, which arguments, how many callers at
 *                   once, how long between two calls, and when to take a peer,
 *                   let it go, and take another.
 *
 * What it is for is not throughput. Every answer is checked against the thing
 * that was asked for - an echo is an echo, a reversed array is the array
 * backwards, a wrong enum value is refused - and an answer that is not what
 * was asked for is printed as STRESS-ANOMALY with the seed and the thread
 * that asked. A peer that is gone is not an anomaly: it is a call that did
 * not get made, and it is counted by its ECode.
 *
 * The name does not begin with "test" on purpose: runAllTests.sh looks for
 * -name 'test*', and a binary that runs for twenty minutes must not be
 * something the suite picks up and then reports as a timeout.
 */

#include "RPCTestUnit.h"

#include <comoapi.h>
#include <comosp.h>
#include <ServiceManager.h>

#include "ComoConfig.h"
#include "CZMQUtils.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <dirent.h>
#include <unistd.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Char;
using como::Double;
using como::ECode;
using como::Float;
using como::IInterface;
using como::Integer;
using como::Long;
using como::Short;
using como::String;

using como::test::rpc::CService;
using como::test::rpc::IID_IService;
using como::test::rpc::IService;
using como::test::rpc::ITestInterface;
using como::test::rpc::StressEnum;

using jing::ServiceManager;

//----------------------------------------------------------------------------
// What the run is counted into.
//----------------------------------------------------------------------------

static std::atomic<Long>  gCalls{0};
static std::atomic<Long>  gAnomalies{0};
static std::atomic<Long>  gGets{0};
static std::atomic<Long>  gGetFailures{0};
static std::atomic<Long>  gReleases{0};
static std::atomic<Long>  gObjectCalls{0};
static std::atomic<Long>  gCallersStarted{0};
static std::atomic<Long>  gCallersJoined{0};
static std::atomic<bool>  gStop{false};

/**
 * What is asked, and what it answered with, are counted together: a count of
 * ECode alone says "some call failed" and not what it was that failed, and
 * the one thing worth knowing about a failing call is which call it was.
 */
enum Method {
    M_GET  = 0,     // taking a peer out of the service manager
    M_1    = 1,
    M_2    = 2,
    M_3    = 3,
    M_4    = 4,
    M_5    = 5,
    M_6    = 6,
    M_7    = 7,
    M_9    = 9,
    M_10   = 10,
    M_OBJ  = 11     // a call made on an object the service handed out
};

static std::mutex         gEcMutex;
static std::map<uint64_t, Long> gEcCounts;   // (method << 32) | ECode

static void CountEc(
    /* [in] */ Method method,
    /* [in] */ ECode ec)
{
    if (NOERROR == ec) {
        return;
    }
    std::lock_guard<std::mutex> lock(gEcMutex);
    gEcCounts[((uint64_t)method << 32) | (uint32_t)ec]++;
}

/**
 * What an object answers when it adds to what it was asked: as far towards it
 * as the type goes and no further, which is what CTestObject and
 * CParcelableTestObject now do - an Integer asked with INT32_MAX does not
 * overflow, it stops.
 */
static Integer AddedWithoutOverflowing(
    /* [in] */ Integer value,
    /* [in] */ Integer by)
{
    return (value > INT32_MAX - by) ? INT32_MAX : value + by;
}

static void Anomaly(
    /* [in] */ const std::string& what)
{
    gAnomalies++;
    printf("STRESS-ANOMALY %s\n", what.c_str());
    fflush(stdout);
}

//----------------------------------------------------------------------------
// Small questions asked of /proc about this process.
//----------------------------------------------------------------------------

static Long CountEntriesIn(
    /* [in] */ const char* dir)
{
    DIR* d = opendir(dir);
    if (nullptr == d) {
        return -1;
    }
    Long n = 0;
    while (true) {
        struct dirent* e = readdir(d);
        if (nullptr == e) {
            break;
        }
        if (('.' == e->d_name[0]) &&
                (('\0' == e->d_name[1]) ||
                 (('.' == e->d_name[1]) && ('\0' == e->d_name[2])))) {
            continue;
        }
        n++;
    }
    closedir(d);
    return n;
}

static Long RssKB()
{
    FILE* f = fopen("/proc/self/status", "r");
    if (nullptr == f) {
        return -1;
    }
    char line[256];
    Long kb = -1;
    while (nullptr != fgets(line, sizeof(line), f)) {
        if (0 == strncmp(line, "VmRSS:", 6)) {
            kb = atol(line + 6);
            break;
        }
    }
    fclose(f);
    return kb;
}

//----------------------------------------------------------------------------
// Arguments: what a randomized call is made with.
//
// Every set here holds the ordinary, the edges of the type, and something big
// enough to be more than one parcel buffer: an empty string, a string that
// fills one, an empty array, an array of sixteen thousand. A value that is not
// one the service answers for is among them too - an enum the service has no
// name for is refused, and being refused is the answer that is expected.
//----------------------------------------------------------------------------

class Dice
{
public:
    explicit Dice(
        /* [in] */ uint64_t seed)
        : mRng(seed)
    {}

    uint32_t Below(
        /* [in] */ uint32_t n)
    {
        return (0 == n) ? 0 : (mRng() % n);
    }

    Integer AnInteger()
    {
        static const Integer EDGES[] = {
            0, 1, -1, 2, -2, 127, 128, -128, 65535, 65536,
            INT32_MAX, INT32_MIN
        };
        if (Below(4) == 0) {
            return EDGES[Below(sizeof(EDGES) / sizeof(EDGES[0]))];
        }
        return (Integer)mRng();
    }

    Long ALong()
    {
        static const Long EDGES[] = { 0, 1, -1, INT64_MAX, INT64_MIN };
        if (Below(4) == 0) {
            return EDGES[Below(sizeof(EDGES) / sizeof(EDGES[0]))];
        }
        Long v = (Long)mRng();
        return (v << 32) | (Long)mRng();
    }

    Boolean ABoolean() { return (0 == Below(2)); }
    Char AChar()       { return (Char)(32 + Below(90)); }
    Short AShort()     { return (Short)(Below(4) == 0 ? INT16_MIN + Below(65535)
                                                      : Below(65535)); }
    Float AFloat()     { return (Float)(mRng() % 100000) / (Float)(1 + Below(1000)); }
    Double ADouble()   { return (Double)(mRng() % 1000000) / (Double)(1 + Below(1000)); }

    /**
     * A string: empty, one character, four thousand, sixty-four thousand, or
     * however many this roll comes to. The big ones are what make a parcel
     * grow past the buffer it was born with.
     */
    String AString()
    {
        Long size;
        switch (Below(6)) {
            case 0: size = 0;                    break;
            case 1: size = 1;                    break;
            case 2: size = 1 + Below(64);        break;
            case 3: size = 4096;                 break;
            case 4: size = 65536;                break;
            default: size = 1 + Below(2000);     break;
        }
        std::string s((size_t)size, ' ');
        for (Long i = 0;  i < size;  i++) {
            s[(size_t)i] = (char)('a' + Below(26));
        }
        return String(s.c_str());
    }

    Array<Integer> AnIntegerArray()
    {
        static const Long SIZES[] = { 0, 1, 2, 3, 64, 1024, 16384 };
        Long size = SIZES[Below(sizeof(SIZES) / sizeof(SIZES[0]))];
        Array<Integer> a(size);
        for (Long i = 0;  i < size;  i++) {
            a[i] = AnInteger();
        }
        return a;
    }

    Array<String> AStringArray()
    {
        static const Long SIZES[] = { 0, 1, 2, 8, 64 };
        Long size = SIZES[Below(sizeof(SIZES) / sizeof(SIZES[0]))];
        Array<String> a(size);
        for (Long i = 0;  i < size;  i++) {
            a[i] = AString();
        }
        return a;
    }

    /**
     * What a service that keeps its worker for a while is asked with: nothing,
     * a moment, and two numbers it does not wait for - a negative one and one
     * past the minute it answers for at most.
     */
    Integer ASleepMs()
    {
        static const Integer VALUES[] = { 0, 0, 1, 2, 5, 20, -1, 70000 };
        return VALUES[Below(sizeof(VALUES) / sizeof(VALUES[0]))];
    }

    Integer AnEnumValue()
    {
        // 4 and beyond are not StressEnum: the service refuses them, and that
        // is the answer that is asked for.
        static const Integer VALUES[] = { 0, 1, 2, 3, 3, 4, -1, 99 };
        return VALUES[Below(sizeof(VALUES) / sizeof(VALUES[0]))];
    }

private:
    std::mt19937 mRng;
};

//----------------------------------------------------------------------------
// One caller.
//----------------------------------------------------------------------------

class Caller
{
public:
    Caller(
        /* [in] */ int id,
        /* [in] */ uint64_t seed,
        /* [in] */ const std::vector<std::string>& services,
        /* [in] */ uint32_t minDelayUs,
        /* [in] */ uint32_t maxDelayUs,
        /* [in] */ int only,
        /* [in] */ Boolean churn,
        /* [in] */ Boolean release)
        : mId(id)
        , mDice(seed)
        , mServices(services)
        , mMinDelayUs(minDelayUs)
        , mMaxDelayUs(maxDelayUs)
        , mOnly(only)
        , mChurn(churn)
        , mRelease(release)
    {}

    void Loop()
    {
        /**
         * A peer taken once and kept: the smallest possible shape of a run,
         * for when the question is "is it the calling or the coming and going
         * of peers that does it".
         */
        if (! mChurn) {
            while ((nullptr == mPeer[0]) && (! gStop.load())) {
                TakeAPeer(0);
                if (nullptr == mPeer[0]) {
                    usleep(200 * 1000);
                }
            }
        }

        while (! gStop.load()) {
            if (! mChurn) {
                MakeACall();
                if ((0 != mMinDelayUs) || (0 != mMaxDelayUs)) {
                    uint32_t d = mMinDelayUs +
                            ((mMaxDelayUs > mMinDelayUs)
                                ? mDice.Below(mMaxDelayUs - mMinDelayUs + 1) : 0);
                    if (0 != d) {
                        usleep(d);
                    }
                }
                continue;
            }
            switch (mDice.Below(100)) {
                case 0: case 1: case 2: case 3: case 4:
                case 5: case 6: case 7: case 8: case 9:
                case 10: case 11:
                    TakeAPeer();
                    break;

                case 12: case 13: case 14: case 15:
                case 16: case 17: case 18: case 19:
                    LetAPeerGo();
                    break;

                case 20: case 21: case 22: case 23: case 24: case 25:
                    CallAnObject();
                    break;

                case 26: case 27: case 28:
                    WaitAWhile();
                    break;

                default:
                    MakeACall();
                    break;
            }

            if (mMaxDelayUs > mMinDelayUs) {
                uint32_t d = mMinDelayUs + mDice.Below(mMaxDelayUs - mMinDelayUs + 1);
                if (0 != d) {
                    usleep(d);
                }
            }
            else if (0 != mMinDelayUs) {
                usleep(mMinDelayUs);
            }
        }
    }

private:
    /**
     * A peer to call. Two are held at once, and which one a call goes to is
     * rolled: a caller that has two peers and uses them both is asking about
     * a channel that is shared, which a caller with one is not.
     */
    AutoPtr<IService>& Pick()
    {
        return (0 == mDice.Below(2)) ? mPeer[0] : mPeer[1];
    }

    const char* NameOfAPeer()
    {
        return mServices[mDice.Below((uint32_t)mServices.size())].c_str();
    }

    void TakeAPeer(
        /* [in] */ int slot = -1)
    {
        const char* name = NameOfAPeer();
        AutoPtr<IInterface> obj;
        ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                String("ServiceManager"), String(name), obj);
        gGets++;
        CountEc(M_GET, ec);
        if (FAILED(ec) || (nullptr == obj)) {
            /**
             * A peer that is not there is a peer that was taken away, and that
             * is the whole point of taking them away: it is counted, and it is
             * not an anomaly.
             */
            gGetFailures++;
            return;
        }
        AutoPtr<IService> svc = IService::Probe(obj);
        if (nullptr == svc) {
            Anomaly(std::string("a peer called ") + name +
                    " came back and is not an IService");
            return;
        }
        if (slot < 0) {
            Pick() = svc;
        }
        else {
            mPeer[slot] = svc;
        }
    }

    void LetAPeerGo()
    {
        AutoPtr<IService>& held = Pick();
        if (nullptr != held) {
            held = nullptr;
            gReleases++;
        }
    }

    void WaitAWhile()
    {
        usleep(1000 + mDice.Below(50000));
    }

    AutoPtr<IService>& APeerOrNone()
    {
        AutoPtr<IService>& held = Pick();
        if (nullptr == held) {
            TakeAPeer();
        }
        return held;
    }

    void MakeACall()
    {
        AutoPtr<IService>& svc = APeerOrNone();
        if (nullptr == svc) {
            return;
        }

        /**
         * One method alone, when the run is asked for one: the fastest way
         * from "calls are failing" to "this call is failing".
         */
        if (0 != mOnly) {
            switch (mOnly) {
                case M_1:  Method1(svc);  return;
                case M_2:  Method2(svc);  return;
                case M_3:  Method3(svc);  return;
                case M_4:  Method4(svc);  return;
                case M_5:  Method5(svc);  return;
                case M_6:  Method6(svc);  return;
                case M_7:  Method7(svc);  return;
                case M_9:  Method9(svc);  return;
                case M_10: Method10(svc); return;
                default: break;
            }
        }

        switch (mDice.Below(9)) {
            case 0: Method1(svc); break;
            case 1: Method2(svc); break;
            case 2: Method3(svc); break;
            case 3: Method6(svc); break;
            case 4: Method7(svc); break;
            case 5: Method9(svc); break;
            case 6: Method10(svc); break;
            case 7: Method4(svc); break;
            default: Method5(svc); break;
        }
    }

    void Method1(
        /* [in] */ AutoPtr<IService>& svc)
    {
        Integer arg = mDice.AnInteger();
        Integer result = 0;
        ECode ec = svc->TestMethod1(arg, result);
        gCalls++;
        CountEc(M_1, ec);
        if (NOERROR == ec) {
            if (result != arg) {
                Anomaly(What("TestMethod1", "in", arg, "out", result));
            }
        }
    }

    void Method2(
        /* [in] */ AutoPtr<IService>& svc)
    {
        Integer a1 = mDice.AnInteger(), r1 = 0;
        Long    a2 = mDice.ALong(),     r2 = 0;
        Boolean a3 = mDice.ABoolean(),  r3 = false;
        Char    a4 = mDice.AChar(),     r4 = 0;
        Short   a5 = mDice.AShort(),    r5 = 0;
        Double  a6 = mDice.ADouble(),   r6 = 0;
        Float   a7 = mDice.AFloat(),    r7 = 0;
        Integer a8 = mDice.AnInteger(), r8 = 0;
        Float   a9 = mDice.AFloat(),    r9 = 0;
        Double  a10 = mDice.ADouble(),  r10 = 0;
        Double  a11 = mDice.ADouble(),  r11 = 0;
        Float   a12 = mDice.AFloat(),   r12 = 0;
        Float   a13 = mDice.AFloat(),   r13 = 0;
        Double  a14 = mDice.ADouble(),  r14 = 0;
        Double  a15 = mDice.ADouble(),  r15 = 0;
        Float   a16 = mDice.AFloat(),   r16 = 0;

        ECode ec = svc->TestMethod2(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10,
                                    a11, a12, a13, a14, a15, a16,
                                    r1, r2, r3, r4, r5, r6, r7, r8, r9, r10,
                                    r11, r12, r13, r14, r15, r16);
        gCalls++;
        CountEc(M_2, ec);
        if (FAILED(ec)) {
            return;
        }
        if ((r1 != a1) || (r2 != a2) || (r3 != a3) || (r4 != a4) ||
            (r5 != a5) || (r6 != a6) || (r7 != a7) || (r8 != a8) ||
            (r9 != a9) || (r10 != a10) || (r11 != a11) || (r12 != a12) ||
            (r13 != a13) || (r14 != a14) || (r15 != a15) || (r16 != a16)) {
            char detail[320];
            snprintf(detail, sizeof(detail),
                     "TestMethod2 asked with %d %lld %d %d %d and answered"
                     " %d %lld %d %d %d",
                     a1, (long long)a2, (int)a3, (int)a4, (int)a5,
                     r1, (long long)r2, (int)r3, (int)r4, (int)r5);
            Anomaly(detail);
        }
    }

    void Method3(
        /* [in] */ AutoPtr<IService>& svc)
    {
        Integer arg = mDice.AnInteger();
        String  text = mDice.AString();
        Integer r1 = 0;
        String  r2;
        ECode ec = svc->TestMethod3(arg, text, r1, r2);
        gCalls++;
        CountEc(M_3, ec);
        if (FAILED(ec)) {
            return;
        }
        if (r1 != arg) {
            Anomaly(What("TestMethod3", "in", arg, "out", r1));
        }
        if ((r2.GetLength() != text.GetLength()) ||
            ((0 != text.GetLength()) &&
             (0 != strncmp(r2.string(), text.string(), (size_t)text.GetLength())))) {
            char detail[200];
            snprintf(detail, sizeof(detail),
                     "TestMethod3 asked with %d bytes and answered %d",
                     (int)text.GetLength(), (int)r2.GetLength());
            Anomaly(detail);
        }
    }

    void Method6(
        /* [in] */ AutoPtr<IService>& svc)
    {
        Array<Integer> arg = mDice.AnIntegerArray();
        Array<Integer> result;
        ECode ec = svc->TestMethod6(arg, &result);
        gCalls++;
        CountEc(M_6, ec);
        if (FAILED(ec)) {
            return;
        }
        Long size = arg.GetLength();
        if (result.GetLength() != size) {
            char detail[160];
            snprintf(detail, sizeof(detail),
                     "TestMethod6 asked with %d elements and answered %d",
                     (int)size, (int)result.GetLength());
            Anomaly(detail);
            return;
        }
        for (Long i = 0;  i < size;  i++) {
            if (result[i] != arg[size - i - 1]) {
                char detail[160];
                snprintf(detail, sizeof(detail),
                         "TestMethod6 answered %d where %d was at %d",
                         result[i], arg[size - i - 1], (int)i);
                Anomaly(detail);
                return;
            }
        }
    }

    void Method7(
        /* [in] */ AutoPtr<IService>& svc)
    {
        static const char* NAMES[] = { "Zero", "One", "Two", "Three" };

        Integer value = mDice.AnEnumValue();
        Integer r1 = -1;
        String  r2;
        ECode ec = svc->TestMethod7((StressEnum)value, r1, r2);
        gCalls++;
        CountEc(M_7, ec);

        if (value < 0 || value > 3) {
            /**
             * What is asked for here is refused: an enum this service has no
             * name for is not an answer it can give.
             */
            if (NOERROR == ec) {
                Anomaly(std::string("TestMethod7 was asked ") +
                        std::to_string(value) + " and did not refuse it");
            }
            return;
        }
        if (NOERROR != ec) {
            return;
        }
        if ((r1 != value) || (0 != strcmp(r2.string(), NAMES[value]))) {
            Anomaly(std::string("TestMethod7 was asked ") + std::to_string(value) +
                    " and answered " + r2.string());
        }
    }

    void Method9(
        /* [in] */ AutoPtr<IService>& svc)
    {
        Array<String> arg = mDice.AStringArray();
        Integer r1 = -1;
        String  r2;
        ECode ec = svc->TestMethod9(arg, r1, r2);
        gCalls++;
        CountEc(M_9, ec);
        if (FAILED(ec)) {
            return;
        }
        if (r1 != (Integer)arg.GetLength()) {
            Anomaly(What("TestMethod9", "in", (Integer)arg.GetLength(),
                         "out", r1));
            return;
        }
        String last = (arg.GetLength() > 0) ? arg[arg.GetLength() - 1]
                                            : String("");
        if ((r2.GetLength() != last.GetLength()) ||
            ((0 != last.GetLength()) &&
             (0 != strncmp(r2.string(), last.string(), (size_t)last.GetLength())))) {
            Anomaly(std::string("TestMethod9 answered a string of ") +
                    std::to_string((int)r2.GetLength()) + " bytes where " +
                    std::to_string((int)last.GetLength()) + " was last");
        }
    }

    void Method10(
        /* [in] */ AutoPtr<IService>& svc)
    {
        Integer arg = mDice.ASleepMs();
        Integer r = -1;
        ECode ec = svc->TestMethod10(arg, r);
        gCalls++;
        CountEc(M_10, ec);
        if ((NOERROR == ec) && (r != arg)) {
            Anomaly(What("TestMethod10", "in", arg, "out", r));
        }
    }

    /**
     * An object out of the service, and a call made on it: what is asked here
     * is whether a peer that hands out objects keeps them, and whether the
     * caller's end of one is let go of when it is let go of.
     */
    void Method4(
        /* [in] */ AutoPtr<IService>& svc)
    {
        AutoPtr<ITestInterface> obj;
        ECode ec = svc->TestMethod4(obj);
        gCalls++;
        CountEc(M_4, ec);
        if (FAILED(ec) || (nullptr == obj)) {
            return;
        }
        // A CTestObject: what its GetValue answers is its own, and it is 12.
        CallOnAnObject(obj, 3, 12);
    }

    void Method5(
        /* [in] */ AutoPtr<IService>& svc)
    {
        AutoPtr<ITestInterface> obj;
        ECode ec = svc->TestMethod5(obj);
        gCalls++;
        CountEc(M_5, ec);
        if (FAILED(ec) || (nullptr == obj)) {
            return;
        }
        /**
         * A CParcelableTestObject: it comes back over the channel as a parcel,
         * and what it writes into one is 23 (see its WriteToParcel), so 23 is
         * what its GetValue answers on this side - not the 12 of the object
         * that is not parcelable.
         */
        CallOnAnObject(obj, 6, 23);
    }

    void CallOnAnObject(
        /* [in] */ AutoPtr<ITestInterface>& obj,
        /* [in] */ Integer addedByTheService,
        /* [in] */ Integer valueItAnswersWith)
    {
        Integer arg = mDice.AnInteger();
        Integer r = 0;
        ECode ec = obj->TestMethod1(arg, r);
        gObjectCalls++;
        CountEc(M_OBJ, ec);
        if ((NOERROR == ec) &&
                (r != AddedWithoutOverflowing(arg, addedByTheService))) {
            Anomaly(What("an object's TestMethod1", "in", arg, "out", r));
        }

        Integer value = 0;
        ec = obj->GetValue(value);
        gObjectCalls++;
        CountEc(M_OBJ, ec);
        if ((NOERROR == ec) && (valueItAnswersWith != value)) {
            Anomaly(What("an object's GetValue", "in", valueItAnswersWith,
                         "out", value));
        }

        if (mRelease) {
            LetTheObjectGo(obj);
        }
    }

    /**
     * Letting go of an object the service handed out.
     *
     * Letting go of the AutoPtr is not enough, and that is the whole of what
     * this is about: what the service gave out stays on its export table and
     * keeps the place it took in the pool of workers that answer for exported
     * objects - a hundred of them, see ComoConfig::MAX_SIZE_WorkerList - until
     * the service is told this caller is through with it. A caller that drops
     * objects without saying so has, after a hundred of them, taken away the
     * service's ability to hand out another one at all, and nothing gives it
     * back. What says so is ReleaseObject, and the id it is said about comes
     * out of the object's own pack.
     */
    void LetTheObjectGo(
        /* [in] */ AutoPtr<ITestInterface>& obj)
    {
        IProxy* proxy = IProxy::Probe(obj);
        if (nullptr == proxy) {
            return;
        }
        AutoPtr<IInterfacePack> ipack;
        ECode ec = proxy->GetIpack(ipack);
        if (FAILED(ec) || (nullptr == ipack)) {
            CountEc(M_OBJ, ec);
            return;
        }
        Long hash = 0;
        ipack->GetServerObjectId(hash);
        ec = proxy->ReleaseObject(hash);
        gReleases++;
        CountEc(M_OBJ, ec);
    }

    /**
     * An object: taken out of the service and called on, without going
     * through TakeAPeer again - what is asked about is the object's own end of
     * the exchange, and how long it stays.
     */
    void CallAnObject()
    {
        AutoPtr<IService>& svc = APeerOrNone();
        if (nullptr == svc) {
            return;
        }
        if (0 == mDice.Below(2)) {
            Method4(svc);
        }
        else {
            Method5(svc);
        }
    }

    static std::string What(
        /* [in] */ const char* method,
        /* [in] */ const char* asked,
        /* [in] */ Integer a,
        /* [in] */ const char* answered,
        /* [in] */ Integer r)
    {
        return std::string(method) + " " + asked + " " + std::to_string(a) +
               " " + answered + " " + std::to_string(r);
    }

    int                          mId;
    Dice                         mDice;
    const std::vector<std::string>& mServices;
    uint32_t                     mMinDelayUs;
    uint32_t                     mMaxDelayUs;
    int                          mOnly;
    Boolean                      mChurn;
    Boolean                      mRelease;
    AutoPtr<IService>            mPeer[2];
};

//----------------------------------------------------------------------------
// The client half: callers that come and go, and what is said about them.
//----------------------------------------------------------------------------

static int RunClient(
    /* [in] */ uint64_t seed,
    /* [in] */ int durationSec,
    /* [in] */ const std::vector<std::string>& services,
    /* [in] */ uint32_t minThreads,
    /* [in] */ uint32_t maxThreads,
    /* [in] */ uint32_t minDelayUs,
    /* [in] */ uint32_t maxDelayUs,
    /* [in] */ int only,
    /* [in] */ Boolean churn,
    /* [in] */ Boolean release)
{
    ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                  std::string("tcp://127.0.0.1:8085"));
    ComoConfig::AddZeroMQEndpoint(std::string("Service1"),
                                  std::string("tcp://127.0.0.1:8082"));
    ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                  std::string("tcp://127.0.0.1:8088"));

    printf("STRESS-SEED %llu\n", (unsigned long long)seed);
    printf("STRESS-PEERS");
    for (size_t i = 0;  i < services.size();  i++) {
        printf(" %s", services[i].c_str());
    }
    printf("\n");
    fflush(stdout);

    std::mt19937 director((uint32_t)seed);

    struct One
    {
        std::unique_ptr<Caller> caller;
        std::unique_ptr<std::thread> thread;
    };
    std::vector<One> callers;
    uint32_t next = 0;

    auto startOne = [&]() {
        uint64_t s = seed ^ (((uint64_t)next + 1) * 0x9E3779B97F4A7C15ULL);
        One one;
        one.caller.reset(new Caller((int)next, s, services,
                                    minDelayUs, maxDelayUs, only, churn,
                                    release));
        Caller* c = one.caller.get();
        one.thread.reset(new std::thread([c]() { c->Loop(); }));
        next++;
        gCallersStarted++;
        callers.push_back(std::move(one));
    };

    uint32_t threads = minThreads;
    for (uint32_t i = 0;  i < threads;  i++) {
        startOne();
    }

    auto begun = std::chrono::steady_clock::now();
    auto lastReport = begun;
    Long lastCalls = 0;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(
                now - begun).count();
        if (elapsed >= durationSec) {
            break;
        }
        usleep(200 * 1000);

        now = std::chrono::steady_clock::now();
        double sinceReport = std::chrono::duration_cast<
                std::chrono::duration<double>>(now - lastReport).count();

        /**
         * How many callers there are is rolled too: a fixed number of callers
         * asks about one shape of the run and no other, and a channel that is
         * taken up and let go of is what a caller coming and going is.
         */
        if (sinceReport >= 12.0) {
            uint32_t want = minThreads + (director() % (maxThreads - minThreads + 1));
            while (callers.size() < want) {
                startOne();
            }
            while (callers.size() > want) {
                /**
                 * There is no asking a caller to stop and then going on
                 * without it: the thread is joined, and a join that does not
                 * come back is what this run is looking for.
                 */
                callers.back().thread->join();
                callers.pop_back();
                gCallersJoined++;
            }
        }

        if (sinceReport >= 10.0) {
            Long calls = gCalls.load();
            double secs = std::chrono::duration_cast<std::chrono::duration<double>>(
                    now - begun).count();
            printf("STRESS-TICK %.0fs calls=%lld cps=%.0f peers=%lld(%lld gone)"
                   " objects=%lld anomalies=%lld callers=%zu(%lld made/%lld joined)"
                   " rssKB=%lld fd=%lld tasks=%lld\n",
                   secs, (long long)calls,
                   (calls - lastCalls) / sinceReport,
                   (long long)gGets.load(), (long long)gGetFailures.load(),
                   (long long)gObjectCalls.load(), (long long)gAnomalies.load(),
                   callers.size(), (long long)gCallersStarted.load(),
                   (long long)gCallersJoined.load(), (long long)RssKB(),
                   (long long)CountEntriesIn("/proc/self/fd"),
                   (long long)CountEntriesIn("/proc/self/task"));
            fflush(stdout);
            lastReport = now;
            lastCalls = calls;
        }
    }

    gStop.store(true);
    printf("STRESS-STOP waiting for %zu callers\n", callers.size());
    fflush(stdout);
    for (size_t i = 0;  i < callers.size();  i++) {
        callers[i].thread->join();
    }

    printf("STRESS-DONE calls=%lld objects=%lld peers=%lld(%lld gone)"
           " releases=%lld anomalies=%lld rssKB=%lld fd=%lld tasks=%lld\n",
           (long long)gCalls.load(), (long long)gObjectCalls.load(),
           (long long)gGets.load(), (long long)gGetFailures.load(),
           (long long)gReleases.load(), (long long)gAnomalies.load(),
           (long long)RssKB(), (long long)CountEntriesIn("/proc/self/fd"),
           (long long)CountEntriesIn("/proc/self/task"));

    {
        std::lock_guard<std::mutex> lock(gEcMutex);
        for (auto it = gEcCounts.begin();  it != gEcCounts.end();  ++it) {
            printf("STRESS-ECODE method=%llu 0x%08X %lld\n",
                   (unsigned long long)(it->first >> 32),
                   (unsigned)(it->first & 0xFFFFFFFFu),
                   (long long)it->second);
        }
    }
    fflush(stdout);
    return (0 == gAnomalies.load()) ? 0 : 2;
}

//----------------------------------------------------------------------------

static int RunService(
    /* [in] */ int port,
    /* [in] */ const std::string& name,
    /* [in] */ const std::string& alias)
{
    char endpoint[64];
    snprintf(endpoint, sizeof(endpoint), "tcp://127.0.0.1:%d", port);

    ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                  std::string(endpoint));
    ComoConfig::AddZeroMQEndpoint(std::string("Service1"),
                                  std::string("tcp://127.0.0.1:8082"));
    ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                  std::string("tcp://127.0.0.1:8088"));

    AutoPtr<IService> srv;
    ECode ec = CService::New(IID_IService, (IInterface**)&srv);
    if (FAILED(ec) || (nullptr == srv)) {
        printf("rpcStress: CService::New failed, ECode 0x%08X\n", (unsigned)ec);
        return 1;
    }

    AutoPtr<ServiceManager> sm = ServiceManager::GetInstance();
    ec = sm->AddRemoteService(String("localhost"), String("ServiceManager"),
                              String(name.c_str()), srv);
    if (FAILED(ec)) {
        printf("rpcStress: AddRemoteService(%s) failed, ECode 0x%08X\n",
               name.c_str(), (unsigned)ec);
        return 1;
    }

    /**
     * The same service under a second name, so that a name can be taken out
     * from under the callers while the service itself stays up: taking the
     * only name away leaves every caller after it with nothing to ask for,
     * which is a different question from the one about a peer that vanishes.
     */
    if (! alias.empty()) {
        ec = sm->AddRemoteService(String("localhost"), String("ServiceManager"),
                                  String(alias.c_str()), srv);
        if (FAILED(ec)) {
            printf("rpcStress: AddRemoteService(%s) failed, ECode 0x%08X\n",
                   alias.c_str(), (unsigned)ec);
        }
    }

    printf("rpcStress service '%s' on %s\n", name.c_str(), endpoint);
    fflush(stdout);

    CZMQUtils::CzmqProxy(nullptr, endpoint, nullptr);
    return 0;
}

static void Usage(
    /* [in] */ const char* argv0)
{
    printf("rpcStress --mode=service --port=N --name=NAME [--alias=NAME]\n");
    printf("rpcStress --mode=client --seed=S --duration=SEC"
           " --services=a,b,c [--threads=MIN,MAX] [--delay=MINUS,MAXUS]"
           " [--only=N]\n");
    (void)argv0;
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    std::string mode = "client";
    std::string name, alias, services;
    uint64_t seed = 1;
    int duration = 60;
    int port = 18101;
    uint32_t minThreads = 2, maxThreads = 8;
    uint32_t minDelayUs = 0, maxDelayUs = 2000;
    int only = 0;
    Boolean churn = true;
    Boolean release = true;

    for (int i = 1;  i < argc;  i++) {
        std::string a(argv[i]);
        auto value = [&](const char* key) -> std::string {
            return a.substr(strlen(key));
        };
        if (0 == a.find("--mode="))        mode = value("--mode=");
        else if (0 == a.find("--port="))   port = atoi(value("--port=").c_str());
        else if (0 == a.find("--name="))   name = value("--name=");
        else if (0 == a.find("--alias="))  alias = value("--alias=");
        else if (0 == a.find("--seed="))   seed = strtoull(value("--seed=").c_str(), nullptr, 10);
        else if (0 == a.find("--duration=")) duration = atoi(value("--duration=").c_str());
        else if (0 == a.find("--services=")) services = value("--services=");
        else if (0 == a.find("--only="))    only = atoi(value("--only=").c_str());
        else if (0 == a.find("--churn="))   churn = (0 != atoi(value("--churn=").c_str()));
        else if (0 == a.find("--release=")) release = (0 != atoi(value("--release=").c_str()));
        else if (0 == a.find("--threads=")) {
            std::string v = value("--threads=");
            size_t comma = v.find(',');
            if (std::string::npos == comma) {
                minThreads = maxThreads = (uint32_t)atoi(v.c_str());
            }
            else {
                minThreads = (uint32_t)atoi(v.substr(0, comma).c_str());
                maxThreads = (uint32_t)atoi(v.substr(comma + 1).c_str());
            }
        }
        else if (0 == a.find("--delay=")) {
            std::string v = value("--delay=");
            size_t comma = v.find(',');
            minDelayUs = (uint32_t)atoi(v.substr(0, comma).c_str());
            if (std::string::npos != comma) {
                maxDelayUs = (uint32_t)atoi(v.substr(comma + 1).c_str());
            }
            else {
                maxDelayUs = minDelayUs;
            }
        }
        else {
            Usage(argv[0]);
            return 1;
        }
    }

    if (maxThreads < minThreads) {
        maxThreads = minThreads;
    }
    if (maxDelayUs < minDelayUs) {
        maxDelayUs = minDelayUs;
    }

    if ("service" == mode) {
        if (name.empty()) {
            name = "rpcserviceZMQ";
        }
        return RunService(port, name, alias);
    }

    if ("client" != mode) {
        Usage(argv[0]);
        return 1;
    }

    std::vector<std::string> peers;
    std::string left = services.empty() ? std::string("rpcserviceZMQ") : services;
    while (true) {
        size_t comma = left.find(',');
        if (std::string::npos == comma) {
            peers.push_back(left);
            break;
        }
        peers.push_back(left.substr(0, comma));
        left = left.substr(comma + 1);
    }

    return RunClient(seed, duration, peers, minThreads, maxThreads,
                     minDelayUs, maxDelayUs, only, churn, release);
}
