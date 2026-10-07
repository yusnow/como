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

#include "StressRandom.h"
#include "StressConcurrency.h"
#include "StressCorelib.h"
#include "StressReflection.h"
#include "StressRuntime.h"
#include "StressRuntimeUtils.h"

#include <ServiceManager.h>
#include <comoapi.h>
#include <comolog.h>
#include <comoobj.h>
#include <rpcHelpers.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <mutex>
#include <vector>

namespace como {
namespace stress {

//=========================================================================
// What a randomized run is made of
//=========================================================================

namespace {

// What CTestObject and CParcelableTestObject answer with. The remote object
// the service hands out answers with the same thing, which is what lets one
// model describe an object whether it came from this process or the other one.
static const Long       kTestObjectOffset   = 3;
static const Long       kParcelableOffset   = 6;
static const Long       kTestObjectValue    = 12;
static const Long       kParcelableValue    = 23;

static const char* const kComponentName        = "RPCTestUnit";
static const char* const kCoclassTestObject    = "como::test::rpc::CTestObject";
static const char* const kCoclassParcelable    = "como::test::rpc::CParcelableTestObject";
static const char* const kCoclassService       = "como::test::rpc::CService";
static const char* const kInterfaceName        = "ITestInterface";
static const char* const kServiceInterfaceName = "IService";

static const char* const kRichTypeNames[] = { "Zero", "One", "Two", "Three" };

// How many references one slot may be holding on top of the ones the model
// knows about. Enough that several can be outstanding at once and let go of in
// an order of their own, few enough that a run cannot spend itself holding.
static const Integer    kMaxOutstandingRefs = 4;

// How many objects one worker may be holding at once. Slots are a fixed array
// and not a vector on purpose: what is in a slot is an object the runtime owns
// a reference to, and moving one of those around would put the count in the
// hands of whoever wrote the container.
static const Integer    kMaxSlots           = 64;

// How many of the last operations are remembered. Enough to see the shape of
// what led up to a failure, few enough to print.
static const Integer    kHistoryDepth       = 24;

/**
 * The seed the whole run draws from, and the one failure the run keeps whole.
 * These are the two things a run has to leave behind for whoever comes after
 * it: the seed says how to get the same sequence again, and the failure says
 * where in it to look.
 */
static std::mutex       gFailureLock;
static RandomFailure    gFailure;
static Long             gSeed = 0;

/**
 * What every worker draws from. A splitmix generator: small, no shared state,
 * and every worker gets a stream of its own derived from the same seed, so
 * that what each of them does next is decided before it does it even though
 * the order the threads run in is not something anyone decides.
 */
class RandomStream
{
public:
    RandomStream(
        /* [in] */ uint64_t seed,
        /* [in] */ uint64_t workerIndex)
    {
        uint64_t mixed = seed;
        for (int round = 0;  round < 4;  round++) {
            mixed = Mix(mixed + (workerIndex + 1) * 0x9E3779B97F4A7C15ULL + round);
        }
        mState = mixed | 1ULL;
    }

    uint64_t Next()
    {
        return Mix(mState += 0x9E3779B97F4A7C15ULL);
    }

    uint64_t Below(
        /* [in] */ uint64_t n)
    {
        return (0 == n) ? 0 : (Next() % n);
    }

    Integer Between(
        /* [in] */ Integer low,
        /* [in] */ Integer high)
    {
        if (high <= low) {
            return low;
        }
        return low + (Integer)(Next() % (uint64_t)(high - low + 1));
    }

    Boolean Chance(
        /* [in] */ Integer percent)
    {
        return (Next() % 100ULL) < (uint64_t)percent;
    }

    /**
     * One of several operations, by weight. A weight of zero is how an
     * operation that is not legal right now leaves the pool: the run does not
     * ask for something the model says it cannot have, and it says so in the
     * counters when there was nothing it could have instead.
     */
    Integer WeightedPick(
        /* [in] */ const Integer* weights,
        /* [in] */ Integer count)
    {
        uint64_t total = 0;
        for (Integer i = 0;  i < count;  i++) {
            if (weights[i] > 0) {
                total += (uint64_t)weights[i];
            }
        }
        if (0 == total) {
            return -1;
        }

        uint64_t drawn = Next() % total;
        for (Integer i = 0;  i < count;  i++) {
            if (weights[i] <= 0) {
                continue;
            }
            if (drawn < (uint64_t)weights[i]) {
                return i;
            }
            drawn -= (uint64_t)weights[i];
        }
        return count - 1;
    }

private:
    static uint64_t Mix(
        /* [in] */ uint64_t z)
    {
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    uint64_t    mState;
};

//=========================================================================
// The model
//=========================================================================

/**
 * What a slot can be holding. Not five names for one thing: a local object, a
 * parcelable local object, a local service, a proxy to one the server holds,
 * and a parcelable one that came over whole, each of which is let go of in a
 * different way and each of which answers with something of its own.
 */
enum class SlotKind
{
    Empty,
    LocalTest,
    LocalParcelable,
    LocalService,
    RpcTest,
    RpcParcelable
};

struct Slot
{
    Slot()
        : kind(SlotKind::Empty)
        , id(0)
        , outstandingRefs(0)
        , refCount(0)
        , countModelled(false)
        , operations(0)
    {
        label[0] = '\0';
    }

    void Reset(
        /* [in] */ Integer index)
    {
        kind = SlotKind::Empty;
        id = index;
        object = nullptr;
        test = nullptr;
        service = nullptr;
        outstandingRefs = 0;
        refCount = 0;
        countModelled = false;
        operations = 0;
        snprintf(label, sizeof(label), "%c", (char)('@' + 1 + (index % 26)));
    }

    SlotKind                kind;
    Integer                 id;
    char                    label[8];
    AutoPtr<IInterface>     object;
    AutoPtr<ITestInterface> test;
    AutoPtr<IService>       service;
    // What the model believes: how many references this slot took for itself
    // and has not given back, and what the last AddRef or Release said the
    // count was. Both are checked against what actually comes back, which is
    // how a reference count that drifts is found before it is a crash.
    //
    // countModelled is dropped whenever the handles of the slot change -
    // a probe takes one more reference than there was and letting go of an
    // interface gives one back, so the count the model learned has nothing to
    // say about the count after them. The next AddRef starts again, which is
    // why this stays honest without knowing how many references the runtime
    // itself is holding.
    Integer                 outstandingRefs;
    Integer                 refCount;
    Boolean                 countModelled;
    Integer                 operations;
};

/**
 * Everything one worker holds and believes. Each worker has one of these and
 * no other thread ever touches it: what makes these interesting is several
 * threads doing overlapping things to the runtime at once, not several threads
 * fighting over one book.
 */
struct WorkerState
{
    WorkerState(
        /* [in] */ Long seed,
        /* [in] */ Integer workerIndex)
        : rng((uint64_t)seed, (uint64_t)workerIndex)
        , opNumber(0)
        , liveCount(0)
        , maxObjects(kMaxSlots)
        , loadLevel(1)
        , loadLeft(0)
        , stormLeft(0)
    {
        detail[0] = '\0';
        for (Integer i = 0;  i < kMaxSlots;  i++) {
            slots[i].Reset(i);
        }
    }

    RandomStream                rng;
    Slot                        slots[kMaxSlots];
    Long                        opNumber;
    Integer                     liveCount;
    Integer                     maxObjects;
    Integer                     loadLevel;      // 0 low, 1 medium, 2 high
    Integer                     loadLeft;
    Integer                     stormLeft;      // operations left in a churn storm
    char                        detail[192];
    std::vector<std::string>    history;
};

//=========================================================================
// The operations
//=========================================================================

enum class Op
{
    CreateLocalTest,
    CreateLocalParcelable,
    CreateLocalService,
    CreateRpcTest,
    CreateRpcParcelable,
    ProbeInterface,
    AddRef,
    ReleaseRef,
    DropInterface,
    CallTestMethod,
    CallEcho,
    CallRich,
    ReleaseObject,
    BurstRelease,
    RecycleService,
    CorelibOp,
    ReflectionOp,
    NegativeOp,
    ThreadChurn,
    SharedRace,
    RpcSharedProxy,
    RpcThreadChurn,
    ConcurrentCreate,
    ConcurrentProbe,
    ConcurrentReflection,
    RpcConcurrentChurn,
    // The runtime's own toolkit: the string helpers, the allocator that cuts
    // one buffer into pieces, and what it says about the processes it shares
    // the machine with. Nothing here is an object or a channel, which is why
    // it is the last one added and not the first one written.
    RuntimeUtilsOp,
    Count
};

static const Integer kOpCount = (Integer)Op::Count;

static const char* const kOpNames[] = {
    "CREATE_LOCAL_TEST",
    "CREATE_LOCAL_PARCELABLE",
    "CREATE_LOCAL_SERVICE",
    "CREATE_RPC_TEST",
    "CREATE_RPC_PARCELABLE",
    "PROBE_INTERFACE",
    "ADD_REF",
    "RELEASE_REF",
    "DROP_INTERFACE",
    "CALL_TEST_METHOD",
    "CALL_ECHO",
    "CALL_RICH",
    "RELEASE_OBJECT",
    "BURST_RELEASE",
    "RECYCLE_SERVICE",
    "CORELIB_OP",
    "REFLECTION_OP",
    "NEGATIVE_OP",
    "THREAD_CHURN",
    "SHARED_RACE",
    "RPC_SHARED_PROXY",
    "RPC_THREAD_CHURN",
    "CONCURRENT_CREATE",
    "CONCURRENT_PROBE",
    "CONCURRENT_REFLECTION",
    "RPC_CONCURRENT_CHURN",
    "RUNTIME_UTILS_OP"
};

/**
 * How often each operation is asked for, at each intensity. What changes
 * between them is not which operations exist - the same twenty-two are legal
 * at every intensity - but how much of the run each one gets: a quiet run has
 * few objects and calls them rarely, and a hard one has many objects, both
 * channels going at once, and the churn that goes with them.
 */
static const Integer kOpWeights[3][kOpCount] = {
    // Low
    {
        6, 2, 3, 2, 1,  4, 3, 3, 2,  8, 8, 3,  6, 1, 1,  4, 2, 2,  0, 1, 0, 0,
        0, 1, 0, 0, 2
    },
    // Medium
    {
        8, 3, 4, 4, 2,  5, 4, 4, 3, 10,10, 4,  7, 2, 2,  5, 3, 3,  1, 2, 1, 1,
        1, 1, 1, 1, 3
    },
    // High
    {
       10, 4, 5, 6, 3,  6, 5, 5, 4, 12,12, 6,  8, 3, 4,  6, 4, 4,  2, 3, 2, 2,
        2, 2, 2, 3, 4
    }
};

/**
 * One name and one weight for every operation, said to the compiler rather
 * than left to whoever adds the next one: a table that is a row short does not
 * say so, it hands out the arithmetic of somebody else's operation.
 */
static_assert(sizeof(kOpNames) / sizeof(kOpNames[0]) == static_cast<size_t>(Op::Count),
              "one name per operation");
static_assert(sizeof(kOpWeights) / sizeof(kOpWeights[0]) == 3,
              "one row of weights per intensity");
static_assert(sizeof(kOpWeights[0]) / sizeof(kOpWeights[0][0]) == static_cast<size_t>(Op::Count),
              "one weight per operation in each row");

const char* OpName(
    /* [in] */ Op op)
{
    Integer index = (Integer)op;
    if ((index < 0) || (index >= kOpCount)) {
        return "?";
    }
    return kOpNames[index];
}

//=========================================================================
// Small helpers
//=========================================================================

void Detail(
    /* [in] */ WorkerState& state,
    /* [in] */ const char* format,
    /* [in] */ ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(state.detail, sizeof(state.detail), format, args);
    va_end(args);
}

void Remember(
    /* [in] */ WorkerState& state,
    /* [in] */ Op op,
    /* [in] */ Boolean executed)
{
    char line[256];
    snprintf(line, sizeof(line), "%lld %s %s %s", state.opNumber, OpName(op),
             executed ? "" : "(not legal now)", state.detail);

    state.history.push_back(std::string(line));
    if ((Integer)state.history.size() > kHistoryDepth) {
        state.history.erase(state.history.begin());
    }
    state.detail[0] = '\0';
}

Channel ChannelOfSlot(
    /* [in] */ const Slot& slot)
{
    switch (slot.kind) {
        case SlotKind::RpcTest:
        case SlotKind::RpcParcelable:
            return Channel::Rpc;
        default:
            return Channel::Local;
    }
}

IInterface* HandleOf(
    /* [in] */ Slot& slot)
{
    if (nullptr != slot.test) {
        return slot.test;
    }
    if (nullptr != slot.service) {
        return slot.service;
    }
    return slot.object;
}

Boolean SlotIsBusy(
    /* [in] */ const Slot& slot)
{
    return SlotKind::Empty != slot.kind;
}

/**
 * Whether a slot can be probed right now: it has an object, it is not already
 * holding a typed interface, and it owes no references. That last one is what
 * keeps the reference count model honest - taking hold of an interface moves
 * the count, so it is not done while the model is counting.
 */
Boolean SlotCanBeProbed(
    /* [in] */ const Slot& slot)
{
    if (nullptr == slot.object) {
        return false;
    }
    return ((nullptr == slot.test) && (nullptr == slot.service) &&
            (0 == slot.outstandingRefs));
}

/**
 * Whether a typed interface can be let go of without letting go of references
 * the model is still counting.
 */
Boolean SlotCanDropInterface(
    /* [in] */ const Slot& slot)
{
    return SlotIsBusy(slot) && ((nullptr != slot.test) || (nullptr != slot.service)) &&
            (nullptr != slot.object) && (0 == slot.outstandingRefs);
}

Boolean SlotHasHandle(
    /* [in] */ const Slot& slot)
{
    return SlotIsBusy(slot) && (nullptr != HandleOf(const_cast<Slot&>(slot)));
}

Boolean SlotCanBeReleased(
    /* [in] */ const Slot& slot)
{
    return SlotIsBusy(slot) && (0 == slot.outstandingRefs);
}

Boolean SlotCanBeCalled(
    /* [in] */ const Slot& slot)
{
    if (!SlotIsBusy(slot)) {
        return false;
    }
    return (nullptr != slot.test) || (nullptr != slot.service);
}

template<typename Pred>
Slot* PickSlot(
    /* [in] */ WorkerState& state,
    /* [in] */ Pred pred)
{
    Integer candidates[kMaxSlots];
    Integer found = 0;

    for (Integer i = 0;  i < state.maxObjects;  i++) {
        if (pred(state.slots[i])) {
            candidates[found++] = i;
        }
    }
    if (0 == found) {
        return nullptr;
    }
    return &state.slots[candidates[state.rng.Below((uint64_t)found)]];
}

void CountSlots(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Long peak = ctx.stats->peakLiveObjects.load();
    while (state.liveCount > peak) {
        if (ctx.stats->peakLiveObjects.compare_exchange_weak(peak, state.liveCount)) {
            break;
        }
    }
}

/**
 * An argument that could have come from an application: a value that means
 * something at the edge of what is being asked for now and then, and an
 * ordinary one the rest of the time. Nothing here is chosen so large that the
 * answer overflows, because an overflowing answer is a property of this test
 * and not of the runtime.
 */
Integer RandomArgument(
    /* [in] */ RandomStream& rng)
{
    static const Integer kInteresting[] = {
        0, 1, -1, 2, -2, 7, -7, 9973, -9973, 1000000, -1000000
    };

    if (0 == rng.Below(4)) {
        return kInteresting[rng.Below(sizeof(kInteresting) / sizeof(kInteresting[0]))];
    }
    return rng.Between(-1000000, 1000000);
}

String RandomText(
    /* [in] */ RandomStream& rng)
{
    switch (rng.Below(6)) {
        case 0:
            return String("");

        case 1: {
            static const char* const kWords[] = {
                "como", "stress", "a", "random", "long-enough-to-matter"
            };
            return String(kWords[rng.Below(sizeof(kWords) / sizeof(kWords[0]))]);
        }

        case 2: {
            Integer repeats = rng.Between(1, 32);
            std::string text((size_t)repeats, (char)('a' + rng.Below(26)));
            return String(text.c_str());
        }

        case 3:
            return String::Format("como-stress-%d", (int)rng.Between(0, 99999));

        case 4: {
            Integer size = rng.Between(1, 128);
            std::string text((size_t)size, 'x');
            return String(text.c_str());
        }

        default: {
            Integer size = rng.Between(0, 64);
            std::string text;
            for (Integer i = 0;  i < size;  i++) {
                text += (char)('a' + rng.Below(26));
            }
            return String(text.c_str());
        }
    }
}

Array<Integer> RandomIntegers(
    /* [in] */ RandomStream& rng)
{
    // Empty sometimes, one element sometimes, and now and then enough that the
    // caller has to allocate: an array that is always the same size never asks
    // about the size that is not.
    Array<Integer> values(rng.Between(0, 9));
    for (Long i = 0;  i < values.GetLength();  i++) {
        values[i] = RandomArgument(rng);
    }
    return values;
}

Array<String> RandomTexts(
    /* [in] */ RandomStream& rng)
{
    Array<String> texts(rng.Between(0, 5));
    for (Long i = 0;  i < texts.GetLength();  i++) {
        texts[i] = RandomText(rng);
    }
    return texts;
}

void ReportReferenceError(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ Slot& slot,
    /* [in] */ const char* method,
    /* [in] */ Integer expected,
    /* [in] */ Integer actual)
{
    ctx.stats->referenceErrors.fetch_add(1);

    char expectedText[64];
    char actualText[64];
    snprintf(expectedText, sizeof(expectedText), "%d", (int)expected);
    snprintf(actualText, sizeof(actualText), "%d", (int)actual);
    Fail(ctx, ChannelOfSlot(slot), "Random.RefCount", kComponentName,
         (nullptr != slot.service) ? kServiceInterfaceName : kInterfaceName,
         method, slot.label, expectedText, actualText);
}

/**
 * Let go of everything a slot holds, the way that kind of object asks to be
 * let go of, and say when that was refused: an object that cannot be released
 * is an object the runtime is keeping.
 */
void ReleaseSlot(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ Slot& slot)
{
    const char* scenario = "Random.Release";

    if (SlotKind::RpcTest == slot.kind) {
        // What the server is holding for this object goes away with the proxy,
        // so the run says the same number for both: a stub left behind is not
        // something this process can count for itself.
        NoteProxyGone(*ctx.stats);

        IInterface* target = (nullptr != slot.test) ? (IInterface*)slot.test
                                                    : (IInterface*)slot.object;
        if ((nullptr != ctx.service) && (nullptr != target)) {
            ECode ec = jing::RpcHelpers::ReleaseRemoteObject(ctx.service, target);
            VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName,
                            kInterfaceName, "RpcHelpers::ReleaseRemoteObject",
                            slot.label, ec, NOERROR == ec, "the object let go of");

            ec = jing::RpcHelpers::ReleaseImportObject(ctx.service, target);
            VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName,
                            kInterfaceName, "RpcHelpers::ReleaseImportObject",
                            slot.label, ec, NOERROR == ec, "the registration undone");
        }

        slot.test = nullptr;
        slot.object = nullptr;
        slot.kind = SlotKind::Empty;
        ctx.stats->rpcObjectRelease.fetch_add(1);
        state.liveCount--;
        return;
    }

    if (SlotKind::RpcParcelable == slot.kind) {
        slot.test = nullptr;
        slot.object = nullptr;
        slot.kind = SlotKind::Empty;
        ctx.stats->rpcObjectRelease.fetch_add(1);
        ctx.stats->rpcParcelableRelease.fetch_add(1);
        state.liveCount--;
        return;
    }

    slot.service = nullptr;
    slot.test = nullptr;
    slot.object = nullptr;
    slot.kind = SlotKind::Empty;
    ctx.stats->componentRelease.fetch_add(1);
    state.liveCount--;
}

//=========================================================================
// One operation each
//=========================================================================

/**
 * Make an object of this process. Which coclass it is decides what can be
 * done with it afterwards - one answers through ITestInterface, the parcelable
 * one is worth two values and not one, and the service one is what the echoing
 * methods are answered by locally.
 */
Boolean OpCreateLocal(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ Op op)
{
    if (nullptr == ctx.metaComponent) {
        return false;
    }
    if (state.liveCount >= state.maxObjects) {
        return false;
    }

    Slot* slot = PickSlot(state, [](const Slot& s) { return SlotKind::Empty == s.kind; });
    if (nullptr == slot) {
        return false;
    }

    const char* coclassName;
    SlotKind kind;
    InterfaceID iid;

    switch (op) {
        case Op::CreateLocalParcelable:
            coclassName = kCoclassParcelable;
            kind = SlotKind::LocalParcelable;
            iid = IID_ITestInterface;
            break;

        case Op::CreateLocalService:
            coclassName = kCoclassService;
            kind = SlotKind::LocalService;
            iid = IID_IService;
            break;

        default:
            coclassName = kCoclassTestObject;
            kind = SlotKind::LocalTest;
            iid = IID_ITestInterface;
            break;
    }

    Detail(state, "coclass=%s", coclassName);

    const char* scenario = "Random.Create";

    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(coclassName), klass);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", coclassName, ec, nullptr != klass);
    if (nullptr == klass) {
        return true;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(iid, &object);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", coclassName, ec, nullptr != object);
    if (nullptr == object) {
        return true;
    }

    slot->object = object;
    slot->kind = kind;
    slot->outstandingRefs = 0;
    slot->refCount = 0;
    slot->countModelled = false;
    slot->operations = 0;
    state.liveCount++;
    CountSlots(ctx, state);
    ctx.stats->componentCreate.fetch_add(1);
    return true;
}

/**
 * Ask the service for one of its own objects: a proxy to one the server is
 * holding, or a parcelable one that comes over whole. What they differ in is
 * how they have to be let go of, which is the interesting part - one of them
 * is only off the books when it is unregistered.
 */
Boolean OpCreateRpc(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ Op op)
{
    if (nullptr == ctx.service) {
        return false;
    }
    if (state.liveCount >= state.maxObjects) {
        return false;
    }

    Slot* slot = PickSlot(state, [](const Slot& s) { return SlotKind::Empty == s.kind; });
    if (nullptr == slot) {
        return false;
    }

    Boolean parcelable = (Op::CreateRpcParcelable == op);
    AutoPtr<ITestInterface> remote;
    ECode ec = parcelable ? ctx.service->TestMethod5(remote)
                          : ctx.service->TestMethod4(remote);

    Detail(state, "%s", parcelable ? "TestMethod5 (parcelable)" : "TestMethod4 (proxy)");

    VerifyOk(ctx, Channel::Rpc, "Random.RpcCreate", kComponentName,
             kServiceInterfaceName, parcelable ? "TestMethod5" : "TestMethod4",
             "none", ec, nullptr != remote);
    if (nullptr == remote) {
        return true;
    }

    slot->kind = parcelable ? SlotKind::RpcParcelable : SlotKind::RpcTest;
    slot->object = ITestInterface::Probe(remote);
    slot->test = remote;
    slot->outstandingRefs = 0;
    slot->refCount = 0;
    slot->countModelled = false;
    slot->operations = 0;
    state.liveCount++;
    CountSlots(ctx, state);
    ctx.stats->rpcObjectCreate.fetch_add(1);
    if (parcelable) {
        ctx.stats->rpcParcelableCreate.fetch_add(1);
    }
    else {
        NoteProxyMade(*ctx.stats);
    }
    return true;
}

/**
 * Take hold of an interface on an object that is already there. Re-probing an
 * object whose interface was let go of is the interesting case: a base
 * reference is still held at that point, so an object that answers "no
 * interface" has already gone away while somebody was still holding it.
 */
Boolean OpProbeInterface(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, SlotCanBeProbed);
    if (nullptr == slot) {
        return false;
    }

    const char* scenario = "Random.Probe";
    Channel channel = ChannelOfSlot(*slot);
    Boolean reProbe = slot->operations > 0;

    Detail(state, "slot=%s kind=%d re-probe=%s",
           slot->label, (int)slot->kind, reProbe ? "yes" : "no");

    if (SlotKind::LocalService == slot->kind) {
        AutoPtr<IService> service = IService::Probe(slot->object);
        VerifyOk(ctx, channel, scenario, kComponentName, kServiceInterfaceName,
                 "Probe", slot->label, NOERROR, nullptr != service);
        if (nullptr == service) {
            return true;
        }
        slot->service = service;
        slot->operations++;
        slot->countModelled = false;
        return true;
    }

    AutoPtr<ITestInterface> test = ITestInterface::Probe(slot->object);
    VerifyOk(ctx, channel, scenario, kComponentName, kInterfaceName, "Probe",
             slot->label, NOERROR, nullptr != test);
    if (nullptr == test) {
        return true;
    }

    slot->test = test;
    slot->operations++;
    slot->countModelled = false;
    return true;
}

Boolean OpAddRef(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, [](const Slot& s) {
            return SlotHasHandle(s) && (s.outstandingRefs < kMaxOutstandingRefs);
    });
    if (nullptr == slot) {
        return false;
    }

    IInterface* target = HandleOf(*slot);
    if (nullptr == target) {
        return false;
    }

    Integer held = target->AddRef();
    Detail(state, "slot=%s count->%d", slot->label, (int)held);

    if (slot->countModelled && (held != (slot->refCount + 1))) {
        ReportReferenceError(ctx, state, *slot, "AddRef", slot->refCount + 1, held);
    }
    slot->refCount = held;
    slot->countModelled = true;
    slot->outstandingRefs++;
    slot->operations++;
    return true;
}

Boolean OpReleaseRef(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, [](const Slot& s) {
            return SlotHasHandle(s) && (s.outstandingRefs > 0);
    });
    if (nullptr == slot) {
        return false;
    }

    IInterface* target = HandleOf(*slot);
    if (nullptr == target) {
        return false;
    }

    Integer expected = slot->refCount - 1;
    Integer left = target->Release();
    Detail(state, "slot=%s count->%d", slot->label, (int)left);

    if (left != expected) {
        ReportReferenceError(ctx, state, *slot, "Release", expected, left);
    }
    slot->refCount = left;
    slot->outstandingRefs--;
    slot->operations++;
    return true;
}

/**
 * Let go of the typed interface and keep the object. Nothing is thereby lost
 * that a real program would not do: what follows is either a probe that brings
 * the interface back or a call through the base reference, and an object that
 * has gone away by then is a lifecycle error and not an unlucky guess.
 */
Boolean OpDropInterface(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, SlotCanDropInterface);
    if (nullptr == slot) {
        return false;
    }

    Detail(state, "slot=%s", slot->label);

    slot->test = nullptr;
    slot->service = nullptr;
    slot->operations++;
    slot->countModelled = false;

    // The base reference is still held, so this object has no business being
    // gone. Asking it what it is answers that - and an answer of "nothing
    // there" is a state of the runtime that is wrong rather than a call that
    // failed, which is what the run counts it as.
    AutoPtr<IObject> identity = IObject::Probe(slot->object);
    Boolean stillThere = (nullptr != identity);
    if (!stillThere) {
        ctx.stats->stateErrors.fetch_add(1);
    }
    VerifyCondition(ctx, ChannelOfSlot(*slot), "Random.Lifecycle", kComponentName,
                    "IObject", "Probe", slot->label, NOERROR, stillThere,
                    "the object still there after its interface was let go of");
    return true;
}

/**
 * A call through a local or a remote ITestInterface, whichever the slot holds.
 * The answer depends on which coclass is behind it, and that is known here
 * before it is asked: a wrong answer is a wrong answer for a known input.
 */
Boolean OpCallTestMethod(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, [](const Slot& s) {
            return SlotCanBeCalled(s) && (nullptr != s.test);
    });
    if (nullptr == slot) {
        return false;
    }

    Long offset;
    Long value;
    Boolean askValue;
    switch (slot->kind) {
        case SlotKind::LocalParcelable:
            // Its value is whatever has been read into it, and nothing has
            // been: only the one that came over a parcel has been filled in on
            // the way. Asking would be asking for a value nobody has written.
            offset = kParcelableOffset;
            value = 0;
            askValue = false;
            break;

        case SlotKind::RpcParcelable:
            offset = kParcelableOffset;
            value = kParcelableValue;
            askValue = true;
            break;

        default:
            offset = kTestObjectOffset;
            value = kTestObjectValue;
            askValue = true;
            break;
    }

    Channel channel = ChannelOfSlot(*slot);
    Integer argument = RandomArgument(state.rng);
    Detail(state, "slot=%s arg=%d", slot->label, (int)argument);

    Integer result = 0;
    ECode ec = slot->test->TestMethod1(argument, result);
    VerifyInteger(ctx, channel, "Random.Call", kComponentName, kInterfaceName,
                  "TestMethod1", DescribeInteger("arg1", argument), ec,
                  argument + offset, result);

    if (askValue && state.rng.Chance(50)) {
        Integer got = 0;
        ec = slot->test->GetValue(got);
        VerifyInteger(ctx, channel, "Random.Call", kComponentName, kInterfaceName,
                      "GetValue", "-", ec, value, got);
    }

    slot->operations++;
    return true;
}

/**
 * Those two calls that need more than a scalar: an array that comes back the
 * other way round, an enumeration that comes back as its ordinal and its name,
 * and a list of strings that comes back as its length and its last entry.
 * Every one of them makes both ends allocate a buffer, which is where a
 * channel that leaks is seen and nowhere else.
 */
void RandomRichCall(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ RandomStream& rng,
    /* [in] */ IService* service,
    /* [in] */ Channel channel)
{
    const char* scenario = "Random.RichTypes";

    if (rng.Chance(70)) {
        Array<Integer> input = RandomIntegers(rng);
        Array<Integer> output(input.GetLength());
        ECode ec = service->TestMethod6(input, &output);

        Long size = input.GetLength();
        Boolean reversed = (output.GetLength() == size);
        for (Long i = 0;  reversed && (i < size);  i++) {
            if (output[i] != input[size - i - 1]) {
                reversed = false;
            }
        }
        VerifyCondition(ctx, channel, scenario, kComponentName,
                        kServiceInterfaceName, "TestMethod6",
                        DescribeInteger("elements", size), ec, reversed,
                        "the array back the other way round");
    }

    if (rng.Chance(70)) {
        Integer ordinal = rng.Between(0, 3);
        Integer result = -1;
        String name;
        ECode ec = service->TestMethod7((StressEnum)ordinal, result, name);
        Boolean answered = (result == ordinal) && (nullptr != name.string()) &&
                (0 == strcmp(kRichTypeNames[ordinal], name.string()));
        VerifyCondition(ctx, channel, scenario, kComponentName,
                        kServiceInterfaceName, "TestMethod7",
                        DescribeInteger("ordinal", ordinal), ec, answered,
                        "the ordinal and the name of the value");
    }

    if (rng.Chance(70)) {
        Array<String> texts = RandomTexts(rng);
        Integer count = 0;
        String last;
        ECode ec = service->TestMethod9(texts, count, last);

        Long size = texts.GetLength();
        Boolean answeredTexts = (count == (Integer)size) &&
                (nullptr != last.string()) &&
                ((0 == size) || (0 == strcmp(texts[size - 1].string(), last.string())));
        VerifyCondition(ctx, channel, scenario, kComponentName,
                        kServiceInterfaceName, "TestMethod9",
                        DescribeInteger("strings", size), ec, answeredTexts,
                        "the number of strings and the last one");
    }
}

/**
 * The same API, called here or called there, decided by the draw and not by
 * which line of a scenario it is written on. That the two answers have to
 * agree is what makes it worth doing: a value that survives one path and not
 * the other is not a value the runtime can be trusted with.
 */
Boolean OpCallEcho(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, [](const Slot& s) {
            return (SlotKind::LocalService == s.kind) && (nullptr != s.service);
    });

    Boolean haveRpc = (nullptr != ctx.service);
    if ((nullptr == slot) && !haveRpc) {
        return false;
    }

    // Only one of them available: take it. Both: ask the draw.
    Boolean goRpc = haveRpc && ((nullptr == slot) || state.rng.Chance(50));

    Integer argument = RandomArgument(state.rng);

    if (goRpc) {
        Detail(state, "channel=rpc arg=%d", (int)argument);

        Integer result = 0;
        ECode ec = ctx.service->TestMethod1(argument, result);
        VerifyInteger(ctx, Channel::Rpc, "Random.Echo", kComponentName,
                      kServiceInterfaceName, "TestMethod1",
                      DescribeInteger("arg1", argument), ec, argument, result);

        if (state.rng.Chance(30)) {
            String text = RandomText(state.rng);
            Integer echoed = 0;
            String back;
            ec = ctx.service->TestMethod3(argument, text, echoed, back);
            Boolean same = (echoed == argument) && (nullptr != back.string()) &&
                    (0 == strcmp(text.string(), back.string()));
            VerifyCondition(ctx, Channel::Rpc, "Random.Echo", kComponentName,
                            kServiceInterfaceName, "TestMethod3",
                            DescribeInteger("arg1", argument), ec, same,
                            "the number and the text back unchanged");
        }
        return true;
    }

    Detail(state, "channel=local slot=%s arg=%d", slot->label, (int)argument);

    Integer result = 0;
    ECode ec = slot->service->TestMethod1(argument, result);
    VerifyInteger(ctx, Channel::Local, "Random.Echo", kComponentName,
                  kServiceInterfaceName, "TestMethod1",
                  DescribeInteger("arg1", argument), ec, argument, result);

    if (state.rng.Chance(30)) {
        String text = RandomText(state.rng);
        Integer echoed = 0;
        String back;
        ec = slot->service->TestMethod3(argument, text, echoed, back);
        Boolean same = (echoed == argument) && (nullptr != back.string()) &&
                (0 == strcmp(text.string(), back.string()));
        VerifyCondition(ctx, Channel::Local, "Random.Echo", kComponentName,
                        kServiceInterfaceName, "TestMethod3",
                        DescribeInteger("arg1", argument), ec, same,
                        "the number and the text back unchanged");
    }

    slot->operations++;
    return true;
}

Boolean OpCallRich(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Boolean haveRpc = (nullptr != ctx.service);
    Slot* slot = PickSlot(state, [](const Slot& s) {
            return (SlotKind::LocalService == s.kind) && (nullptr != s.service);
    });
    if ((nullptr == slot) && !haveRpc) {
        return false;
    }

    Boolean goRpc = haveRpc && ((nullptr == slot) || state.rng.Chance(50));
    Detail(state, "channel=%s", goRpc ? "rpc" : "local");

    RandomRichCall(ctx, state, state.rng,
                   goRpc ? ctx.service : slot->service,
                   goRpc ? Channel::Rpc : Channel::Local);

    if (!goRpc && (nullptr != slot)) {
        slot->operations++;
    }
    return true;
}

Boolean OpReleaseObject(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Slot* slot = PickSlot(state, SlotCanBeReleased);
    if (nullptr == slot) {
        return false;
    }

    Detail(state, "slot=%s after %d operations", slot->label, (int)slot->operations);
    ReleaseSlot(ctx, state, *slot);
    return true;
}

/**
 * The churn of a real application: several objects made in a row and let go of
 * in a row, or made faster than they are let go of, neither of which a
 * round-robin of scenarios ever produces. The number of them at once is
 * bounded by how many slots there are, which is what keeps this from being a
 * test of whether refusing the allocator is handled.
 */
Boolean OpBurstRelease(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    if (state.liveCount <= 0) {
        return false;
    }

    Integer howMany = state.rng.Between(1, state.liveCount);
    Detail(state, "letting go of %d of %d objects", (int)howMany, (int)state.liveCount);

    for (Integer i = 0;  i < howMany;  i++) {
        Slot* slot = PickSlot(state, [](const Slot& s) { return SlotIsBusy(s); });
        if (nullptr == slot) {
            break;
        }
        // References it took for itself go first, one at a time and each of
        // them checked, because letting go of an object with references still
        // outstanding is its own answer and not this operation's question.
        while (slot->outstandingRefs > 0) {
            OpReleaseRef(ctx, state);
        }
        ReleaseSlot(ctx, state, *slot);
    }

    ctx.stats->bursts.fetch_add(1);
    return true;
}

/**
 * Ask for the service again and let go of the proxy that was being called
 * through. Every object this worker got from the old proxy goes first: what a
 * proxy does after it has been unregistered is not what this operation asks
 * about, and asking two things at once is how a run becomes unreadable.
 */
Boolean OpRecycleService(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    if (nullptr == ctx.service) {
        return false;
    }

    while (true) {
        Slot* slot = PickSlot(state, [](const Slot& s) {
                return (SlotKind::RpcTest == s.kind) || (SlotKind::RpcParcelable == s.kind);
        });
        if (nullptr == slot) {
            break;
        }
        while (slot->outstandingRefs > 0) {
            OpReleaseRef(ctx, state);
        }
        ReleaseSlot(ctx, state, *slot);
    }

    Detail(state, "asking the service manager again");

    std::string aimedAt = ServiceNameFor(*ctx.config, ctx.iterations + ctx.index);

    AutoPtr<IInterface> intfService;
    ECode ec = jing::ServiceManager::GetInstance()->GetRemoteService(
            String("ServiceManager"), String(aimedAt.c_str()),
            intfService);

    AutoPtr<IService> service;
    if (SUCCEEDED(ec) && (nullptr != intfService)) {
        service = IService::Probe(intfService);
    }
    VerifyOk(ctx, Channel::Rpc, "Random.Recycle", "ServiceManager",
             kServiceInterfaceName, "GetRemoteService", aimedAt,
             ec, nullptr != service);
    if (nullptr == service) {
        return true;
    }

    // The new one first, the old one only then: replacing it before releasing
    // would leave the old registration behind if the release refused, and that
    // is precisely the sort of thing a run like this exists to notice.
    ec = jing::RpcHelpers::ReleaseImportObject(ctx.service, ctx.service);
    VerifyCondition(ctx, Channel::Rpc, "Random.Recycle", kComponentName,
                    "RpcHelpers", "ReleaseImportObject", "the proxy it had", ec,
                    NOERROR == ec, "the registration undone");
    NoteConnectionGone(*ctx.stats);

    ctx.service = service;
    NoteConnectionMade(*ctx.stats);
    ctx.stats->rpcServiceRecycle.fetch_add(1);
    return true;
}

/**
 * What is already written and already known to be right, asked for at random
 * moments instead of in turn: the collections, the metadata, what the runtime
 * has to refuse, threads that come and go, and two objects that several
 * workers hold at once. The sequence is new even though the calls are not.
 */
Boolean OpReuseScenario(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ Op op)
{
    switch (op) {
        case Op::RuntimeUtilsOp: {
            Detail(state, "the runtime's own helpers");
            RandomRuntimeUtils(ctx, (Long)state.rng.Next());
            return true;
        }

        case Op::CorelibOp: {
            if (!ctx.corelibReady) {
                return false;
            }
            static void (*const kScenarios[])(WorkerContext&) = {
                CorelibCollections, CorelibConcurrent, CorelibNumbers,
                CorelibTextTime, CorelibOrderedCollections
            };
            Integer which = (Integer)state.rng.Below(
                    sizeof(kScenarios) / sizeof(kScenarios[0]));
            Detail(state, "corelib scenario %d", (int)which);
            kScenarios[which](ctx);
            return true;
        }

        case Op::ReflectionOp: {
            if (!ctx.reflectionReady) {
                return false;
            }
            /**
             * The metadata, calling through it, and everything it says about
             * the pieces of a call. The two walks that go outside this
             * component are drawn less often: they are the expensive ones, and
             * a run drawn at random still has to spend most of its time on the
             * runtime and not on walking libcore.
             */
            Integer draw = (Integer)state.rng.Below(100);
            if (draw < 20) {
                Detail(state, "metadata");
                ReflectionMetadata(ctx);
            }
            else if (draw < 40) {
                Detail(state, "invoke");
                ReflectionInvoke(ctx);
            }
            else if (draw < 58) {
                Detail(state, "the parameters of a method");
                ReflectionParameters(ctx);
            }
            else if (draw < 72) {
                Detail(state, "the interfaces of a coclass");
                ReflectionInterfaces(ctx);
            }
            else if (draw < 84) {
                Detail(state, "the enumerations and the constants");
                ReflectionEnumerationsAndConstants(ctx);
            }
            else if (draw < 96) {
                Detail(state, "a call with every kind of argument");
                ReflectionTypeMatrix(ctx);
            }
            else {
                Detail(state, "a coclass of libcore nobody has asked about");
                ReflectionBigComponent(ctx);
            }
            return true;
        }

        case Op::NegativeOp: {
            if (!ctx.localReady || !ctx.config->enableRuntimeApi) {
                return false;
            }
            Detail(state, "what the runtime has to refuse");
            NegativePaths(ctx);
            return true;
        }

        case Op::ThreadChurn: {
            if (!ctx.localReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "threads that come and go");
            ThreadLifecycle(ctx);
            return true;
        }

        case Op::SharedRace: {
            if (!ctx.localReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "one object, all workers");
            SharedObjectRace(ctx);
            return true;
        }

        case Op::RpcSharedProxy: {
            if (!ctx.rpcReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "one proxy, all workers");
            RpcSharedProxy(ctx);
            return true;
        }

        case Op::RpcThreadChurn: {
            if (!ctx.rpcReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "threads that talk to the service and go");
            RpcThreadChurn(ctx);
            return true;
        }

        case Op::ConcurrentCreate: {
            if (!ctx.localReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "a burst of threads making objects of one coclass");
            ConcurrentCreateDestroy(ctx);
            return true;
        }

        case Op::ConcurrentProbe: {
            if (!ctx.localReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "a burst of threads taking and giving back references");
            ConcurrentProbeRelease(ctx);
            return true;
        }

        case Op::ConcurrentReflection: {
            if (!ctx.reflectionReady || !ctx.config->enableConcurrency) {
                return false;
            }
            if (state.rng.Chance(50)) {
                Detail(state, "a burst of threads invoking one method of the metadata");
                ConcurrentReflectionInvoke(ctx);
            }
            else {
                Detail(state, "a burst of threads asking for a coclass nobody has asked about");
                ReflectionConcurrentBuild(ctx);
            }
            return true;
        }

        case Op::RpcConcurrentChurn: {
            if (!ctx.rpcReady || !ctx.config->enableConcurrency) {
                return false;
            }
            Detail(state, "a burst of threads each taking a connection and giving it back");
            RpcConcurrentChurn(ctx);
            return true;
        }

        default:
            return false;
    }
}

//=========================================================================
// Choosing
//=========================================================================

/**
 * What is legal right now. An operation whose turn cannot come yet is taken
 * out of the draw rather than tried and forgiven: this is a test of what the
 * runtime does with legal calls in an order nobody arranged, and not a hunt
 * for ways to misuse it.
 */
void ComputeWeights(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [out] */ Integer* weights)
{
    const StressConfig* config = ctx.config;
    Integer intensity = 1;
    if ((nullptr != config) &&
            ((Integer)Intensity::Low <= config->randomIntensity) &&
            (config->randomIntensity <= (Integer)Intensity::High)) {
        intensity = config->randomIntensity;
    }

    Boolean haveSlots = state.liveCount < state.maxObjects;

    for (Integer i = 0;  i < kOpCount;  i++) {
        weights[i] = kOpWeights[intensity][i];
    }

    /**
     * How much of the run is asked to happen from several threads at once.
     * Level 1 is what a run has always been, and every level above it doubles
     * the share of the operations that contend: at level 4 a burst is drawn
     * eight times as often, which is a run whose threads are falling over each
     * other rather than one that merely has several. Level 0 takes them out of
     * the draw altogether, which is the run to compare against when one of them
     * is what failed.
     */
    {
        static const Integer kConcurrencyOps[] = {
            (Integer)Op::ThreadChurn,
            (Integer)Op::SharedRace,
            (Integer)Op::RpcSharedProxy,
            (Integer)Op::RpcThreadChurn,
            (Integer)Op::ConcurrentCreate,
            (Integer)Op::ConcurrentProbe,
            (Integer)Op::ConcurrentReflection,
            (Integer)Op::RpcConcurrentChurn
        };
        Integer level = (nullptr != config) ? config->concurrencyLevel : 1;
        Integer factor = (level > 1) ? (1 << (level - 1)) : 1;
        for (size_t i = 0;  i < sizeof(kConcurrencyOps) / sizeof(kConcurrencyOps[0]);  i++) {
            weights[kConcurrencyOps[i]] = (level <= 0) ? 0 : (weights[kConcurrencyOps[i]] * factor);
        }
    }

    if (!ctx.localReady || !haveSlots) {
        weights[(Integer)Op::CreateLocalTest] = 0;
        weights[(Integer)Op::CreateLocalParcelable] = 0;
        weights[(Integer)Op::CreateLocalService] = 0;
    }
    if (nullptr == ctx.service || !haveSlots) {
        weights[(Integer)Op::CreateRpcTest] = 0;
        weights[(Integer)Op::CreateRpcParcelable] = 0;
    }
    if (nullptr == PickSlot(state, SlotCanBeProbed)) {
        weights[(Integer)Op::ProbeInterface] = 0;
    }
    if (nullptr == PickSlot(state, [](const Slot& s) {
            return SlotHasHandle(s) && (s.outstandingRefs < kMaxOutstandingRefs); })) {
        weights[(Integer)Op::AddRef] = 0;
    }
    if (nullptr == PickSlot(state, [](const Slot& s) {
            return SlotHasHandle(s) && (s.outstandingRefs > 0); })) {
        weights[(Integer)Op::ReleaseRef] = 0;
    }
    if (nullptr == PickSlot(state, SlotCanDropInterface)) {
        weights[(Integer)Op::DropInterface] = 0;
    }
    if (nullptr == PickSlot(state, [](const Slot& s) {
            return SlotCanBeCalled(s) && (nullptr != s.test); })) {
        weights[(Integer)Op::CallTestMethod] = 0;
    }
    if ((nullptr == PickSlot(state, [](const Slot& s) {
            return (SlotKind::LocalService == s.kind) && (nullptr != s.service); }))
            && (nullptr == ctx.service)) {
        weights[(Integer)Op::CallEcho] = 0;
        weights[(Integer)Op::CallRich] = 0;
    }
    if (nullptr == PickSlot(state, SlotCanBeReleased)) {
        weights[(Integer)Op::ReleaseObject] = 0;
    }
    if (state.liveCount <= 0) {
        weights[(Integer)Op::BurstRelease] = 0;
    }
    if (nullptr == ctx.service) {
        weights[(Integer)Op::RecycleService] = 0;
    }
    if (!ctx.corelibReady) {
        weights[(Integer)Op::CorelibOp] = 0;
    }
    if (!ctx.reflectionReady) {
        weights[(Integer)Op::ReflectionOp] = 0;
    }
    // Which of the written scenarios may be asked for is decided by the same
    // flags that decide it for the rounds: a run asked to leave out the runtime
    // API or the concurrency leaves them out here too.
    if (!ctx.localReady || !ctx.config->enableRuntimeApi) {
        weights[(Integer)Op::NegativeOp] = 0;
    }
    if (!ctx.localReady || !ctx.config->enableConcurrency) {
        weights[(Integer)Op::ThreadChurn] = 0;
        weights[(Integer)Op::SharedRace] = 0;
    }
    if (nullptr == ctx.service || !ctx.config->enableConcurrency) {
        weights[(Integer)Op::RpcSharedProxy] = 0;
        weights[(Integer)Op::RpcThreadChurn] = 0;
    }

    // A storm is mostly objects coming and going: the draw is pulled towards
    // making them and letting go of them for as long as it lasts.
    if (state.stormLeft > 0) {
        weights[(Integer)Op::CreateLocalTest] *= 4;
        weights[(Integer)Op::CreateLocalParcelable] *= 4;
        weights[(Integer)Op::CreateLocalService] *= 3;
        weights[(Integer)Op::CreateRpcTest] *= 3;
        weights[(Integer)Op::ReleaseObject] *= 3;
        weights[(Integer)Op::BurstRelease] *= 3;
        weights[(Integer)Op::CorelibOp] /= 2;
        weights[(Integer)Op::ReflectionOp] /= 2;
    }
}

Boolean RunOne(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [out] */ Op& executedOp)
{
    Integer weights[kOpCount];
    ComputeWeights(ctx, state, weights);

    Integer drawn = state.rng.WeightedPick(weights, kOpCount);
    if (drawn < 0) {
        ctx.stats->randomSkipped.fetch_add(1);
        executedOp = Op::Count;
        return false;
    }

    Op op = (Op)drawn;
    executedOp = op;
    state.opNumber++;
    ctx.stats->randomOperations.fetch_add(1);

    Boolean executed = false;
    switch (op) {
        case Op::CreateLocalTest:
        case Op::CreateLocalParcelable:
        case Op::CreateLocalService:
            executed = OpCreateLocal(ctx, state, op);
            break;

        case Op::CreateRpcTest:
        case Op::CreateRpcParcelable:
            executed = OpCreateRpc(ctx, state, op);
            break;

        case Op::ProbeInterface:
            executed = OpProbeInterface(ctx, state);
            break;

        case Op::AddRef:
            executed = OpAddRef(ctx, state);
            break;

        case Op::ReleaseRef:
            executed = OpReleaseRef(ctx, state);
            break;

        case Op::DropInterface:
            executed = OpDropInterface(ctx, state);
            break;

        case Op::CallTestMethod:
            executed = OpCallTestMethod(ctx, state);
            break;

        case Op::CallEcho:
            executed = OpCallEcho(ctx, state);
            break;

        case Op::CallRich:
            executed = OpCallRich(ctx, state);
            break;

        case Op::ReleaseObject:
            executed = OpReleaseObject(ctx, state);
            break;

        case Op::BurstRelease:
            executed = OpBurstRelease(ctx, state);
            break;

        case Op::RecycleService:
            executed = OpRecycleService(ctx, state);
            break;

        default:
            executed = OpReuseScenario(ctx, state, op);
            break;
    }

    if (!executed) {
        ctx.stats->randomSkipped.fetch_add(1);
    }
    Remember(state, op, executed);
    return executed;
}

/**
 * Whether a failure happened during one operation, asked by comparing what the
 * counters said before and after: a reused scenario records its own faults
 * through Fail(), and watching the counters catches those too.
 */
void WatchForFailure(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state,
    /* [in] */ Op op,
    /* [in] */ Long failuresBefore)
{
    if (ctx.stats->failures.load() == failuresBefore) {
        return;
    }

    std::string history;
    for (size_t i = 0;  i < state.history.size();  i++) {
        history += state.history[i];
        history += "\n";
    }

    {
        std::lock_guard<std::mutex> guard(gFailureLock);
        if (gFailure.recorded) {
            return;     // the first one is the one worth keeping
        }
        gFailure.recorded = true;
        gFailure.seed = gSeed;
        gFailure.workerIndex = ctx.index;
        gFailure.opNumber = state.opNumber;
        snprintf(gFailure.operation, sizeof(gFailure.operation), "%s", OpName(op));
        snprintf(gFailure.channel, sizeof(gFailure.channel), "%s", "random");
        snprintf(gFailure.detail, sizeof(gFailure.detail), "%s", state.detail);
        snprintf(gFailure.history, sizeof(gFailure.history), "%s", history.c_str());
    }

    printf("[stress][RANDOM-FAILURE] seed %lld worker %d operation %lld %s: %s\n",
           gSeed, (int)ctx.index, state.opNumber, OpName(op), state.detail);
    printf("[stress] to ask for this sequence again: --seed %lld\n", gSeed);
    fflush(stdout);
}

/**
 * The load of a real process is not a straight line, so neither is this one's:
 * a level is drawn and kept for a while, and the levels are gentle, ordinary,
 * hard, and a storm of objects being made and let go of. What matters is not
 * which one it is but that it changes without warning, which is when a runtime
 * that has been holding something it should have let go of usually shows it.
 */
void DrawLoad(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ WorkerState& state)
{
    Integer intensity = 1;
    if ((nullptr != ctx.config) &&
            ((Integer)Intensity::Low <= ctx.config->randomIntensity) &&
            (ctx.config->randomIntensity <= (Integer)Intensity::High)) {
        intensity = ctx.config->randomIntensity;
    }

    static const Integer kLevelChance[3][4] = {
        // low, medium, high, storm
        { 60, 30, 8, 2 },
        { 25, 45, 20, 10 },
        { 10, 35, 35, 20 }
    };

    Integer roll = (Integer)state.rng.Below(100);
    Integer level = 0;
    Integer seen = 0;
    for (Integer i = 0;  i < 4;  i++) {
        seen += kLevelChance[intensity][i];
        if (roll < seen) {
            level = i;
            break;
        }
    }

    state.loadLevel = (3 == level) ? 2 : level;
    state.stormLeft = (3 == level) ? state.rng.Between(20, 80) : 0;

    switch (level) {
        case 0:     state.loadLeft = state.rng.Between(50, 200);   break;
        case 1:     state.loadLeft = state.rng.Between(100, 400);  break;
        case 2:     state.loadLeft = state.rng.Between(30, 150);   break;
        default:    state.loadLeft = state.rng.Between(20, 80);    break;
    }
}

Integer OperationsThisIteration(
    /* [in] */ WorkerState& state)
{
    if (state.stormLeft > 0) {
        return state.rng.Between(4, 16);
    }
    switch (state.loadLevel) {
        case 0:     return 1;
        case 2:     return state.rng.Between(3, 12);
        default:    return state.rng.Chance(50) ? 2 : 1;
    }
}

void ThinkIfTheLoadIsLight(
    /* [in] */ WorkerState& state)
{
    if ((0 == state.loadLevel) && (0 == state.stormLeft)) {
        usleep((useconds_t)(state.rng.Between(0, 3) * 1000));
    }
}

} // namespace

//=========================================================================
// What the rest of the program sees
//=========================================================================

RandomFailure::RandomFailure()
    : recorded(false)
    , seed(0)
    , workerIndex(0)
    , opNumber(0)
{
    operation[0] = '\0';
    channel[0] = '\0';
    detail[0] = '\0';
    history[0] = '\0';
}

Long ChooseSeed(
    /* [in] */ StressConfig& config)
{
    if (0 == config.randomSeed) {
        // Nothing was asked for, so one is drawn from the clock and the pid
        // and written back into the configuration: the run always says which
        // seed it was, including when nobody chose one.
        /**
         * Multiplied as unsigned and read back as signed: the product of the
         * clock and this multiplier does not fit in a signed Long, and asking
         * for a signed product that does not fit is a thing the compiler is
         * allowed to answer any way it likes. What is wanted here is a number
         * nobody chose, not arithmetic that means something.
         */
        Long now = NowMilliseconds();
        config.randomSeed = (Long)((unsigned long long)now *
                                   6364136223846793005ULL) + (Long)getpid();
        if (0 == config.randomSeed) {
            config.randomSeed = 20260922;
        }
    }

    gSeed = config.randomSeed;
    return gSeed;
}

const RandomFailure& LastFailure()
{
    return gFailure;
}

/**
 * One worker of the randomized run. It stops when the clock says it stops, it
 * leaves nothing behind it, and what it did is reproducible from the seed it
 * was given.
 */
void RunRandomWorker(
    /* [in] */ WorkerContext& ctx)
{
    Integer asked = (nullptr == ctx.config) ? kMaxSlots : ctx.config->randomMaxObjects;

    WorkerState state(gSeed, ctx.index);
    state.maxObjects = (asked > 0) ? ((asked < kMaxSlots) ? asked : kMaxSlots) : kMaxSlots;

    DrawLoad(ctx, state);

    while (true) {
        Long now = NowMilliseconds();
        if (now >= ctx.deadlineMs) {
            break;
        }
        if ((ctx.config->maxIterations > 0) &&
                (ctx.stats->iterations.load() >= ctx.config->maxIterations)) {
            break;
        }

        Long iteration = ctx.stats->iterations.fetch_add(1);
        ctx.iterations = iteration;
        ctx.progressMs->store(now);

        if (state.loadLeft <= 0) {
            DrawLoad(ctx, state);
        }
        else {
            state.loadLeft--;
            if (state.stormLeft > 0) {
                state.stormLeft--;
            }
        }

        Integer operations = OperationsThisIteration(state);
        for (Integer i = 0;  i < operations;  i++) {
            Long failuresBefore = ctx.stats->failures.load();
            Op executedOp = Op::Count;
            RunOne(ctx, state, executedOp);
            WatchForFailure(ctx, state, executedOp, failuresBefore);

            if (NowMilliseconds() >= ctx.deadlineMs) {
                break;
            }
        }

        ThinkIfTheLoadIsLight(state);
    }

    // Everything it is still holding is let go of here, one at a time and each
    // of them checked, while the runtime is up: a run that leaves objects
    // behind would be reporting a leak it made itself.
    Integer sentences = 0;
    while (true) {
        Slot* slot = PickSlot(state, [](const Slot& s) { return SlotIsBusy(s); });
        if (nullptr == slot) {
            break;
        }
        while (slot->outstandingRefs > 0) {
            if (!OpReleaseRef(ctx, state)) {
                break;
            }
        }
        while (slot->outstandingRefs > 0) {
            // The model says these were taken, so the model takes them back:
            // leaving them would say the reference could not be given up.
            HandleOf(*slot)->Release();
            slot->outstandingRefs--;
        }
        ReleaseSlot(ctx, state, *slot);

        if ((++sentences % 64) == 0) {
            Long failuresBefore = ctx.stats->failures.load();
            WatchForFailure(ctx, state, Op::ReleaseObject, failuresBefore);
        }
    }

    // And the handle on the service last: everything this worker was given
    // through it is gone by now, so whatever it still counts at the end is
    // something the run itself left behind.
    if (nullptr != ctx.service) {
        ECode ec = jing::RpcHelpers::ReleaseImportObject(ctx.service, ctx.service);
        VerifyCondition(ctx, Channel::Rpc, "Random.Release", "ServiceManager",
                        "RpcHelpers", "ReleaseImportObject",
                        "the handle on the service", ec, NOERROR == ec,
                        "the registration undone");
        NoteConnectionGone(*ctx.stats);
        ctx.service = nullptr;
    }
}

} // namespace stress
} // namespace como
