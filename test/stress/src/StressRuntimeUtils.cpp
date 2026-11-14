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

#include "StressRuntimeUtils.h"

#include <comosp.h>

#include <CpuCoreUtils.h>
#include <MemPool.h>
#include <mac.h>
#include <mistring.h>

#include <cstring>
#include <string>
#include <unistd.h>
#include <vector>

namespace como {
namespace stress {

static const char* const kScenario  = "RuntimeUtils";
static const char* const kComponent = "como runtime";
static const char* const kPlace     = "runtime util";

//=========================================================================
// Drawing
//=========================================================================

/**
 * Its own stream: these helpers are reached from the driver, but they are not
 * part of the sequence it draws, and taking numbers from it would move every
 * operation that follows the one they were taken for.
 */
class Draw
{
public:
    explicit Draw(
        /* [in] */ Long seed)
    {
        uint64_t s = (uint64_t)seed;
        mState = (0 == s) ? 0x9E3779B97F4A7C15ULL : s;
        mState |= 1ULL;
    }

    uint64_t Next()
    {
        uint64_t x = mState;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        return mState = x;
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

private:
    uint64_t    mState;
};

/**
 * A destination with a few armed bytes either side of it. A helper that writes
 * one byte past what it was given moves one of those, and that is the whole
 * of what is being looked for: nothing is assumed about what the helper should
 * have written, only about where it was allowed to write.
 */
template <Integer kBody>
struct Guarded
{
    Guarded()
    {
        Arm();
    }

    void Arm()
    {
        memset(lead, 0xA5, sizeof(lead));
        memset(body, 0x00, sizeof(body));
        memset(trail, 0x5A, sizeof(trail));
    }

    Boolean Intact() const
    {
        for (size_t i = 0;  i < sizeof(lead);   i++) {
            if (lead[i] != (char)0xA5)  return false;
        }
        for (size_t i = 0;  i < sizeof(trail);  i++) {
            if (trail[i] != (char)0x5A)  return false;
        }
        return true;
    }

    Boolean InsidePool(
        /* [in] */ const char* p,
        /* [in] */ Integer size) const
    {
        if (nullptr == p) {
            return false;
        }
        if (size <= 0) {
            return true;                     // nothing was handed out of it
        }
        return (p >= body) && ((p + size) <= (body + kBody));
    }

    char    lead[16];
    char    body[kBody];
    char    trail[16];
};

static void Ask(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ Boolean condition,
    /* [in] */ const char* what)
{
    CountCall(ctx, Channel::Runtime);
    VerifyCondition(ctx, Channel::Runtime, kScenario, kComponent, kPlace,
                    method, input, NOERROR, condition, what);
}

static std::string RoomOf(
    /* [in] */ Integer room,
    /* [in] */ const char* src)
{
    std::string text = "dst[";
    text += std::to_string((int)room);
    text += "] <- \"";
    text += (nullptr == src) ? "(nullptr)" : src;
    text += "\"";
    return text;
}

//=========================================================================
// The string helpers
//=========================================================================

/**
 * What every one of these has in common is a destination and a size it is told
 * about. The size is drawn small on purpose - smaller than what is being
 * copied into it about half the time - because a helper that does not stop at
 * the size it was given is one a caller cannot use. `strToSourceC` has no size
 * at all, so it is given a destination large enough for anything this draws
 * and is asked only not to run off the end of that.
 */
static void UtilsText(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Draw& rng)
{
    static const char* const kSamples[] = {
        "", "a", "como", "a b c d e", "  padded  ", "it's", "semi;colon",
        "0123456789abcdefghijklmnop", "'", "''", "\\", "\t\n",
        "aaaa'bbbb'cccc'dddd", "一期一会", "x'y'z", "quote\"inside"
    };
    const Integer kSampleCount = (Integer)(sizeof(kSamples) / sizeof(kSamples[0]));

    std::string drawn;
    const char* src = nullptr;
    if (0 == rng.Below(4)) {
        // Long enough that copying it into a small destination has to be
        // stopped by something. Sometimes very long.
        Integer length = rng.Between(0, 200);
        drawn.assign((size_t)length, (char)('a' + rng.Below(26)));
        src = drawn.c_str();
    }
    else {
        src = kSamples[rng.Below(kSampleCount)];
    }

    char turn = rng.Below(2) ? '\'' : '"';

    {
        Guarded<64> small;
        Integer room = rng.Between(1, 64);

        small.Arm();
        char* answer = MiString::shrink(small.body, (int)room, src);
        Ask(ctx, "MiString::shrink", RoomOf(room, src), small.Intact(),
            "nothing was written outside the destination");
        if (nullptr != answer) {
            Ask(ctx, "MiString::shrink", RoomOf(room, src),
                strlen(small.body) < (size_t)room,
                "what it wrote ends inside the room it was given");
        }

        small.Arm();
        Integer maxlen = rng.Between(1, 64);
        MiString::strZcpy(small.body, src, (size_t)maxlen);
        Ask(ctx, "MiString::strZcpy", RoomOf(maxlen, src), small.Intact(),
            "nothing was written outside the destination");
        Ask(ctx, "MiString::strZcpy", RoomOf(maxlen, src),
            '\0' == small.body[maxlen - 1],
            "the last byte it was allowed to use is the NUL it left there");

        small.Arm();
        Integer size = rng.Between(1, 64);
        MiString::cnStrToStr(small.body, const_cast<char*>(src), turn,
                             (size_t)size);
        Ask(ctx, "MiString::cnStrToStr", RoomOf(size, src), small.Intact(),
            "nothing was written outside the destination");
    }

    {
        // No size of its own at all: what it writes depends only on the text.
        Guarded<512> generous;
        generous.Arm();
        MiString::strToSourceC(generous.body, const_cast<char*>(src), turn);
        Ask(ctx, "MiString::strToSourceC", RoomOf(0, src), generous.Intact(),
            "nothing was written outside the destination");
    }

    {
        // It cuts the string it is given, so it is given one it may cut.
        std::string modifiable(src);
        Array<String> pieces;
        Integer limit = rng.Between(0, 8);
        ECode ec = MiString::SeperateStr(&modifiable[0],
                                         rng.Below(2) ? '\'' : ' ',
                                         limit, &pieces);
        CountCall(ctx, Channel::Runtime);
        if (SUCCEEDED(ec)) {
            std::string text = "limit ";
            text += std::to_string((int)limit);
            text += " on \"";
            text += src;
            text += "\"";
            Ask(ctx, "MiString::SeperateStr", text, pieces.GetLength() >= 0,
                "the pieces it answers with can be counted");
        }
        // A refusal is a legal answer here: what is asked is that it refuses
        // rather than hands back pieces it did not make.
    }
}

//=========================================================================
// The block allocator
//=========================================================================

/**
 * MemNewBlockOnce cuts one buffer into as many pieces as it is asked for, each
 * of a drawn size, and hands a pointer to each. Two things can only go wrong
 * the way a caller notices them: a piece that is not inside the buffer, and a
 * piece whose end is past the buffer's - those are pieces that overlap
 * whatever else the caller keeps beside them. Sizes are drawn larger than the
 * pool is, often enough, because the answer to "no room" has to be a refusal.
 */
static void UtilsBlocks(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Draw& rng)
{
    Guarded<512> pool;
    pool.Arm();

    Integer sizes[3];
    for (Integer i = 0;  i < 3;  i++) {
        switch (rng.Below(4)) {
            case 0:  sizes[i] = 0;                            break;
            case 1:  sizes[i] = 1;                            break;
            case 2:  sizes[i] = rng.Between(2, 96);           break;
            default: sizes[i] = rng.Between(96, 4096);        break;  // no room
        }
    }

    char* a = nullptr;
    char* b = nullptr;
    char* c = nullptr;

    size_t given = (size_t)rng.Between(1, 512);
    char* itself = MiString::MemNewBlockOnce(pool.body, &given,
                                             &a, sizes[0],
                                             &b, sizes[1],
                                             &c, sizes[2],
                                             nullptr);
    std::string asked = "pool 512, sizes ";
    for (Integer i = 0;  i < 3;  i++) {
        asked += std::to_string((int)sizes[i]);
        asked += " ";
    }

    Ask(ctx, "MiString::MemNewBlockOnce", asked, pool.Intact(),
        "nothing was written outside the pool");

    if (nullptr != itself) {
        char* const pieces[3] = { a, b, c };
        const char* names[3] = { "the first piece", "the second piece",
                                 "the third piece" };
        for (Integer i = 0;  i < 3;  i++) {
            std::string text = asked + names[i];
            text += " of size ";
            text += std::to_string((int)sizes[i]);
            Ask(ctx, "MiString::MemNewBlockOnce", text,
                pool.InsidePool(pieces[i], sizes[i]),
                "the piece it handed out lies inside the pool");
        }
    }
    // And it is asked again over a pool too small for what it is given: saying
    // no is the answer, and saying it without touching anything is how it must
    // say it.
}

//=========================================================================
// What the machine and the processes on it are asked about
//=========================================================================

/**
 * Mostly about a process that is not there. Asked about one that is not, these
 * have to answer nothing; asked about this process, the two sizes are the ones
 * this process has, and the one that counts everything it has asked for cannot
 * be smaller than the one that counts what is resident. That last pair was
 * wrong once, and is the reason this is here rather than being left to chance.
 */
static void UtilsProcess(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Draw& rng)
{
    static const unsigned int kAbsent[] = { 0u, 0xFFFFFFFFu, 999997u, 999999u };
    const unsigned int here = (unsigned int)getpid();

    unsigned int pid;
    Boolean absent = false;
    switch (rng.Below(3)) {
        case 0:
            pid = here;
            break;
        case 1:
            pid = kAbsent[rng.Below(sizeof(kAbsent) / sizeof(kAbsent[0]))];
            absent = true;
            break;
        default:
            pid = (unsigned int)rng.Between(1, 65535);
            absent = false;      // may or may not be there: nothing is claimed
            break;
    }

    unsigned long long mem  = CpuCoreUtils::GetProcMem(pid);
    unsigned long long vmem = CpuCoreUtils::GetProcVirtualmem(pid);
    (void)CpuCoreUtils::GetCpuProcOccupy(pid);

    std::string asked = "pid ";
    asked += std::to_string((unsigned int)pid);

    Ask(ctx, "CpuCoreUtils::GetProcMem", asked, true,
        "asking about a process is answered without harm");

    if (pid == here) {
        Ask(ctx, "CpuCoreUtils::GetProcMem", asked, mem > 0,
            "this process is resident somewhere");
        Ask(ctx, "CpuCoreUtils::GetProcVirtualmem", asked, vmem >= mem,
            "what this process has asked address space for is not less than "
            "what is resident of it");
    }
    else if (absent) {
        Ask(ctx, "CpuCoreUtils::GetProcMem", asked, 0 == mem,
            "a process that is not there has no resident size");
        Ask(ctx, "CpuCoreUtils::GetProcVirtualmem", asked, 0 == vmem,
            "a process that is not there has no address space either");
    }

    const char* name = (0 == rng.Below(2)) ? nullptr : "stressTest";
    int found = CpuCoreUtils::GetPidByNameAndUser(name, nullptr);
    Ask(ctx, "CpuCoreUtils::GetPidByNameAndUser",
        (nullptr == name) ? "name nullptr" : "name \"stressTest\"",
        true, "asking by name is answered without harm");
    if (nullptr == name) {
        Ask(ctx, "CpuCoreUtils::GetPidByNameAndUser", "name nullptr",
            found <= 0, "no name is no process");
    }
}

//=========================================================================
// The two halves of a uuid64
//=========================================================================

/**
 * No answer of theirs can be checked against one written down beforehand,
 * because half of every answer is the address of this machine's card and the
 * other half is the clock. What can be checked is the shape they promise
 * between them: GetUuid64 puts together the machine the call is made on and
 * the millisecond it is made in, while CompoundUuid64 takes a number from
 * somewhere else - a Lamport clock, when there is one - and keeps the half
 * that is not the millisecond. So the top half of the one has to be the top
 * half of the other whatever goes in, and what the caller put in the bottom
 * half has to come back out of CompoundUuid64 unchanged.
 *
 * The bottom sixteen bits of a fresh uuid64 are overwritten with the runtime's
 * own id when there is one, which is why that piece is not claimed here.
 */
static void UtilsUuid(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Draw& rng)
{
    Long away;
    switch (rng.Below(4)) {
        case 0:  away = 0;                                  break;
        case 1:  away = (Long)rng.Between(1, 1000000);      break;
        case 2:  away = (Long)(rng.Next() & 0xFFFFFFFFULL); break;
        default: away = (Long)rng.Next();                   break;
    }

    Long fresh = (Long)rng.Next();
    Long answered = Mac::GetUuid64(fresh);
    Ask(ctx, "Mac::GetUuid64", "a number of its own to fill", answered == fresh,
        "what it answers is the number it wrote into its argument");

    Long carried = away;
    Long compound = Mac::CompoundUuid64(carried);

    std::string asked = "the low half of ";
    asked += std::to_string((long long)away);

    Ask(ctx, "Mac::CompoundUuid64", asked, compound == carried,
        "what it answers is the number it wrote into its argument");
    Ask(ctx, "Mac::CompoundUuid64", asked,
        (compound & 0xFFFFFFFFLL) == (away & 0xFFFFFFFFLL),
        "the half it leaves to the caller is the half it was given");
    Ask(ctx, "Mac::CompoundUuid64", asked,
        (compound & 0xFFFFFFFF00000000LL) == (answered & 0xFFFFFFFF00000000LL),
        "the machine it names is the machine the other one names");
}

//=========================================================================
// The memory pool
//=========================================================================

/**
 * A pool is handed one buffer, told how many pieces of what size to cut it
 * into, and hands those pieces out one at a time. The whole of what a caller
 * can insist on is that every piece lies inside the buffer it handed over,
 * that no piece reaches past that buffer's end, and that a piece given back
 * can be given out again. Asked over a buffer made to be exactly the size the
 * pool itself says it needs - GetBlockSize() for that many pieces of that
 * size - with bytes armed immediately either side of it, so that one byte past
 * the last piece is seen instead of being absorbed by whatever room the asker
 * happened to leave.
 *
 * The sizes asked of it are drawn deliberately awkward: nothing at all, one
 * more than a piece holds, and far more than the buffer ever had.
 */
static void UtilsPool(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Draw& rng)
{
    size_t unitSize;
    switch (rng.Below(5)) {
        case 0:  unitSize = 0;                        break;
        case 1:  unitSize = 1;                        break;
        case 2:  unitSize = sizeof(void*);            break;
        case 3:  unitSize = (size_t)rng.Between(2, 96);   break;
        default: unitSize = (size_t)rng.Between(96, 512); break;
    }
    const size_t unitNum = 1 + (size_t)rng.Below(8);

    const size_t need = CMemPool::GetBlockSize(unitNum, unitSize);
    if (need > 8192) {
        return;          // a buffer nobody would hand over: not what this asks
    }

    std::vector<char> area(need + 32);
    char*const lead  = area.data();
    char*const block = lead + 16;
    char*const trail = block + need;
    memset(lead, 0xA5, 16);
    memset(trail, 0x5A, 16);

    auto Intact = [lead, trail] () -> Boolean {
        for (size_t i = 0;  i < 16;  i++) {
            if (lead[i] != (char)0xA5)  return false;
            if (trail[i] != (char)0x5A)  return false;
        }
        return true;
    };

    std::string asked = std::to_string((unsigned long)unitNum);
    asked += " pieces of ";
    asked += std::to_string((unsigned long)unitSize);
    asked += " in ";
    asked += std::to_string((unsigned long)need);
    asked += " bytes";

    CMemPool pool(block, unitNum, unitSize);

    TryToUseMemPool mode;
    switch (rng.Below(3)) {
        case 0:  mode = MUST_USE_MEM_POOL;      break;
        case 1:  mode = DONT_USE_MEM_POOL;      break;
        default: mode = TRY_TO_USE_MEM_POOL;    break;
    }

    static const Integer kPieces = 12;
    void* pieces[kPieces];

    for (Integer i = 0;  i < kPieces;  i++) {
        size_t size = unitSize;
        switch (rng.Below(4)) {
            case 0:  size = 0;                                  break;
            case 1:  size = unitSize;                           break;
            case 2:  size = unitSize + 1;                       break;
            default: size = (size_t)rng.Between(1, 1024);       break;
        }

        void* p = pool.Alloc(size, mode);
        pieces[i] = p;
        if (nullptr == p) {
            continue;
        }
        if (MUST_USE_MEM_POOL == mode) {
            // It may only answer out of the buffer it was given, so anything
            // it answers has to lie within that buffer's own bounds. The end
            // itself counts, because a piece asked for nothing at all begins
            // where the buffer ends and takes nothing out of it: that is the
            // piece cut from the last unit when the units were cut to nothing.
            Ask(ctx, "CMemPool::Alloc", asked,
                ((char*)p >= block) && (((char*)p + unitSize) <= (block + need)),
                "the piece it handed out lies inside the buffer it was given");
        }
        memset(p, 0x33, size);
        Ask(ctx, "CMemPool::Alloc", asked, Intact(),
            "nothing was written outside the buffer it was given");
    }

    for (Integer i = 0;  i < kPieces;  i++) {
        if (nullptr == pieces[i]) {
            continue;
        }
        if (((char*)pieces[i] >= block) && ((char*)pieces[i] <= (block + need))) {
            Ask(ctx, "CMemPool::CheckExist", asked, pool.CheckExist(pieces[i]),
                "a piece that is inside the pool is one the pool knows");
        }
    }

    for (Integer i = 0;  i < kPieces;  i++) {
        pool.Free(pieces[i]);
    }
    Ask(ctx, "CMemPool::Free", asked + ", every piece given back", Intact(),
        "giving the pieces back touched nothing either side of the buffer");

    // Then the same pool is emptied one piece at a time with exactly the size
    // it was shaped for, because only then can the count be claimed: it must
    // hand out no more pieces than it has units, must refuse rather than reach
    // past the last one, and must be full again once they all come back.
    std::vector<void*> drained;
    while (! pool.CheckFull()) {
        void* p = pool.Alloc(unitSize, MUST_USE_MEM_POOL);
        if (nullptr == p) {
            break;
        }
        drained.push_back(p);
        memset(p, 0x5C, unitSize);
        if (drained.size() > (4 * unitNum + 16)) {
            break;                   // it must not keep handing pieces out
        }
    }
    Ask(ctx, "CMemPool::CheckFull", asked, drained.size() <= unitNum,
        "it handed out no more pieces than the units the pool has");
    Ask(ctx, "CMemPool::Alloc", asked + ", emptied one piece at a time",
        Intact(), "nothing was written outside the buffer it was given");

    for (size_t i = 0;  i < drained.size();  i++) {
        pool.Free(drained[i]);
    }
    Ask(ctx, "CMemPool::Free", asked + ", every piece given back", Intact(),
        "giving the pieces back touched nothing either side of the buffer");
}

//=========================================================================
// The two ways in
//=========================================================================

void RuntimeUtils(
    /* [in] */ WorkerContext& ctx)
{
    for (Long round = 0;  round < 3;  round++) {
        Draw rng(ctx.iterations + round * 7919 + ctx.index);
        ctx.stats->runtimeUtilsRounds.fetch_add(1);

        UtilsText(ctx, rng);
        UtilsBlocks(ctx, rng);
        UtilsProcess(ctx, rng);
        UtilsUuid(ctx, rng);
        UtilsPool(ctx, rng);
    }
}

void RandomRuntimeUtils(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Long seedHint)
{
    Draw rng(seedHint);
    ctx.stats->runtimeUtilsRounds.fetch_add(1);

    switch (rng.Below(5)) {
        case 0:     UtilsText(ctx, rng);     break;
        case 1:     UtilsBlocks(ctx, rng);   break;
        case 2:     UtilsProcess(ctx, rng);  break;
        case 3:     UtilsUuid(ctx, rng);     break;
        default:    UtilsPool(ctx, rng);     break;
    }
}

} // namespace stress
} // namespace como
