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

/**
 * What a table of a stated size that drops what it has used least answers.
 *
 * The counterpart of libcore.util.BasicLruCache is one small class whose whole
 * behaviour is an order: which pair is dropped when there is no more room, what
 * the table then holds, and in which order. So every scene below is answered as
 * one line - the name of the scene, what the call answered, what the table holds
 * from least recently used to most, which pairs were reported as evicted, and
 * how many values had to be worked out - and every line is compared whole
 * against what the Java class of the same name answers. A table whose answer is
 * right but whose order is not is not the same table: it drops a different pair
 * the next time it is full.
 *
 * Four things are kept in view.
 *
 * The first is that asking is using. A pair that is asked for is the most
 * recently used one afterwards, and a pair that is put in over one that is
 * already there is used too; a pair that was reached by working its value out
 * goes in at the head of the same order.
 *
 * The second is that a value that is not worked out is not kept. A table that
 * answers nothing for a key holds nothing for it either, and the next asking
 * works the value out again.
 *
 * The third is that what is dropped is reported once, from the one that has gone
 * longest without being used, and that a pair which is replaced in place is not
 * reported at all - it was not dropped, it was overwritten.
 *
 * The fourth is that a snapshot is a copy: it holds what was there when it was
 * taken, in the same order, and what happens to the table afterwards does not
 * reach into it.
 */
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include "libcore/util/BasicLruCache.h"
#include <como/core/Thread.h>
#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

using como::AutoPtr;
using como::Boolean;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::IInterface;
using como::Integer;
using como::String;
using como::core::CInteger;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IInteger;
using como::core::IID_IInteger;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;
using como::core::IID_IThread;
using como::core::Thread;
using libcore::util::BasicLruCache;

namespace {

/**
 * What every line of the Java class of the same name answers, in the shape
 * name|answered|snapshot|evicted|made. A tilde stands for nothing: no value was
 * answered, the table holds no pair, or nothing was reported as evicted.
 *
 * The lines were taken from libcore.util.BasicLruCache of Android 8.0 run on a
 * desktop JDK, with its one use of LinkedHashMap.eldest() (an Android-only
 * method, the first entry of the order) written as the first entry of a walk
 * over the same map, which is the same entry.
 */
static const char* WHAT_JAVA_ANSWERS[] = {
    "S1|!IllegalArgumentException|~|~|0",
    "S2|!IllegalArgumentException|~|~|0",
    "S3|!NullPointerException|~|~|0",
    "S4|!NullPointerException|~|~|0",
    "S5|!NullPointerException|~|~|0",
    "S6|~|1=10,2=20,3=30|~|0",
    "S7|10|2=20,3=30,1=10|~|0",
    "S8|~|3=30,1=10,4=40|2=20|0",
    "S9|~|2=20|1=10|0",
    "S10|50|5=51|~|0",
    "S11|~|~|~|1",
    "S12|10|1=10|~|1",
    "S13|10|1=10|~|1",
    "S14|30|2=20,3=30|1=10|3",
    "S15|~|~|1=10,2=20,3=30|0",
    "S16|1=10,2=20|1=10,2=20,3=30|~|0",
    "S17|~|1=10,2=20,3=30,4=40,5=50|~|0",
    "S18|10|2=20,3=30,1=11|~|0",
    "S19|~|5=50,4=40|~|1",
    "S20|~|2=21,3=30|1=10|0",
    "S21|~|9=90|~|0",
};

/** The number a box holds, or -1 for anything that is not a box of one. */
Integer ValueOf(
    /* [in] */ IInterface* object)
{
    if (nullptr == object) {
        return -1;
    }
    AutoPtr<IInteger> boxed = IInteger::Probe(object);
    if (nullptr == boxed) {
        return -1;
    }
    Integer value = -1;
    boxed->GetValue(value);
    return value;
}

/** A box holding the given number. */
AutoPtr<IInterface> BoxOf(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> boxed;
    EXPECT_EQ(NOERROR, CInteger::New(value, IID_IInteger, (IInterface**)&boxed));
    return boxed;
}

/** One more piece at the end of a list of them, comma separated. */
String AppendPiece(
    /* [in] */ const String& list,
    /* [in] */ const String& piece)
{
    if (list.GetByteLength() == 0) {
        return piece;
    }
    return list + String(",") + piece;
}

/** What a table holds, from least recently used to most, or a tilde. */
String SnapshotOf(
    /* [in] */ IMap* map)
{
    String list;
    AutoPtr<ISet> entries;
    if (FAILED(map->GetEntrySet(entries)) || nullptr == entries) {
        return String("~?");
    }
    AutoPtr<IIterator> it;
    if (FAILED(entries->GetIterator(it)) || nullptr == it) {
        return String("~?");
    }
    Boolean hasNext = false;
    while (SUCCEEDED(it->HasNext(hasNext)) && hasNext) {
        AutoPtr<IInterface> element;
        if (FAILED(it->Next(element))) {
            break;
        }
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(element);
        if (nullptr == entry) {
            continue;
        }
        AutoPtr<IInterface> key, value;
        entry->GetKey(key);
        entry->GetValue(value);
        list = AppendPiece(list,
                String::Format("%d=%d", ValueOf(key), ValueOf(value)));
    }
    return list.GetByteLength() == 0 ? String("~") : list;
}

/**
 * A table that says how many values it had to work out and which pairs it
 * reported as evicted, in the order it reported them. It works a value out as
 * ten times its key, unless it was told to work out nothing at all.
 */
class ARecordingCache
    : public BasicLruCache
{
public:
    ECode Constructor(
        /* [in] */ Integer maxSize)
    {
        return BasicLruCache::Constructor(maxSize);
    }

    Integer Made() const
    {
        return mMade;
    }

    /**
     * Turns the working out of values on or off. It is off in the scenes that
     * only put pairs in, so that a scene that asks for a value says on its own
     * line whether a value was worked out.
     */
    void MakeNothing(
        /* [in] */ Boolean makeNothing)
    {
        mMakeNothing = makeNothing;
    }

    String Evicted() const
    {
        return mEvicted.GetByteLength() == 0 ? String("~") : mEvicted;
    }

protected:
    ECode Create(
        /* [in] */ IInterface* key,
        /* [out] */ IInterface** value) override
    {
        mMade++;
        if (mMakeNothing) {
            *value = nullptr;
            return NOERROR;
        }
        return CInteger::New(ValueOf(key) * 10, IID_IInteger, value);
    }

    void EntryEvicted(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value) override
    {
        mEvicted = AppendPiece(mEvicted,
                String::Format("%d=%d", ValueOf(key), ValueOf(value)));
    }

private:
    Integer mMade = 0;
    Boolean mMakeNothing = false;
    String mEvicted;
};

/** One line of the table: the scene, what it answered, and what the table says. */
String LineOf(
    /* [in] */ const char* name,
    /* [in] */ const String& answered,
    /* [in] */ ARecordingCache* cache)
{
    AutoPtr<IMap> snapshot;
    String held;
    if (FAILED(cache->Snapshot(&snapshot)) || nullptr == snapshot) {
        held = String("~?");
    }
    else {
        held = SnapshotOf(snapshot);
    }
    return String::Format("%s|%s|%s|%s|%d", name, answered.string(),
            held.string(), cache->Evicted().string(), cache->Made());
}

/** A cache of the given room, ready to be used. */
AutoPtr<ARecordingCache> ACacheOf(
    /* [in] */ Integer maxSize)
{
    AutoPtr<ARecordingCache> cache = new ARecordingCache();
    EXPECT_EQ(NOERROR, cache->Constructor(maxSize));
    return cache;
}

/** A cache of the given room that works no value out. */
AutoPtr<ARecordingCache> ACacheThatMakesNothingOf(
    /* [in] */ Integer maxSize)
{
    AutoPtr<ARecordingCache> cache = ACacheOf(maxSize);
    cache->MakeNothing(true);
    return cache;
}

/** Puts the given number in, standing for ten times itself. */
void PutIn(
    /* [in] */ ARecordingCache* cache,
    /* [in] */ Integer key)
{
    AutoPtr<IInterface> value = BoxOf(key * 10);
    EXPECT_EQ(NOERROR, cache->Put(BoxOf(key), value));
}

/**
 * A table of room for one that holds the first pair it is asked to report as
 * dropped until it is let go, and answers every later reporting at once. It is
 * how the case below asks whether the call that drops a pair is inside the same
 * lock as the call that puts one in: while the reporting is under way, a second
 * caller that changes or copies the table has to be waiting.
 */
class ATableThatHoldsTheFirstEviction
    : public BasicLruCache
{
public:
    ECode Constructor(
        /* [in] */ Integer maxSize)
    {
        return BasicLruCache::Constructor(maxSize);
    }

    void WaitUntilTheFirstEvictionIsUnderway()
    {
        std::unique_lock<std::mutex> lock(mMutex);
        mCv.wait_for(lock, std::chrono::seconds(5),
                [this] { return mUnderway; });
    }

    void LetItGo()
    {
        std::unique_lock<std::mutex> lock(mMutex);
        mMayLeave = true;
        mCv.notify_all();
    }

protected:
    void EntryEvicted(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value) override
    {
        if (mHowManyWereEvicted.fetch_add(1) != 0) {
            return;
        }
        std::unique_lock<std::mutex> lock(mMutex);
        mUnderway = true;
        mCv.notify_all();
        mCv.wait_for(lock, std::chrono::seconds(5),
                [this] { return mMayLeave; });
    }

private:
    std::mutex mMutex;
    std::condition_variable mCv;
    Boolean mUnderway = false;
    Boolean mMayLeave = false;
    std::atomic<Integer> mHowManyWereEvicted{0};
};

/**
 * A thread of this library that does what it was told, so that a case can ask
 * about a lock without writing a class for each thing it asks. Threads have to
 * be ones this library made: a plain one is not allowed to take a monitor of
 * this library at all.
 */
class ADeferred
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    void Do(
        /* [in] */ std::function<void()> what)
    {
        mWhat = what;
    }

    ECode Run() override
    {
        if (mWhat) {
            mWhat();
        }
        return NOERROR;
    }

private:
    std::function<void()> mWhat;
};

COMO_INTERFACE_IMPL_1(ADeferred, Thread, IThread);

/**
 * Puts a pair in from another thread and holds it while it reports the pair it
 * dropped, then tries the given call from this one. Answers whether that call
 * came back while the reporting was still going on, which it may not: the
 * reporting happens inside the lock.
 */
template<typename TWhatTheTableIsAsked>
Boolean ComesBackWhileAPairIsBeingDropped(
    /* [in] */ TWhatTheTableIsAsked what)
{
    AutoPtr<ATableThatHoldsTheFirstEviction> cache =
            new ATableThatHoldsTheFirstEviction();
    EXPECT_EQ(NOERROR, cache->Constructor(1));
    EXPECT_EQ(NOERROR, cache->Put(BoxOf(1), BoxOf(10)));

    AutoPtr<ADeferred> dropping = new ADeferred();
    dropping->Constructor();
    dropping->Do([&cache] {
        AutoPtr<IInterface> previous;
        cache->Put(BoxOf(2), BoxOf(20), &previous);
    });
    EXPECT_EQ(NOERROR, dropping->Start());

    cache->WaitUntilTheFirstEvictionIsUnderway();

    std::atomic<Boolean> cameBack{false};
    AutoPtr<ADeferred> other = new ADeferred();
    other->Constructor();
    other->Do([&cache, &cameBack, &what] {
        what(cache.Get());
        cameBack = true;
    });
    EXPECT_EQ(NOERROR, other->Start());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    Boolean tooEarly = cameBack.load();

    cache->LetItGo();
    dropping->Join(10000);
    other->Join(10000);

    return tooEarly;
}

} // namespace

/**
 * Every scene of the table answers what the Java class of the same name answers,
 * line for line: the same value worked out, the same pair dropped, the same
 * order left behind, and the same pairs reported as dropped.
 */
TEST(BasicLruCacheTest, WhatEveryLineOfTheJavaClassAnswers)
{
    std::vector<String> got;

    // A table of no room, and one of less than no room, are refused.
    {
        AutoPtr<ARecordingCache> cache = new ARecordingCache();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, cache->Constructor(0));
        got.push_back(String("S1|!IllegalArgumentException|~|~|0"));
    }
    {
        AutoPtr<ARecordingCache> cache = new ARecordingCache();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, cache->Constructor(-1));
        got.push_back(String("S2|!IllegalArgumentException|~|~|0"));
    }

    // Nothing is a key, and nothing is a value.
    {
        AutoPtr<ARecordingCache> cache = ACacheOf(3);
        AutoPtr<IInterface> value;
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, cache->Get(nullptr, value));
        got.push_back(String("S3|!NullPointerException|~|~|0"));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, cache->Put(nullptr, BoxOf(1)));
        got.push_back(String("S4|!NullPointerException|~|~|0"));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, cache->Put(BoxOf(1), nullptr));
        got.push_back(String("S5|!NullPointerException|~|~|0"));
    }

    // Three pairs in a table of three: nothing is dropped, and the order is the
    // order they went in.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(3);
        PutIn(cache, 1);
        PutIn(cache, 2);
        PutIn(cache, 3);
        got.push_back(LineOf("S6", String("~"), cache));

        // Asking is using: the pair asked for is the most recently used one.
        AutoPtr<IInterface> value;
        ASSERT_EQ(NOERROR, cache->Get(BoxOf(1), value));
        got.push_back(LineOf("S7", String::Format("%d", ValueOf(value)), cache));

        // A fourth pair in a table of three drops the one that has gone longest
        // without being asked for - not the one that went in first.
        PutIn(cache, 4);
        got.push_back(LineOf("S8", String("~"), cache));
    }

    // Room for one.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(1);
        PutIn(cache, 1);
        PutIn(cache, 2);
        got.push_back(LineOf("S9", String("~"), cache));
    }

    // Putting over a pair that is already there answers what was there, leaves
    // one pair behind, and reports nothing as dropped.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(3);
        PutIn(cache, 5);
        AutoPtr<IInterface> previous;
        ASSERT_EQ(NOERROR, cache->Put(BoxOf(5), BoxOf(51), &previous));
        got.push_back(LineOf("S10",
                String::Format("%d", ValueOf(previous)), cache));
    }

    // A value that is not worked out is not kept.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(3);
        AutoPtr<IInterface> value;
        ASSERT_EQ(NOERROR, cache->Get(BoxOf(7), value));
        got.push_back(LineOf("S11", String("~"), cache));
    }

    // A value that is worked out is kept, and the second asking does not work
    // it out again.
    {
        AutoPtr<ARecordingCache> cache = ACacheOf(2);
        AutoPtr<IInterface> value;
        ASSERT_EQ(NOERROR, cache->Get(BoxOf(1), value));
        got.push_back(LineOf("S12", String::Format("%d", ValueOf(value)), cache));
        AutoPtr<IInterface> again;
        ASSERT_EQ(NOERROR, cache->Get(BoxOf(1), again));
        got.push_back(LineOf("S13", String::Format("%d", ValueOf(again)), cache));

        // A worked out pair that does not fit drops the oldest, which is the
        // one worked out first.
        AutoPtr<ARecordingCache> small = ACacheOf(2);
        AutoPtr<IInterface> one, two, three;
        small->Get(BoxOf(1), one);
        small->Get(BoxOf(2), two);
        small->Get(BoxOf(3), three);
        got.push_back(LineOf("S14", String::Format("%d", ValueOf(three)), small));
    }

    // Dropping everything reports every pair, from the one that has gone longest
    // without being used to the most recently used one.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(3);
        PutIn(cache, 1);
        PutIn(cache, 2);
        PutIn(cache, 3);
        EXPECT_EQ(NOERROR, cache->EvictAll());
        got.push_back(LineOf("S15", String("~"), cache));
    }

    // A snapshot is a copy: it holds what was there when it was taken, and the
    // pairs put in afterwards are not in it.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(3);
        PutIn(cache, 1);
        PutIn(cache, 2);
        AutoPtr<IMap> taken;
        ASSERT_EQ(NOERROR, cache->Snapshot(&taken));
        ASSERT_TRUE(taken != nullptr);
        PutIn(cache, 3);
        got.push_back(LineOf("S16", SnapshotOf(taken), cache));
    }

    // Nothing is dropped while there is room.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(5);
        for (Integer i = 1; i <= 5; i++) {
            PutIn(cache, i);
        }
        got.push_back(LineOf("S17", String("~"), cache));
    }

    // Putting over a pair moves it to the most recently used end.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(3);
        PutIn(cache, 1);
        PutIn(cache, 2);
        PutIn(cache, 3);
        AutoPtr<IInterface> previous;
        ASSERT_EQ(NOERROR, cache->Put(BoxOf(1), BoxOf(11), &previous));
        got.push_back(LineOf("S18",
                String::Format("%d", ValueOf(previous)), cache));
    }

    // A pair that was worked out and then asked for again is used, so it is the
    // one that stays when the room is needed.
    {
        AutoPtr<ARecordingCache> cache = ACacheOf(2);
        AutoPtr<IInterface> value;
        cache->Get(BoxOf(4), value);
        PutIn(cache, 5);
        cache->Get(BoxOf(4), value);
        got.push_back(LineOf("S19", String("~"), cache));
    }

    // The pair that is replaced in place is not reported as dropped.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(2);
        PutIn(cache, 1);
        PutIn(cache, 2);
        AutoPtr<IInterface> previous;
        cache->Put(BoxOf(2), BoxOf(21), &previous);
        PutIn(cache, 3);
        got.push_back(LineOf("S20", String("~"), cache));
    }

    // Putting a pair in a table that had none answers that there was none.
    {
        AutoPtr<ARecordingCache> cache = ACacheThatMakesNothingOf(2);
        AutoPtr<IInterface> previous;
        ASSERT_EQ(NOERROR, cache->Put(BoxOf(9), BoxOf(90), &previous));
        EXPECT_TRUE(previous == nullptr);
        got.push_back(LineOf("S21", String("~"), cache));
    }

    ASSERT_EQ((size_t)(sizeof(WHAT_JAVA_ANSWERS) / sizeof(WHAT_JAVA_ANSWERS[0])),
            got.size());
    for (size_t i = 0; i < got.size(); i++) {
        EXPECT_STREQ(WHAT_JAVA_ANSWERS[i], got[i].string())
                << "line " << (i + 1) << " of the table";
    }
}

/**
 * Everything that changes the table, and everything that copies it, happens
 * inside the one lock the table also takes to answer a pair. While a pair is
 * being reported as dropped, a second caller that would put a pair in, drop
 * every pair, or take a copy has to be waiting - otherwise it walks, or drops,
 * the very pairs that are being dropped, and reads a table that holds one pair
 * more than it may.
 *
 * Java's put, snapshot and evictAll are synchronized for exactly this reason,
 * and its get already was.
 */
TEST(BasicLruCacheTest, WhatChangesTheTableWaitsForWhatIsBeingDropped)
{
    EXPECT_FALSE(ComesBackWhileAPairIsBeingDropped([](BasicLruCache* cache) {
        AutoPtr<IInterface> previous;
        cache->Put(BoxOf(3), BoxOf(30), &previous);
    })) << "a put came back while a pair was still being reported as dropped";

    EXPECT_FALSE(ComesBackWhileAPairIsBeingDropped([](BasicLruCache* cache) {
        cache->EvictAll();
    })) << "dropping every pair came back while a pair was still being reported as dropped";

    EXPECT_FALSE(ComesBackWhileAPairIsBeingDropped([](BasicLruCache* cache) {
        AutoPtr<IMap> snapshot;
        cache->Snapshot(&snapshot);
    })) << "a copy came back while a pair was still being reported as dropped";
}
