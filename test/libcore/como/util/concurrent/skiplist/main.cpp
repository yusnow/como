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
 * What is asked of a map and a set that keep what they hold in the order of
 * their keys and that more than one thread may change at once:
 * CConcurrentSkipListMap and CConcurrentSkipListSet, the counterparts of
 * java.util.concurrent.ConcurrentSkipListMap and ConcurrentSkipListSet.
 *
 * What is asked here is mostly about the two things they are made for: that
 * what they hold is kept in order, so the smallest and the largest can be
 * asked for, and that nothing is lost when several threads change them at
 * the same time.
 */
#include <como/core/Thread.h>
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.IList.h"
#include "como.util.concurrent.CConcurrentSkipListMap.h"
#include "como.util.concurrent.CConcurrentSkipListSet.h"
#include "como.util.concurrent.IConcurrentSkipListMap.h"
#include "como.util.concurrent.IConcurrentSkipListSet.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IID_IThread;
using como::core::IInteger;
using como::core::Thread;
using como::util::CArrayList;
using como::util::IID_IList;
using como::util::IList;
using como::util::concurrent::CConcurrentSkipListMap;
using como::util::concurrent::CConcurrentSkipListSet;
using como::util::concurrent::IConcurrentSkipListMap;
using como::util::concurrent::IConcurrentSkipListSet;
using como::util::concurrent::IID_IConcurrentSkipListMap;
using como::util::concurrent::IID_IConcurrentSkipListSet;

static AutoPtr<IInterface> NewNumber(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> obj;
    CInteger::New(value, IID_IInteger, (IInterface**)&obj);
    return obj;
}

static Integer NumberOf(
    /* [in] */ IInterface* obj)
{
    AutoPtr<IInteger> number = IInteger::Probe(obj);
    if (nullptr == number) {
        return -1;
    }
    Integer value = 0;
    number->GetValue(value);
    return value;
}

/**
 * A thing that cannot be ordered against another one, which the map has to
 * refuse: a list is not comparable, and a key has to be.
 */
static AutoPtr<IInterface> NewThingThatCannotBeOrdered()
{
    AutoPtr<IList> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    return list;
}

/**
 * A thread that puts in keys of its own, none of them the same as another
 * thread's, so that what is in the map at the end can be told exactly.
 */
class Putter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            AutoPtr<IInterface> prev;
            ECode ec = sMap->Put(NewNumber(i * sThreads + mWhich),
                    NewNumber(mWhich), prev);
            if (FAILED(ec)) {
                sFailed++;
            }
        }
        return NOERROR;
    }

    /**
     * Which thread this one is, which is what makes its keys different from
     * everybody else's. It is this thread's own, not something all of them
     * share.
     */
    Integer mWhich = 0;

    static IConcurrentSkipListMap* sMap;
    static Integer sTimes;
    static Integer sThreads;
    static std::atomic<Integer> sFailed;
};

IConcurrentSkipListMap* Putter::sMap = nullptr;
Integer Putter::sTimes = 0;
Integer Putter::sThreads = 1;
std::atomic<Integer> Putter::sFailed(0);

COMO_INTERFACE_IMPL_1(Putter, Thread, IThread);

//-------------------------------------------------------------------------

TEST(SkipListTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));
    ASSERT_NE(nullptr, map.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_TRUE(nullptr == key.Get());
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_TRUE(nullptr == key.Get());

    // Nothing is put in without a key, and nothing without a value.
    AutoPtr<IInterface> prev;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Put(nullptr, NewNumber(1), prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Put(NewNumber(1), nullptr, prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Get(nullptr, prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Remove(nullptr, prev));
    Boolean there = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->ContainsKey(nullptr, there));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->ContainsValue(nullptr, there));

    // A key that cannot be ordered against another one is refused.
    EXPECT_EQ(como::core::E_CLASS_CAST_EXCEPTION,
            map->Put(NewThingThatCannotBeOrdered(), NewNumber(1), prev));
}

TEST(SkipListTest, WhatIsPutInIsAskedOfItAndIsKeptInOrder)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    const Integer KEYS[5] = { 5, 1, 9, 3, 7 };
    for (Integer i = 0; i < 5; i++) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, map->Put(NewNumber(KEYS[i]),
                NewNumber(KEYS[i] * 10), prev));
        EXPECT_TRUE(nullptr == prev.Get());
    }

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);

    for (Integer i = 0; i < 5; i++) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, map->Get(NewNumber(KEYS[i]), value));
        EXPECT_EQ(KEYS[i] * 10, NumberOf(value));
    }

    // It is kept in the order of its keys, so the ends can be asked for.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_EQ(1, NumberOf(key));
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_EQ(9, NumberOf(key));

    // Not in it: nothing is answered, and that is not a failure.
    AutoPtr<IInterface> none;
    EXPECT_EQ(NOERROR, map->Get(NewNumber(100), none));
    EXPECT_TRUE(nullptr == none.Get());

    Boolean there = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(NewNumber(3), there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, map->ContainsKey(NewNumber(4), there));
    EXPECT_FALSE(there);
    EXPECT_EQ(NOERROR, map->ContainsValue(NewNumber(30), there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, map->ContainsValue(NewNumber(31), there));
    EXPECT_FALSE(there);
}

TEST(SkipListTest, PuttingInWhatIsHeldAlreadyTakesItsPlace)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, map->Put(NewNumber(1), NewNumber(10), prev));
    EXPECT_TRUE(nullptr == prev.Get());

    EXPECT_EQ(NOERROR, map->Put(NewNumber(1), NewNumber(11), prev));
    EXPECT_EQ(10, NumberOf(prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(NewNumber(1), value));
    EXPECT_EQ(11, NumberOf(value));

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

TEST(SkipListTest, TakingOutAndTakingAway)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, map->Put(NewNumber(i), NewNumber(i * 10), prev));
    }

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, map->Remove(NewNumber(2), was));
    EXPECT_EQ(20, NumberOf(was));

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);

    // Not in it: nothing was taken out, and that is not a failure.
    EXPECT_EQ(NOERROR, map->Remove(NewNumber(2), was));
    EXPECT_TRUE(nullptr == was.Get());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);

    // The ends follow what is left.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_EQ(0, NumberOf(key));
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_EQ(3, NumberOf(key));

    EXPECT_EQ(NOERROR, map->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_TRUE(nullptr == key.Get());
}

TEST(SkipListTest, ManyThreadsPuttingInAtOnceLoseNothing)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    const Integer THREADS = 8;
    const Integer TIMES = 200;

    Putter::sMap = map;
    Putter::sTimes = TIMES;
    Putter::sThreads = THREADS;
    Putter::sFailed = 0;

    AutoPtr<Putter> putters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        putters[i] = new Putter();
        putters[i]->Constructor();
        putters[i]->mWhich = i;
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        putters[i]->Join(30000);
    }

    EXPECT_EQ(0, Putter::sFailed.load());

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(THREADS * TIMES, size);

    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_EQ(0, NumberOf(key));
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_EQ(THREADS * TIMES - 1, NumberOf(key));
}

TEST(SkipListTest, ASetKeepsWhatItHoldsInOrderAndHoldsEachOnce)
{
    AutoPtr<IConcurrentSkipListSet> set;
    ASSERT_EQ(NOERROR, CConcurrentSkipListSet::New(
            IID_IConcurrentSkipListSet, (IInterface**)&set));
    ASSERT_NE(nullptr, set.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);

    Boolean added = false;
    EXPECT_EQ(NOERROR, set->Add(NewNumber(5), &added));
    EXPECT_TRUE(added);
    EXPECT_EQ(NOERROR, set->Add(NewNumber(1), &added));
    EXPECT_TRUE(added);
    // In it already: nothing is put in, and that is not a failure.
    EXPECT_EQ(NOERROR, set->Add(NewNumber(5), &added));
    EXPECT_FALSE(added);

    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean there = false;
    EXPECT_EQ(NOERROR, set->Contains(NewNumber(5), there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, set->Contains(NewNumber(6), there));
    EXPECT_FALSE(there);

    AutoPtr<IInterface> at;
    EXPECT_EQ(NOERROR, set->First(at));
    EXPECT_EQ(1, NumberOf(at));
    EXPECT_EQ(NOERROR, set->Last(at));
    EXPECT_EQ(5, NumberOf(at));

    Boolean removed = false;
    EXPECT_EQ(NOERROR, set->Remove(NewNumber(5), &removed));
    EXPECT_TRUE(removed);
    EXPECT_EQ(NOERROR, set->Remove(NewNumber(5), &removed));
    EXPECT_FALSE(removed);
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, set->Clear());
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(0, size);

    // A thing that cannot be ordered against another one is refused.
    EXPECT_EQ(como::core::E_CLASS_CAST_EXCEPTION,
            set->Add(NewThingThatCannotBeOrdered(), &added));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            set->Add(nullptr, &added));
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
