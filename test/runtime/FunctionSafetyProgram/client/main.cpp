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

#include "como.demo.CFoo.h"
#include "como.demo.IFoo.h"
#include "como.demo.IBar.h"
#include "como.demo.CFooBar.h"
#include "FooBarDemo.h"
#include <comoapi.h>
#include <comosp.h>
#include <comoobj.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include <gtest/gtest.h>
#include <ComoContext.h>
#include <MemPool.h>

using namespace como;

using como::demo::CFoo;
using como::demo::IFoo;
using como::demo::IBar;
using como::demo::CFooBar;
using como::demo::IID_IFoo;
using como::demo::IID_IBar;


//=========================================================================
// What a memory area is made of in this test
//=========================================================================
//
// Every object the component makes for a memory area is asked for through the
// two functions handed to ComoContext::SetGctxMemFun: one piece of the size of
// the coclass, asked for once per object, and given back when the last
// reference to the object is let go of. What the functions answer with decides
// where the objects of that area live.
//
// Here they answer out of a CMemPool: one pool per area, each carved out of a
// buffer this test owns, with a few bytes either side of the block that nothing
// may write. That buys three things a plain malloc cannot give:
//
//   - the pool is asked for one size only, so an object is a whole unit and
//     nothing beside it is touched - which the bytes either side of the block
//     are here to say out loud;
//   - it refuses rather than grow, so the refusal can be seen: what happens to
//     an object nobody could find room for is a path worth asking about;
//   - every piece handed out and given back can be counted, which is what lets
//     a test say an area handed back exactly what it took, including on the
//     paths that ended in a failure.
//
namespace {

// The areas this test asks for. The numbers only have to agree with what the
// test itself asks for: they are handed to the two functions below and nothing
// else reads them.
constexpr Short kObjectsArea = 1;   // enough units for anything ordinary
constexpr Short kOtherArea   = 2;   // a second area, with a pool of its own
constexpr Short kTinyArea    = 7;   // one unit: watch it refuse the second

constexpr size_t kAreaUnitCount = 64;
constexpr size_t kOtherUnitCount = 8;
constexpr size_t kTinyUnitCount = 1;

// The bytes either side of a block, and what they are filled with. Anything
// written outside a unit writes over one of these, and that is the whole point
// of keeping them.
constexpr size_t kGuardBytes = 32;
constexpr char   kLeadCanary = (char)0xA5;
constexpr char   kTrailCanary = (char)0x5A;

constexpr Short kMaxArea = 8;

/**
 * The pieces one memory area hands out. The buffer is made here and given to
 * the CMemPool to cut into units, so that where it begins and ends is known to
 * this test and not only to the pool: that is what lets a test say of an object
 * that it stands inside the area it was made in.
 */
class AreaPool
{
public:
    AreaPool(
        /* [in] */ size_t unitNum,
        /* [in] */ size_t unitSize)
        : mBlockSize(CMemPool::GetBlockSize(unitNum, unitSize))
        , mBytes(new char[kGuardBytes + mBlockSize + kGuardBytes])
        , mLead(mBytes.get())
        , mBlock(mLead + kGuardBytes)
        , mTrail(mBlock + mBlockSize)
        , mUnitSize(unitSize)
        , mPool(mBlock, unitNum, unitSize)
        , mHandedOut(0)
        , mGivenBack(0)
        , mRefused(0)
        , mLargestAsked(0)
    {
        memset(mLead, kLeadCanary, kGuardBytes);
        memset(mTrail, kTrailCanary, kGuardBytes);
    }

    void* Alloc(
        /* [in] */ size_t size)
    {
        /**
         * Nothing is reached for outside the units: the whole point of putting
         * an area in a pool is that what it has is all it has. A request it
         * cannot answer - too wide for a unit, or a unit none is left of - is
         * refused and counted, and what is made of a refusal is the failure the
         * component answers with, not an object standing somewhere else.
         *
         * Before the pools are made - which is when the size of an object is
         * learned - nothing is refused, because nothing has been shaped yet.
         */
        void* p = mPool.Alloc(size, MUST_USE_MEM_POOL);
        if (nullptr == p) {
            mRefused.fetch_add(1);
            return nullptr;
        }

        mHandedOut.fetch_add(1);
        {
            std::lock_guard<std::mutex> lock(mLock);
            if (size > mLargestAsked) {
                mLargestAsked = size;
            }
            bool known = false;
            for (size_t asked : mSizesAsked) {
                if (asked == size) {
                    known = true;
                    break;
                }
            }
            if (! known) {
                mSizesAsked.push_back(size);
            }
        }
        return p;
    }

    void Free(
        /* [in] */ void* p)
    {
        if (mPool.CheckExist(p)) {
            mGivenBack.fetch_add(1);
            mPool.Free(p);
            return;
        }

        free(p);        // It came from malloc: the pool has nothing to take back.
    }

    /**
     * Whether the address lies inside the block of this area. Every part of an
     * object stands inside the piece its unit was cut from, so this is how a
     * test says the object is made of this area's memory and not of something
     * the allocator handed out beside it.
     */
    Boolean Owns(
        /* [in] */ const void* p) const
    {
        const char* address = static_cast<const char*>(p);
        return (address >= mBlock) && (address < mTrail);
    }

    Boolean CanariesIntact() const
    {
        Boolean intact = true;
        for (size_t i = 0;  i < kGuardBytes;  i++) {
            if (mLead[i] != kLeadCanary) {
                intact = false;
            }
            if (mTrail[i] != kTrailCanary) {
                intact = false;
            }
        }
        return intact;
    }

    Long HandedOut() const
    {
        return mHandedOut.load();
    }

    Long GivenBack() const
    {
        return mGivenBack.load();
    }

    Long Refused() const
    {
        return mRefused.load();
    }

    Long Live() const
    {
        return mHandedOut.load() - mGivenBack.load();
    }

    size_t UnitSize() const
    {
        return mUnitSize;
    }

    size_t SizeAskedCount() const
    {
        std::lock_guard<std::mutex> lock(mLock);
        return mSizesAsked.size();
    }

    size_t LargestAsked() const
    {
        std::lock_guard<std::mutex> lock(mLock);
        return mLargestAsked;
    }

private:
    const size_t        mBlockSize;
    const std::unique_ptr<char[]>   mBytes;
    char*const          mLead;
    char*const          mBlock;
    char*const          mTrail;
    const size_t        mUnitSize;
    CMemPool            mPool;

    std::atomic<Long>   mHandedOut;
    std::atomic<Long>   mGivenBack;
    std::atomic<Long>   mRefused;

    mutable std::mutex  mLock;
    size_t              mLargestAsked;
    std::vector<size_t> mSizesAsked;
};

AreaPool*   gAreaPools[kMaxArea + 1] = { nullptr };

// What the objects of this component measure, learned before any pool exists.
std::atomic<size_t> gObservedSize(0);

/**
 * Nothing is built by area nor unit a moment before it is asked for, so the two
 * functions below hand one out only once main has made the pools - and until
 * then everything is served by malloc, which is exactly what the size of an
 * object is learned from.
 */
AreaPool* AreaPoolFor(
    /* [in] */ Short iMemArea)
{
    if ((iMemArea < 0) || (iMemArea > kMaxArea)) {
        return nullptr;
    }
    return gAreaPools[iMemArea];
}

} // namespace


//=========================================================================
// The three cases this test had before. Nothing of them is changed.
//=========================================================================

TEST(TestFunctionSafetyProgram, testNewInMemArea)
{
    InterfaceID iid = InterfaceIDfromNameWithMemArea("como::demo::IBar", 1);
    AutoPtr<IBar> bar;
    ECode ec = CFooBar::New(iid, (IInterface**)&bar);
    EXPECT_EQ(ec, NOERROR);
    bar->Bar(String("testNewInMemArea: Tongji University"));
}

TEST(TestFunctionSafetyProgram, testNewInMemAreaWithIID)
{
    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, 1);
    AutoPtr<IBar> bar;
    ECode ec = CFooBar::New(iid, (IInterface**)&bar);
    EXPECT_EQ(ec, NOERROR);
    bar->Bar(String("testNewInMemAreaWithIID: Tongji University"));
}

TEST(TestFunctionSafetyProgram, testGetChecksum)
{
    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, 1);
    AutoPtr<IBar> bar;
    ECode ec = CFooBar::New(iid, (IInterface**)&bar);
    EXPECT_EQ(ec, NOERROR);

    Long lastChecksum, currentChecksum;
    IComoFunctionSafetyObject *icfso = IComoFunctionSafetyObject::Probe(bar);
    EXPECT_NE(nullptr, icfso);

    icfso->GetChecksum(lastChecksum, currentChecksum);
    EXPECT_EQ(lastChecksum, 0);

    icfso->GetChecksum(lastChecksum, currentChecksum);
    EXPECT_EQ(lastChecksum, currentChecksum);
}


//=========================================================================
// What the pool buys, and what it asks
//=========================================================================

// An object made in an area is made out of that area's own units: it stands
// inside the buffer, one whole unit of it was asked for, and nothing beside it
// was written.
TEST(FunctionSafetyInMemPool, AnObjectIsMadeOfTheMemoryOfItsOwnArea)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long handedOut = area->HandedOut();
    const Long refused = area->Refused();

    AutoPtr<IBar> bar;
    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    ECode ec = CFooBar::New(iid, (IInterface**)&bar);
    ASSERT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, bar.Get());

    EXPECT_TRUE(area->Owns(bar.Get()));
    EXPECT_EQ(handedOut + 1, area->HandedOut());
    EXPECT_EQ(refused, area->Refused());
    EXPECT_TRUE(area->CanariesIntact());

    // The other interface of the same object is the same object, so it stands
    // in the same piece.
    AutoPtr<IFoo> foo = IFoo::Probe(bar);
    ASSERT_NE(nullptr, foo.Get());
    EXPECT_TRUE(area->Owns(foo.Get()));
}

// What taking an object apart gives back: the last reference going away hands
// the unit back to the area, and nothing is left held.
TEST(FunctionSafetyInMemPool, LettingTheLastReferenceGoGivesTheUnitBack)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long handedOut = area->HandedOut();
    const Long givenBack = area->GivenBack();
    const Long live = area->Live();

    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    {
        AutoPtr<IBar> bar;
        ECode ec = CFooBar::New(iid, (IInterface**)&bar);
        ASSERT_EQ(NOERROR, ec);
        EXPECT_EQ(handedOut + 1, area->HandedOut());
        EXPECT_EQ(live + 1, area->Live());
        EXPECT_EQ(givenBack, area->GivenBack());
    }

    EXPECT_EQ(handedOut + 1, area->GivenBack());
    EXPECT_EQ(live, area->Live());
    EXPECT_TRUE(area->CanariesIntact());
}

// A unit that has come back is the unit asked for next, so making and letting
// go of the same object over and over does not walk through the area: it stands
// on the one piece.
TEST(FunctionSafetyInMemPool, ThePieceGivenBackIsThePieceAskedForNext)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    void* first = nullptr;

    for (Integer round = 0;  round < 3;  round++) {
        AutoPtr<IBar> bar;
        ECode ec = CFooBar::New(iid, (IInterface**)&bar);
        ASSERT_EQ(NOERROR, ec);
        if (0 == round) {
            first = bar.Get();
        }
        else {
            EXPECT_EQ(first, (void*)bar.Get());
        }
    }

    EXPECT_TRUE(area->CanariesIntact());
}

// Many objects through one area, one at a time. Every one of them is meant to
// come out of the units and every one is meant to go back: nothing is added up
// against the area, and neither edge of its block is written.
TEST(FunctionSafetyInMemPool, AThousandObjectsLeaveNothingHeldAgainstTheArea)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long handedOut = area->HandedOut();
    const Long givenBack = area->GivenBack();
    const Long refused = area->Refused();

    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    for (Integer i = 0;  i < 1000;  i++) {
        AutoPtr<IBar> bar;
        ECode ec = CFooBar::New(iid, (IInterface**)&bar);
        ASSERT_EQ(NOERROR, ec);
        ASSERT_TRUE(area->Owns(bar.Get()));
    }

    EXPECT_EQ(handedOut + 1000, area->HandedOut());
    EXPECT_EQ(givenBack + 1000, area->GivenBack());
    EXPECT_EQ(refused, area->Refused());
    EXPECT_TRUE(area->CanariesIntact());
}

// Another coclass, another size perhaps, and the same area has to answer for it
// just as well.
TEST(FunctionSafetyInMemPool, TheOtherCoclassOfTheSameAreaComesOutOfItToo)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long refused = area->Refused();

    AutoPtr<IFoo> foo;
    InterfaceID iid = InterfaceIDWithMemArea(IID_IFoo, kObjectsArea);
    ECode ec = CFoo::New(iid, (IInterface**)&foo);
    ASSERT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, foo.Get());

    EXPECT_TRUE(area->Owns(foo.Get()));
    EXPECT_EQ(refused, area->Refused());

    EXPECT_EQ(NOERROR, foo->Foo(7));
    EXPECT_TRUE(area->CanariesIntact());
}

// An area of one unit cannot serve two objects at once. What an object nobody
// could find room for is answered with is a failure and nothing - never an
// object whose unit is not there.
TEST(FunctionSafetyInMemPool, AnAreaThatHasNoUnitLeftRefusesTheObject)
{
    AreaPool* area = AreaPoolFor(kTinyArea);
    ASSERT_NE(nullptr, area);

    const Long handedOut = area->HandedOut();

    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kTinyArea);

    AutoPtr<IBar> first;
    ASSERT_EQ(NOERROR, CFooBar::New(iid, (IInterface**)&first));
    EXPECT_EQ(handedOut + 1, area->HandedOut());

    AutoPtr<IBar> second;
    ECode ec = CFooBar::New(iid, (IInterface**)&second);
    EXPECT_EQ(E_OUT_OF_MEMORY_ERROR, ec);
    EXPECT_EQ(nullptr, second.Get());
    EXPECT_EQ(handedOut + 1, area->HandedOut());   // nothing was taken for it

    // Giving one back is what makes room for the next: the unit the refusal
    // was about was held, not lost.
    first = nullptr;
    EXPECT_EQ(0, area->Live());

    AutoPtr<IBar> third;
    ASSERT_EQ(NOERROR, CFooBar::New(iid, (IInterface**)&third));
    EXPECT_TRUE(area->Owns(third.Get()));
    EXPECT_TRUE(area->CanariesIntact());
}

// The path that ends badly: an interface the coclass does not have. What is
// asked of it is that the piece taken for the object comes back with the
// refusal - an object that never was is not a reason to hold on to a unit.
TEST(FunctionSafetyInMemPool, ARefusalGivesBackThePieceItWasGiven)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long live = area->Live();

    InterfaceID iid = InterfaceIDfromNameWithMemArea(
                                        "como::demo::INotThere", kObjectsArea);
    AutoPtr<IInterface> nothing;
    ECode ec = CFooBar::New(iid, (IInterface**)&nothing);

    EXPECT_EQ(E_INTERFACE_NOT_FOUND_EXCEPTION, ec);
    EXPECT_EQ(nullptr, nothing.Get());
    EXPECT_EQ(live, area->Live());
    EXPECT_TRUE(area->CanariesIntact());
}

// Two areas are two pools: what one hands out cannot belong to the other.
TEST(FunctionSafetyInMemPool, TwoAreasKeepTheirOwnMemory)
{
    AreaPool* objects = AreaPoolFor(kObjectsArea);
    AreaPool* other = AreaPoolFor(kOtherArea);
    ASSERT_NE(nullptr, objects);
    ASSERT_NE(nullptr, other);

    AutoPtr<IBar> bar;
    InterfaceID barIid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    ASSERT_EQ(NOERROR, CFooBar::New(barIid, (IInterface**)&bar));

    AutoPtr<IBar> otherBar;
    InterfaceID otherIid = InterfaceIDWithMemArea(IID_IBar, kOtherArea);
    ASSERT_EQ(NOERROR, CFooBar::New(otherIid, (IInterface**)&otherBar));

    EXPECT_TRUE(objects->Owns(bar.Get()));
    EXPECT_FALSE(other->Owns(bar.Get()));
    EXPECT_TRUE(other->Owns(otherBar.Get()));
    EXPECT_FALSE(objects->Owns(otherBar.Get()));

    EXPECT_TRUE(objects->CanariesIntact());
    EXPECT_TRUE(other->CanariesIntact());
}

// Several hands in the one area at once. The pool locks, so what this asks is
// whether the counting agrees afterwards: every piece taken came back, and no
// piece was handed out twice.
TEST(FunctionSafetyInMemPool, SeveralThreadsShareOneAreaAndLeaveItWhole)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long handedOut = area->HandedOut();
    const Long refused = area->Refused();

    std::atomic<Long> made(0);
    std::vector<std::thread> workers;

    for (Integer t = 0;  t < 4;  t++) {
        workers.emplace_back([area, &made] () {
            InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
            for (Integer i = 0;  i < 250;  i++) {
                AutoPtr<IBar> bar;
                ECode ec = CFooBar::New(iid, (IInterface**)&bar);
                EXPECT_EQ(NOERROR, ec);
                if (nullptr != bar) {
                    EXPECT_TRUE(area->Owns(bar.Get()));
                    made.fetch_add(1);
                }
            }
        });
    }

    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(1000, made.load());
    EXPECT_EQ(handedOut + 1000, area->HandedOut());
    EXPECT_EQ(handedOut + 1000, area->GivenBack());
    EXPECT_EQ(refused, area->Refused());
    EXPECT_TRUE(area->CanariesIntact());
}

// The sizes the objects are asked for. There are as many of them as there are
// coclasses made in this area - one apiece - and every one of them is a size a
// unit was shaped to hold. A third size, or one too wide for a unit, would mean
// some object was made of memory this area did not give.
TEST(FunctionSafetyInMemPool, WhatEveryObjectWasAskedForIsASizeOfOneUnit)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    AutoPtr<IBar> bar;
    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    ASSERT_EQ(NOERROR, CFooBar::New(iid, (IInterface**)&bar));

    EXPECT_LE(1u, area->SizeAskedCount());
    EXPECT_GE(2u, area->SizeAskedCount());
    EXPECT_GE(area->UnitSize(), area->LargestAsked());
    EXPECT_EQ(0, area->Refused());
}

// A checksum taken over an object that stands in a unit of the pool. Asking
// again answers the same: nothing beside it in the unit - which is what the
// pool handed out before and will hand out after - is part of what it is taken
// over.
TEST(FunctionSafetyInMemPool, TheChecksumStandsOverTheObjectInItsUnit)
{
    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    AutoPtr<IBar> bar;
    ASSERT_EQ(NOERROR, CFooBar::New(iid, (IInterface**)&bar));

    IComoFunctionSafetyObject* icfso = IComoFunctionSafetyObject::Probe(bar);
    ASSERT_NE(nullptr, icfso);

    Long lastChecksum, currentChecksum;
    ASSERT_EQ(NOERROR, icfso->GetChecksum(lastChecksum, currentChecksum));
    const Long first = currentChecksum;

    // Calls that ask the object nothing about itself leave it standing.
    ASSERT_EQ(NOERROR, bar->Bar(String("nothing that changes")));
    ASSERT_EQ(NOERROR, icfso->GetChecksum(lastChecksum, currentChecksum));
    EXPECT_EQ(first, currentChecksum);

    AutoPtr<IFoo> foo = IFoo::Probe(bar);
    ASSERT_NE(nullptr, foo.Get());
    ASSERT_EQ(NOERROR, foo->Foo(20261012));
    ASSERT_EQ(NOERROR, icfso->GetChecksum(lastChecksum, currentChecksum));
    EXPECT_EQ(first, currentChecksum);
    EXPECT_EQ(first, lastChecksum);
}

// The second way in: the coclass that takes a number to be made with.
TEST(FunctionSafetyInMemPool, TheOtherConstructorComesOutOfTheAreaToo)
{
    AreaPool* area = AreaPoolFor(kObjectsArea);
    ASSERT_NE(nullptr, area);

    const Long refused = area->Refused();

    AutoPtr<IBar> bar;
    InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
    ECode ec = CFooBar::New(20261012, iid, (IInterface**)&bar);
    ASSERT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, bar.Get());

    EXPECT_TRUE(area->Owns(bar.Get()));
    EXPECT_EQ(refused, area->Refused());
    EXPECT_TRUE(area->CanariesIntact());
}


//=========================================================================
// What a CMemPool itself is asked here, apart from the objects
//=========================================================================

// A piece too wide for a unit is nobody's to hand out. It may answer nothing at
// all when it is asked to keep to the pool, and it may reach outside only when
// it has been told it may - and if it does, what came from outside has to be
// given back where it came from.
TEST(FunctionSafetyMemPool, APieceWiderThanAUnitIsAnsweredForOrRefused)
{
    const size_t unitSize = 64;
    const size_t unitNum = 2;
    const size_t need = CMemPool::GetBlockSize(unitNum, unitSize);
    ASSERT_NE(0u, need);

    std::unique_ptr<char[]> bytes(new char[kGuardBytes + need + kGuardBytes]);
    char*const lead = bytes.get();
    char*const block = lead + kGuardBytes;
    char*const trail = block + need;
    memset(lead, kLeadCanary, kGuardBytes);
    memset(trail, kTrailCanary, kGuardBytes);

    CMemPool pool(block, unitNum, unitSize);

    // Asked to keep to the pool, a piece no unit of it holds is refused.
    EXPECT_EQ(nullptr, pool.Alloc(unitSize + 1, MUST_USE_MEM_POOL));

    // Allowed to reach outside, it does - and says so by answering with memory
    // that stands outside the block it was given.
    void* elsewhere = pool.Alloc(unitSize + 1, TRY_TO_USE_MEM_POOL);
    EXPECT_NE(nullptr, elsewhere);
    EXPECT_FALSE(((char*)elsewhere >= block) && ((char*)elsewhere < trail));

    pool.Free(elsewhere);       // What came from outside goes back outside.

    for (size_t i = 0;  i < kGuardBytes;  i++) {
        EXPECT_EQ(kLeadCanary, lead[i]);
        EXPECT_EQ(kTrailCanary, trail[i]);
    }
}

// Giving a piece back twice is not a second unit gained: the second one changes
// nothing about what the pool has.
TEST(FunctionSafetyMemPool, GivingBackTwiceIsNotGivingBackTwoPieces)
{
    const size_t unitSize = 48;
    const size_t unitNum = 3;
    const size_t need = CMemPool::GetBlockSize(unitNum, unitSize);
    ASSERT_NE(0u, need);

    std::unique_ptr<char[]> bytes(new char[kGuardBytes + need + kGuardBytes]);
    char*const block = bytes.get() + kGuardBytes;
    CMemPool pool(block, unitNum, unitSize);

    EXPECT_FALSE(pool.CheckFull());

    void* pieces[3];
    for (size_t i = 0;  i < unitNum;  i++) {
        pieces[i] = pool.Alloc(unitSize, MUST_USE_MEM_POOL);
        EXPECT_NE(nullptr, pieces[i]);
    }

    EXPECT_TRUE(pool.CheckFull());
    EXPECT_EQ(nullptr, pool.Alloc(unitSize, MUST_USE_MEM_POOL));

    pool.Free(pieces[0]);
    pool.Free(pieces[0]);       // The second asking of forgiveness for one.
    EXPECT_FALSE(pool.CheckFull());

    void* again = pool.Alloc(unitSize, MUST_USE_MEM_POOL);
    EXPECT_NE(nullptr, again);
    EXPECT_EQ(nullptr, pool.Alloc(unitSize, MUST_USE_MEM_POOL));

    pool.Free(pieces[1]);
    pool.Free(pieces[2]);
    pool.Free(again);
    EXPECT_FALSE(pool.CheckFull());
}

// What a unit takes is more than what it hands out: the same answer whoever
// measures it, which is what keeps a piece the right size for what was asked
// for standing where a pointer may stand.
TEST(FunctionSafetyMemPool, WhatAUnitTakesIsWorkedOutTheSameWayEverywhere)
{
    EXPECT_EQ(CMemPool::GetBlockSize(4, 64),
              4 * CMemPool::GetUnitStride(64));
    EXPECT_GE(CMemPool::GetUnitStride(64), 64 + 2 * sizeof(void*));
    EXPECT_EQ(0u, CMemPool::GetUnitStride(0) % sizeof(void*));
    EXPECT_EQ(0u, CMemPool::GetBlockSize(0, 64));
}


static void *area_malloc(Short iMemArea, size_t size)
{
    // Before the pools are made there is nothing to answer out of, and that is
    // when the size of an object is learned: it is asked for here and remembered.
    size_t seen = gObservedSize.load();
    while (size > seen) {
        if (gObservedSize.compare_exchange_weak(seen, size)) {
            break;
        }
    }

    AreaPool *area = AreaPoolFor(iMemArea);
    if (nullptr == area) {
        return malloc(size);
    }

    return area->Alloc(size);
}

static void area_free(Short iMemArea, const void *ptr)
{
    AreaPool *area = AreaPoolFor(iMemArea);
    if (nullptr == area) {
        free((void*)ptr);
        return;
    }

    area->Free((void*)ptr);
}

// What size a piece is asked for is not written in this test: it is the size of
// the coclass as it was generated, and only the asking of it says what it is.
// One of each coclass is made before any pool exists, which is when everything
// is still served by malloc, and the largest answer is what a unit is made to
// hold.
static size_t LearnObjectSize()
{
    {
        AutoPtr<IBar> bar;
        InterfaceID iid = InterfaceIDWithMemArea(IID_IBar, kObjectsArea);
        if (FAILED(CFooBar::New(iid, (IInterface**)&bar))) {
            return 0;
        }
    }
    {
        AutoPtr<IFoo> foo;
        InterfaceID iid = InterfaceIDWithMemArea(IID_IFoo, kObjectsArea);
        if (FAILED(CFoo::New(iid, (IInterface**)&foo))) {
            return 0;
        }
    }

    return gObservedSize.load();
}

int main(int argc, char **argv)
{
    ECode ec = ComoContext::SetGctxMemFun(area_malloc, area_free);
    EXPECT_EQ(NOERROR, ec);

    size_t unitSize = LearnObjectSize();
    EXPECT_NE(0u, unitSize);
    if (0u == unitSize) {
        // Still answer for something, so that what fails is said by a test and
        // not by a pool built out of nothing.
        unitSize = 512;
    }

    gAreaPools[kObjectsArea] = new AreaPool(kAreaUnitCount, unitSize);
    gAreaPools[kOtherArea]   = new AreaPool(kOtherUnitCount, unitSize);
    gAreaPools[kTinyArea]    = new AreaPool(kTinyUnitCount, unitSize);

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
