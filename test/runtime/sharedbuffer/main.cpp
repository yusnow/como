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

#include <comosp.h>
#include <comoshbuf.h>
#include <comostring.h>
#include <gtest/gtest.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <thread>
#include <vector>

using namespace como;

namespace {

unsigned char ByteAt(
    /* [in] */ size_t i)
{
    return (unsigned char)(i * 31 + 7);
}

// the index of the first byte that is not the pattern, or n when all of them
// are: a failing check says where it went wrong, not only that it did
size_t FirstDifference(
    /* [in] */ const void* p,
    /* [in] */ size_t n)
{
    const unsigned char* b = static_cast<const unsigned char*>(p);
    for (size_t i = 0;  i < n;  i++) {
        if (b[i] != ByteAt(i)) {
            return i;
        }
    }
    return n;
}

void FillPattern(
    /* [in] */ void* p,
    /* [in] */ size_t n)
{
    unsigned char* b = static_cast<unsigned char*>(p);
    for (size_t i = 0;  i < n;  i++) {
        b[i] = ByteAt(i);
    }
}

bool HasPattern(
    /* [in] */ const void* p,
    /* [in] */ size_t n)
{
    return FirstDifference(p, n) == n;
}

} // namespace

// ---------------------------------------------------------------------------
// Alloc: what a buffer that was just made says about itself
// ---------------------------------------------------------------------------

TEST(SharedBufferAlloc, WhatComesOutOfAlloc)
{
    SharedBuffer* sb = SharedBuffer::Alloc(24);
    ASSERT_NE(nullptr, sb);

    EXPECT_EQ(24u, sb->GetSize());
    EXPECT_EQ(24u, sb->GetCapacity());
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_EQ(static_cast<void*>(reinterpret_cast<char*>(sb) + sizeof(SharedBuffer)),
              sb->GetData());
    EXPECT_EQ(sb, SharedBuffer::GetBufferFromData(sb->GetData()));
    EXPECT_EQ(24u, SharedBuffer::GetSizeFromData(sb->GetData()));

    // the const way back, too
    const void* data = sb->GetData();
    EXPECT_EQ(sb, SharedBuffer::GetBufferFromData(data));

    sb->Release();
}

TEST(SharedBufferAlloc, WhatIsAnsweredForNothing)
{
    EXPECT_EQ(nullptr, SharedBuffer::GetBufferFromData(static_cast<void*>(nullptr)));
    EXPECT_EQ(nullptr, SharedBuffer::GetBufferFromData(static_cast<const void*>(nullptr)));
    EXPECT_EQ(0u, SharedBuffer::GetSizeFromData(nullptr));
}

TEST(SharedBufferAlloc, AnAllocThatCannotBeMade)
{
    // SIZE_MAX and everything past it are refused, not wrapped round
    EXPECT_EQ(nullptr, SharedBuffer::Alloc(SIZE_MAX));
    EXPECT_EQ(nullptr, SharedBuffer::Alloc(SIZE_MAX - sizeof(SharedBuffer)));
    EXPECT_EQ(nullptr, SharedBuffer::Alloc(SIZE_MAX - 1));

    // A size that is small enough to be asked for but too big to be given
    // is answered by malloc itself, which is the one thing that cannot be
    // asked about under AddressSanitizer: it stops the process instead of
    // handing back nothing.
#if !defined(__SANITIZE_ADDRESS__)
    EXPECT_EQ(nullptr, SharedBuffer::Alloc(((size_t)1) << 62));
#endif
}

TEST(SharedBufferAlloc, ABufferOfNoBytes)
{
    SharedBuffer* sb = SharedBuffer::Alloc(0);
    ASSERT_NE(nullptr, sb);

    EXPECT_EQ(0u, sb->GetSize());
    EXPECT_EQ(0u, sb->GetCapacity());
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_NE(nullptr, sb->GetData());
    EXPECT_EQ(sb, SharedBuffer::GetBufferFromData(sb->GetData()));
    EXPECT_EQ(0u, SharedBuffer::GetSizeFromData(sb->GetData()));

    sb->Release();
}

TEST(SharedBufferAlloc, TheDataIsWhereTheHeaderIsNot)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);

    // the bytes a client gets begin right after the header, and are aligned
    EXPECT_EQ(sizeof(SharedBuffer),
              (size_t)(static_cast<char*>(sb->GetData()) - reinterpret_cast<char*>(sb)));
    EXPECT_EQ(0u, (size_t)sb->GetData() % 8);

    // so a Long and a Double can be written through them without a trap
    Long* asLong = static_cast<Long*>(sb->GetData());
    Double* asDouble = reinterpret_cast<Double*>(asLong + 1);
    *asLong = -(Long)0x0123456789abcdefLL;
    *asDouble = 3.25;
    EXPECT_EQ(-(Long)0x0123456789abcdefLL, *asLong);
    EXPECT_EQ(3.25, *asDouble);

    sb->Release();
}

// ---------------------------------------------------------------------------
// AddRef / Release / Dealloc
// ---------------------------------------------------------------------------

TEST(SharedBufferRefs, WhatReferenceCountingDoes)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_EQ(2, sb->AddRef());         // what AddRef answers is the count there is
    EXPECT_FALSE(sb->OnlyOwner());
    EXPECT_EQ(1, sb->Release());        // ... and Release what is left of it
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_TRUE(HasPattern(sb->GetData(), 8));

    EXPECT_EQ(0, sb->Release(SharedBuffer::eKeepStorage));
    // eKeepStorage: the bytes are still there, the count is not
    EXPECT_TRUE(HasPattern(sb->GetData(), 8));
    SharedBuffer::Dealloc(sb);
}

TEST(SharedBufferRefs, WhatIsAnsweredWhenThereAreTwoOfUs)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    EXPECT_EQ(2, sb->AddRef());

    EXPECT_EQ(1, sb->Release());        // one of the two is given back
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_TRUE(HasPattern(sb->GetData(), 8));

    EXPECT_EQ(0, sb->Release());        // the last one frees it
}

TEST(SharedBufferRefs, ManyThreadsTakingAndGivingBackTheSameBuffer)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    const int kThreads = 8;
    const int kRounds = 2000;

    std::atomic<int> started{0};
    std::vector<std::thread> threads;
    for (int t = 0;  t < kThreads;  t++) {
        threads.emplace_back([&]() {
            started++;
            while (started < kThreads) {
                std::this_thread::yield();
            }
            for (int r = 0;  r < kRounds;  r++) {
                sb->AddRef();
                EXPECT_TRUE(HasPattern(sb->GetData(), 64));
                sb->Release();
            }
        });
    }
    for (std::thread& th : threads) {
        th.join();
    }

    // every AddRef was answered by a Release, so we are alone again
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_EQ(64u, sb->GetSize());
    EXPECT_TRUE(HasPattern(sb->GetData(), 64));

    sb->Release();
}

// ---------------------------------------------------------------------------
// Edit / AttemptEdit: copy on write
// ---------------------------------------------------------------------------

TEST(SharedBufferEdit, EditWhenNobodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    SharedBuffer* edited = sb->Edit();
    EXPECT_EQ(sb, edited);              // ours alone: nothing is copied
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_TRUE(HasPattern(edited->GetData(), 8));

    edited->Release();
}

TEST(SharedBufferEdit, EditWhenSomebodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    sb->AddRef();                       // now there are two of us
    SharedBuffer* edited = sb->Edit();
    ASSERT_NE(nullptr, edited);
    EXPECT_NE(sb, edited);              // ours no longer alone: a copy is made
    EXPECT_TRUE(edited->OnlyOwner());
    EXPECT_TRUE(HasPattern(edited->GetData(), 8));

    // the reference we held is the one the copy was made for
    EXPECT_TRUE(sb->OnlyOwner());

    // and writing through the copy is not writing through the original
    static_cast<char*>(edited->GetData())[0] = 'x';
    EXPECT_TRUE(HasPattern(sb->GetData(), 8));

    sb->Release();
    edited->Release();
}

TEST(SharedBufferEdit, WhatEditDoesWithSpareCapacity)
{
    SharedBuffer* sb = SharedBuffer::Alloc(4);
    ASSERT_NE(nullptr, sb);

    SharedBuffer* reserved = sb->Reserve(100);
    ASSERT_NE(nullptr, reserved);
    ASSERT_EQ(4u, reserved->GetSize());
    ASSERT_EQ(100u, reserved->GetCapacity());

    reserved->AddRef();
    SharedBuffer* edited = reserved->Edit();
    ASSERT_NE(nullptr, edited);

    // Edit() copies the size, not the capacity: spare room is not brought
    // along. It is what EditResize() and Reserve() are for, and a caller
    // that wants the room back has to ask for it again.
    EXPECT_EQ(4u, edited->GetSize());
    EXPECT_EQ(4u, edited->GetCapacity());

    reserved->Release();
    edited->Release();
}

TEST(SharedBufferEdit, WhatAttemptEditAnswers)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);

    EXPECT_EQ(sb, sb->AttemptEdit());   // ours alone
    EXPECT_TRUE(sb->OnlyOwner());

    sb->AddRef();
    EXPECT_EQ(nullptr, sb->AttemptEdit());
    EXPECT_FALSE(sb->OnlyOwner());

    sb->Release();                      // AttemptEdit gave nothing back
    EXPECT_TRUE(sb->OnlyOwner());

    sb->Release();
}

TEST(SharedBufferEdit, ManyThreadsEachEditingTheirOwnCopy)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    const int kThreads = 8;
    const int kRounds = 200;

    std::vector<std::thread> threads;
    for (int t = 0;  t < kThreads;  t++) {
        threads.emplace_back([&, t]() {
            for (int r = 0;  r < kRounds;  r++) {
                // the one who asks for a copy is the one who holds a
                // reference: Edit() takes it over
                sb->AddRef();
                SharedBuffer* mine = sb->Edit();
                ASSERT_NE(nullptr, mine);
                EXPECT_TRUE(HasPattern(mine->GetData(), 64));
                static_cast<char*>(mine->GetData())[0] = (char)t;
                mine->Release();
            }
        });
    }
    for (std::thread& th : threads) {
        th.join();
    }

    // nothing anybody did changed the original, and it is ours alone again
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_EQ(64u, sb->GetSize());
    EXPECT_TRUE(HasPattern(sb->GetData(), 64));

    sb->Release();
}

// ---------------------------------------------------------------------------
// EditResize
// ---------------------------------------------------------------------------

TEST(SharedBufferResize, EditResizeGrowsAndKeepsWhatWasThere)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    SharedBuffer* grown = sb->EditResize(64);
    ASSERT_NE(nullptr, grown);
    EXPECT_EQ(64u, grown->GetSize());
    EXPECT_EQ(64u, grown->GetCapacity());
    EXPECT_TRUE(HasPattern(grown->GetData(), 8));

    grown->Release();
}

TEST(SharedBufferResize, EditResizeShrinksAndKeepsWhatFits)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    SharedBuffer* shrunk = sb->EditResize(8);
    ASSERT_NE(nullptr, shrunk);
    EXPECT_EQ(8u, shrunk->GetSize());
    EXPECT_EQ(8u, shrunk->GetCapacity());
    EXPECT_TRUE(HasPattern(shrunk->GetData(), 8));

    shrunk->Release();
}

TEST(SharedBufferResize, EditResizeAskedForTheSizeItAlreadyHas)
{
    SharedBuffer* sb = SharedBuffer::Alloc(16);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 16);

    SharedBuffer* same = sb->EditResize(16);
    EXPECT_EQ(sb, same);
    EXPECT_EQ(16u, same->GetSize());
    EXPECT_TRUE(HasPattern(same->GetData(), 16));

    same->Release();
}

TEST(SharedBufferResize, EditResizeWhenSomebodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    sb->AddRef();
    SharedBuffer* grown = sb->EditResize(64);
    ASSERT_NE(nullptr, grown);
    EXPECT_NE(sb, grown);
    EXPECT_TRUE(grown->OnlyOwner());
    EXPECT_EQ(64u, grown->GetSize());
    EXPECT_TRUE(HasPattern(grown->GetData(), 8));

    // our reference was taken over, and the original is untouched
    EXPECT_TRUE(sb->OnlyOwner());
    static_cast<char*>(grown->GetData())[0] = 'x';
    EXPECT_TRUE(HasPattern(sb->GetData(), 8));

    sb->Release();
    grown->Release();
}

TEST(SharedBufferResize, EditResizeThatIsAskedForLessThanThereIsWhenSomebodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    sb->AddRef();
    SharedBuffer* shrunk = sb->EditResize(8);
    ASSERT_NE(nullptr, shrunk);
    EXPECT_NE(sb, shrunk);
    EXPECT_EQ(8u, shrunk->GetSize());
    EXPECT_TRUE(HasPattern(shrunk->GetData(), 8));

    sb->Release();
    shrunk->Release();
}

TEST(SharedBufferResize, AnEditResizeThatCannotBeMade)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    // a size that would wrap the header + data round is refused, and the
    // buffer we have is still ours and still whole
    EXPECT_EQ(nullptr, sb->EditResize(SIZE_MAX));
    EXPECT_TRUE(sb->OnlyOwner());
    EXPECT_EQ(8u, sb->GetSize());
    EXPECT_TRUE(HasPattern(sb->GetData(), 8));

    sb->Release();
}

TEST(SharedBufferResize, ResetGivesABufferOfTheSizeAskedFor)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    SharedBuffer* reset = sb->Reset(16);
    ASSERT_NE(nullptr, reset);
    EXPECT_TRUE(reset->OnlyOwner());
    EXPECT_EQ(16u, reset->GetSize());
    EXPECT_EQ(16u, reset->GetCapacity());

    reset->Release();
}

TEST(SharedBufferResize, ResetWhenSomebodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);

    sb->AddRef();
    SharedBuffer* reset = sb->Reset(16);
    ASSERT_NE(nullptr, reset);
    EXPECT_TRUE(reset->OnlyOwner());
    EXPECT_EQ(16u, reset->GetSize());

    // our reference went to the new buffer, so the old one is nobody's
    EXPECT_TRUE(sb->OnlyOwner());

    sb->Release();
    reset->Release();
}

// ---------------------------------------------------------------------------
// Reserve
// ---------------------------------------------------------------------------

TEST(SharedBufferReserve, ReserveGrowsTheCapacityWithoutTouchingTheSize)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    SharedBuffer* reserved = sb->Reserve(64);
    ASSERT_NE(nullptr, reserved);
    EXPECT_EQ(64u, reserved->GetCapacity());
    EXPECT_EQ(8u, reserved->GetSize());
    EXPECT_TRUE(HasPattern(reserved->GetData(), 8));

    reserved->Release();
}

TEST(SharedBufferReserve, ReserveThatAsksForLessThanThereIs)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    SharedBuffer* reserved = sb->Reserve(8);
    ASSERT_NE(nullptr, reserved);
    EXPECT_EQ(8u, reserved->GetCapacity());
    EXPECT_EQ(8u, reserved->GetSize());     // the size comes down with it
    EXPECT_TRUE(HasPattern(reserved->GetData(), 8));

    reserved->Release();
}

TEST(SharedBufferReserve, AReserveThatAsksForWhatTheSizeAlreadyIs)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);

    SharedBuffer* bigger = sb->Reserve(64);
    ASSERT_NE(nullptr, bigger);
    ASSERT_EQ(64u, bigger->GetCapacity());

    // asking for no more room than the size is a request that may be
    // answered with nothing: the room stays where it is
    SharedBuffer* same = bigger->Reserve(8);
    EXPECT_EQ(bigger, same);
    EXPECT_EQ(64u, same->GetCapacity());
    EXPECT_EQ(8u, same->GetSize());

    same->Release();
}

TEST(SharedBufferReserve, ReserveWhenSomebodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);

    sb->AddRef();
    SharedBuffer* reserved = sb->Reserve(64);
    ASSERT_NE(nullptr, reserved);
    EXPECT_NE(sb, reserved);
    EXPECT_TRUE(reserved->OnlyOwner());
    EXPECT_EQ(64u, reserved->GetCapacity());

    // room is what was asked for; the size is the size it was, whether the
    // buffer was copied or not
    EXPECT_EQ(8u, reserved->GetSize());
    EXPECT_TRUE(HasPattern(reserved->GetData(), 8));

    sb->Release();
    reserved->Release();
}

TEST(SharedBufferReserve, ReserveForLessThanThereIsWhenSomebodyElseHasIt)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    sb->AddRef();
    SharedBuffer* reserved = sb->Reserve(8);
    ASSERT_NE(nullptr, reserved);
    EXPECT_EQ(8u, reserved->GetCapacity());
    EXPECT_EQ(8u, reserved->GetSize());
    EXPECT_TRUE(HasPattern(reserved->GetData(), 8));

    sb->Release();
    reserved->Release();
}

// ---------------------------------------------------------------------------
// SetSize
// ---------------------------------------------------------------------------

TEST(SharedBufferSetSize, WhatSetSizeDoesAndDoesNotDo)
{
    SharedBuffer* sb = SharedBuffer::Alloc(64);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 64);

    EXPECT_EQ(16u, sb->SetSize(16));
    EXPECT_EQ(16u, sb->GetSize());
    EXPECT_EQ(64u, sb->GetCapacity());      // room is not what SetSize moves

    EXPECT_EQ(64u, sb->SetSize(64));

    // more than there is room for is refused, and the size stays
    EXPECT_EQ(0u, sb->SetSize(65));
    EXPECT_EQ(64u, sb->GetSize());

    // and no size at all is not one it will set
    EXPECT_EQ(0u, sb->SetSize(0));
    EXPECT_EQ(64u, sb->GetSize());

    EXPECT_TRUE(HasPattern(sb->GetData(), 64));

    sb->Release();
}

// ---------------------------------------------------------------------------
// what a String sees of it: Reserve is the way in
// ---------------------------------------------------------------------------

TEST(SharedBufferString, ReserveOnAStringThatSharesItsBytes)
{
    String a("abc");
    String b(a);                            // the bytes are shared now
    ASSERT_EQ(3, a.GetByteLength());
    ASSERT_EQ(3, b.GetByteLength());

    ASSERT_EQ(NOERROR, b.Reserve(100));

    EXPECT_EQ(100u, b.GetCapacity());
    // asking for room is not asking for length: the bytes are still three,
    // and the room beyond them is nobody's
    EXPECT_EQ(3, b.GetByteLength());
    EXPECT_STREQ("abc", b.string());

    // and a did not see any of it
    EXPECT_STREQ("abc", a.string());
    EXPECT_EQ(3, a.GetByteLength());
}

TEST(SharedBufferString, WhatIsWrittenInTheRoomThatWasAskedFor)
{
    String a("abc");
    String b(a);
    ASSERT_EQ(NOERROR, b.Reserve(100));

    b += "defgh";                           // well inside the room
    EXPECT_STREQ("abcdefgh", b.string());
    EXPECT_EQ(8, b.GetByteLength());
    EXPECT_STREQ("abc", a.string());
}

// ---------------------------------------------------------------------------
// a model of what the buffer says, walked at random
// ---------------------------------------------------------------------------

namespace {

uint64_t NextSeed(uint64_t seed)
{
    return seed * 6364136223846793005ULL + 1442695040888963407ULL;
}

} // namespace

TEST(SharedBufferRandom, WhatTheBufferSaysIsWhatAModelSays)
{
    uint64_t seed = 0x2545F4914F6CDD1DULL;
    const char* fromEnv = getenv("SHAREDBUFFER_SEED");
    if ((nullptr != fromEnv) && ('\0' != fromEnv[0])) {
        seed = strtoull(fromEnv, nullptr, 0);
    }
    printf("SharedBufferRandom seed = %llu (SHAREDBUFFER_SEED to run it again)\n",
           (unsigned long long)seed);

    SharedBuffer* sb = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, sb);
    FillPattern(sb->GetData(), 8);
    std::vector<unsigned char> model(8);
    for (size_t i = 0;  i < 8;  i++) {
        model[i] = ByteAt(i);
    }

    // whatever the buffer grows by is filled in again, so that the whole of
    // it can be asked about at every step
    auto GrowAndFill = [&](size_t from, size_t to) {
        unsigned char* b = static_cast<unsigned char*>(sb->GetData());
        model.resize(to);
        for (size_t i = from;  i < to;  i++) {
            b[i] = ByteAt(i);
            model[i] = ByteAt(i);
        }
    };

    const int kSteps = 3000;
    for (int step = 0;  step < kSteps;  step++) {
        seed = NextSeed(seed);
        unsigned op = (unsigned)((seed >> 33) % 6u);
        seed = NextSeed(seed);
        size_t n = (size_t)((seed >> 33) % 200u);

        SharedBuffer* before = sb;
        SharedBuffer* after = before;

        switch (op) {
            case 0: {   // SetSize, inside the room there is
                size_t want = n % (before->GetCapacity() + 1);
                size_t got = before->SetSize(want);
                if (0 == want) {
                    EXPECT_EQ(0u, got);     // zero is not a size it will set
                }
                else {
                    ASSERT_EQ(want, got) << "step " << step;
                    if (want > model.size()) {
                        GrowAndFill(model.size(), want);
                    }
                    else {
                        model.resize(want);
                    }
                }
                after = before;
                break;
            }
            case 1: {   // Edit: ours alone, so nothing is copied
                after = before->Edit();
                ASSERT_NE(nullptr, after) << "step " << step;
                EXPECT_EQ(before, after);
                model.resize(after->GetSize());     // capacity is not copied
                break;
            }
            case 2: {   // EditResize
                after = before->EditResize(n);
                ASSERT_NE(nullptr, after) << "step " << step;
                sb = after;
                if (n > model.size()) {
                    GrowAndFill(model.size(), n);
                }
                else {
                    model.resize(n);
                }
                break;
            }
            case 3: {   // Reserve
                after = before->Reserve(n);
                ASSERT_NE(nullptr, after) << "step " << step;
                sb = after;
                // asking for room never takes the size up, and takes it down
                // only as far as the room goes
                if (n < model.size()) {
                    model.resize(n);
                }
                break;
            }
            case 4: {   // Reset: the content is gone
                after = before->Reset(n);
                ASSERT_NE(nullptr, after) << "step " << step;
                sb = after;
                model.clear();
                GrowAndFill(0, n);
                break;
            }
            case 5: {   // a copy of what there is, taken and given back
                SharedBuffer* copy = before->Edit();
                ASSERT_NE(nullptr, copy) << "step " << step;
                EXPECT_EQ(before, copy);
                EXPECT_EQ(before->GetSize(), copy->GetSize());
                EXPECT_TRUE(HasPattern(copy->GetData(), copy->GetSize()));
                // when the buffer is ours alone Edit() hands back that very
                // buffer, which is not a reference of its own to give up
                if (copy != before) {
                    copy->Release();
                }
                after = before;
                break;
            }
        }

        sb = after;

        // whatever the step was, these are what a buffer always says
        ASSERT_EQ(sb, SharedBuffer::GetBufferFromData(sb->GetData())) << "step " << step;
        ASSERT_EQ(sb->GetSize(), SharedBuffer::GetSizeFromData(sb->GetData()))
                << "step " << step;
        ASSERT_LE(sb->GetSize(), sb->GetCapacity()) << "step " << step;
        ASSERT_EQ(model.size(), sb->GetSize())
                << "step " << step << " op " << op << " n " << n;
        ASSERT_EQ(sb->GetSize(), FirstDifference(sb->GetData(), sb->GetSize()))
                << "step " << step << " op " << op << " n " << n
                << " size " << sb->GetSize() << " capacity " << sb->GetCapacity();
        ASSERT_TRUE(sb->OnlyOwner()) << "step " << step;
    }

    sb->Release();
}

// the same walk, but with somebody else holding the bytes all the way
// through: every step is then a copy, and the original must not see any of it
TEST(SharedBufferRandom, WhatACopyMadeWhileSomebodyElseHasItSays)
{
    uint64_t seed = 0x9E3779B97F4A7C15ULL;
    const char* fromEnv = getenv("SHAREDBUFFER_SEED");
    if ((nullptr != fromEnv) && ('\0' != fromEnv[0])) {
        seed = strtoull(fromEnv, nullptr, 0) ^ 0x5A5A5A5A5A5A5A5AULL;
    }
    printf("SharedBufferRandom (shared) seed = %llu\n", (unsigned long long)seed);

    SharedBuffer* shared = SharedBuffer::Alloc(8);
    ASSERT_NE(nullptr, shared);
    FillPattern(shared->GetData(), 8);

    std::vector<unsigned char> model(8);
    for (size_t i = 0;  i < 8;  i++) {
        model[i] = ByteAt(i);
    }

    shared->AddRef();           // the somebody else, for the whole of the walk

    // and ours is a copy of it from the very first step on
    SharedBuffer* mine = shared->Edit();
    ASSERT_NE(nullptr, mine);
    ASSERT_NE(shared, mine);
    ASSERT_TRUE(mine->OnlyOwner());

    auto GrowMine = [&](size_t from, size_t to) {
        unsigned char* b = static_cast<unsigned char*>(mine->GetData());
        model.resize(to);
        for (size_t i = from;  i < to;  i++) {
            b[i] = ByteAt(i);
            model[i] = ByteAt(i);
        }
    };

    const int kSteps = 2000;
    for (int step = 0;  step < kSteps;  step++) {
        seed = NextSeed(seed);
        unsigned op = (unsigned)((seed >> 33) % 5u);
        seed = NextSeed(seed);
        size_t n = (size_t)((seed >> 33) % 200u);

        // every step but the one that only sets the size is gone through
        // while somebody else is holding the bytes too, which is the case
        // that is answered with a copy
        SharedBuffer* before = mine;
        size_t sizeBefore = model.size();
        SharedBuffer* copy;

        if (4 == op) {
            size_t want = n % (before->GetCapacity() + 1);
            size_t got = before->SetSize(want);
            if (0 == want) {
                EXPECT_EQ(0u, got);
            }
            else {
                ASSERT_EQ(want, got) << "step " << step;
                if (want > model.size()) {
                    GrowMine(model.size(), want);
                }
                else {
                    model.resize(want);
                }
            }
            copy = before;
        }
        else {
            before->AddRef();           // somebody else is looking at it
            switch (op) {
                case 0:
                    copy = before->Edit();          // size is kept, room is not
                    model.resize(sizeBefore);
                    break;
                case 1:
                    copy = before->EditResize(n);
                    break;
                case 2:
                    copy = before->Reserve(n);
                    break;
                default:
                    copy = before->Reset(n);
                    break;
            }
            ASSERT_NE(nullptr, copy) << "step " << step << " op " << op;

            // what was copied was copied, and the buffer it was copied from
            // says what it said - no operation of these touches it
            ASSERT_EQ(sizeBefore, before->GetSize())
                    << "step " << step << " op " << op;
            ASSERT_EQ(sizeBefore, FirstDifference(before->GetData(), sizeBefore))
                    << "step " << step << " op " << op;
            before->Release();          // they are done looking

            // what the copy says is what the model says
            mine = copy;
            switch (op) {
                case 0:
                    model.resize(sizeBefore);
                    break;
                case 1:
                    if (n > sizeBefore) {
                        GrowMine(sizeBefore, n);
                    }
                    else {
                        model.resize(n);
                    }
                    break;
                case 2:
                    if (n < sizeBefore) {
                        model.resize(n);        // room asked for is not taken
                    }
                    break;
                default:
                    model.clear();
                    GrowMine(0, n);
                    break;
            }
        }

        ASSERT_NE(nullptr, copy) << "step " << step << " op " << op;
        EXPECT_NE(shared, copy) << "step " << step << " op " << op;
        mine = copy;

        ASSERT_TRUE(mine->OnlyOwner()) << "step " << step << " op " << op;
        ASSERT_LE(mine->GetSize(), mine->GetCapacity()) << "step " << step;
        ASSERT_EQ(model.size(), mine->GetSize())
                << "step " << step << " op " << op << " n " << n;
        ASSERT_EQ(mine->GetSize(), FirstDifference(mine->GetData(), mine->GetSize()))
                << "step " << step << " op " << op << " n " << n;

        // and the bytes somebody else is holding are the bytes they were:
        // theirs is the one reference that is left on the original, and no
        // copy anybody took has touched it
        ASSERT_EQ(8u, shared->GetSize()) << "step " << step;
        ASSERT_TRUE(HasPattern(shared->GetData(), 8)) << "step " << step;
        ASSERT_TRUE(shared->OnlyOwner()) << "step " << step;
    }

    mine->Release();
    shared->Release();
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
