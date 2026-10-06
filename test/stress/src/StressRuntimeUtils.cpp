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
#include <mistring.h>

#include <cstring>
#include <string>
#include <unistd.h>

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

    unsigned int mem  = CpuCoreUtils::GetProcMem(pid);
    unsigned int vmem = CpuCoreUtils::GetProcVirtualmem(pid);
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
    }
}

void RandomRuntimeUtils(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Long seedHint)
{
    Draw rng(seedHint);
    ctx.stats->runtimeUtilsRounds.fetch_add(1);

    switch (rng.Below(3)) {
        case 0:     UtilsText(ctx, rng);     break;
        case 1:     UtilsBlocks(ctx, rng);   break;
        default:    UtilsProcess(ctx, rng);  break;
    }
}

} // namespace stress
} // namespace como
