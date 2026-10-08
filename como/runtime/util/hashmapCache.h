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

#ifndef __COMO_HASHMAP_CACHE_H__
#define __COMO_HASHMAP_CACHE_H__

#include <cstdlib>
#include <cstring>
#include <assert.h>
#include <time.h>
#include "ComoConfig.h"
#include "comoarray.h"
#include "hashmap.h"

namespace como {

template<typename Key, typename Val>
class HashMapCache
{
private:
    struct Bucket
    {
        Bucket()
            : mNext(nullptr)
            , mReferenceCount(1)
        {
            InitFunc<Key> initKeyF;
            InitFunc<Val> initValF;
            initKeyF(&mKey, this);
            initValF(&mValue, this);
        }

        ~Bucket()
        {
            DeleteFunc<Key> deleteKeyF;
            DeleteFunc<Val> deleteValF;
            deleteKeyF(&mKey, this);
            deleteValF(&mValue, this);
            mNext = nullptr;
        }

        // Even if the hash value calculated in HashFunc is negative, it is forced
        // to be positive when assigned to unsigned long
        unsigned long mHash;
        Key mKey;
        Val mValue;
        Long mlValue;
        struct timespec lastAccessTime;
        mutable std::atomic<Integer> mReferenceCount;

        struct Bucket* mNext;
    };

public:

    // Walker for struct Bucket
    using HashMapWalker = void(*)(String&,Key&,Val&,struct timespec&);

    HashMapCache(
        /* [in] */ unsigned int size = 50u,
        /* [in] */ unsigned int timeoutBucket = 600)
        : mCount(0)
        , mTimeoutBucket(timeoutBucket)
    {
        mBucketSize = get_next_prime(size);
        mBuckets = static_cast<Bucket**>(calloc(sizeof(Bucket*), mBucketSize));
        if (nullptr == mBuckets) {
            mBucketSize = 0u;
        }
        mThreshold = (unsigned int)((double)mBucketSize * LOAD_FACTOR);
        clock_gettime(CLOCK_MONOTONIC, &mLastCheanTime);
    }

    ~HashMapCache()
    {
        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                while (curr != nullptr) {
                    Bucket* next = curr->mNext;
                    delete curr;
                    curr = next;
                }
                mBuckets[i] = nullptr;
            }
        }
        free(mBuckets);
    }

    int Put(
        /* [in] */ const Key& key,
        /* [in] */ Val value,
        /* [in] */ Long lvalue)
    {
        CompareFunc<Key> compareF;
        AssignFunc<Key> assignKeyF;
        AssignFunc<Val> assignValF;

        if (mCount >= mThreshold) {
            Rehash();
        }

        unsigned long long int hash = HashKey(key);
        unsigned int index = hash % mBucketSize;
        if (nullptr == mBuckets[index]) {
            Bucket* b = new Bucket();
            if (nullptr == b) {
                return -2;
            }

            b->mHash = hash;
            assignKeyF(&b->mKey, key, this);
            assignValF(&b->mValue, value, this);
            b->mlValue = lvalue;
            mBuckets[index] = b;
            mCount++;
            clock_gettime(CLOCK_MONOTONIC, &(b->lastAccessTime));
            return 0;
        }
        else {
            Bucket* prev = mBuckets[index];
            while (prev != nullptr) {
                if (! compareF(prev->mKey, key)) {
                    assignValF(&prev->mValue, value, this);
                    prev->mlValue = lvalue;
                    return 0;
                }
                else if (nullptr == prev->mNext) {
                    break;
                }
                prev = prev->mNext;
            }

            if (nullptr == prev) {
                return -3;
            }

            Bucket* b = new Bucket();
            if (nullptr == b) {
                return -2;
            }

            b->mHash = hash;
            assignKeyF(&b->mKey, key, this);
            assignValF(&b->mValue, value, this);
            b->mlValue = lvalue;
            prev->mNext = b;
            mCount++;
            clock_gettime(CLOCK_MONOTONIC, &(b->lastAccessTime));
            return 0;
        }
    }

    bool ContainsKey(
        /* [in] */ const Key& key)
    {
        CompareFunc<Key> compareF;

        unsigned long long int hash = HashKey(key);
        unsigned int index = hash % mBucketSize;
        Bucket* curr = mBuckets[index];
        while (curr != nullptr) {
            if ((curr->mHash == hash) && (! compareF(curr->mKey, key))) {
                clock_gettime(CLOCK_MONOTONIC, &(curr->lastAccessTime));
                return true;
            }
            curr = curr->mNext;
        }

        return false;
    }

    /**
     * Looks the entry up and takes a reference on it. The entry stays in the
     * cache until every taker has handed its reference back with Remove(),
     * which is what keeps a service several clients are holding from being
     * taken out from under them.
     *
     * Callers that only want to read the value and are done with it must use
     * Peek() instead: a lookup that takes a reference and never gives it back
     * leaves the entry removable only after more Remove() calls than will ever
     * come, which is another way of saying it can never be removed.
     */
    Val Get(
        /* [in] */ const Key& key)
    {
        CompareFunc<Key> compareF;

        unsigned long long int hash = HashKey(key);
        unsigned int index = hash % mBucketSize;
        Bucket* curr = mBuckets[index];
        while (curr != nullptr) {
            if ((curr->mHash == hash) && (! compareF(curr->mKey, key))) {
                clock_gettime(CLOCK_MONOTONIC, &(curr->lastAccessTime));
                curr->mReferenceCount++;
                return curr->mValue;
            }
            curr = curr->mNext;
        }

        return Val(0);
    }

    /**
     * Reads the entry without taking a reference on it, for callers that look
     * a value up and are done with it. The access is still recorded, so the
     * entry is not treated as idle; it just does not count this reader as
     * somebody the entry has to stay around for.
     */
    Val Peek(
        /* [in] */ const Key& key)
    {
        CompareFunc<Key> compareF;

        unsigned long long int hash = HashKey(key);
        unsigned int index = hash % mBucketSize;
        Bucket* curr = mBuckets[index];
        while (curr != nullptr) {
            if ((curr->mHash == hash) && (! compareF(curr->mKey, key))) {
                clock_gettime(CLOCK_MONOTONIC, &(curr->lastAccessTime));
                return curr->mValue;
            }
            curr = curr->mNext;
        }

        return Val(0);
    }

    int Remove(
        /* [in] */ const Key& key)
    {
        CompareFunc<Key> compareF;

        unsigned long long int hash = HashKey(key);
        unsigned int index = hash % mBucketSize;
        Bucket* curr = mBuckets[index];
        Bucket* prev = curr;
        while (curr != nullptr) {
            if ((curr->mHash == hash) && (! compareF(curr->mKey, key))) {
                curr->mReferenceCount--;
                if (0u == curr->mReferenceCount) {
                    if (curr == mBuckets[index]) {
                        mBuckets[index] = curr->mNext;
                        delete curr;
                        curr = mBuckets[index];
                    }
                    else {
                        prev->mNext = curr->mNext;
                        delete curr;
                        curr = prev->mNext;
                    }
                    mCount--;
                }

                return 1;
            }
            prev = curr;
            curr = prev->mNext;
        }

        return 0;
    }

    void Clear()
    {
        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                while (curr != nullptr) {
                    Bucket* next = curr->mNext;
                    delete curr;
                    curr = next;
                }
                mBuckets[i] = nullptr;
            }
        }
        mCount = 0;
    }

    Array<Val> GetValues()
    {
        Long N = 0;
        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                while (curr != nullptr) {
                    N++;
                    curr = curr->mNext;
                }
            }
        }
        assert(mCount == N);

        Array<Val> values(N);
        if (values.IsNull()) {
            return values;
        }

        if (N > 0) {
            Long idx = 0;
            for (unsigned int i = 0u;  i < mBucketSize;  i++) {
                if (mBuckets[i] != nullptr) {
                    Bucket* curr = mBuckets[i];
                    while (curr != nullptr) {
                        values.Set(idx, curr->mValue);
                        idx++;
                        curr = curr->mNext;
                    }
                }
            }
        }
        return values;
    }

    /**
     * The GetValue() of a value-matched lookup: takes a reference, see Get().
     */
    Val GetValue(HashMapCacheCmp2PVoid fun, void* param)
    {
        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                while (curr != nullptr) {
                    if (fun(curr->mValue, param)) {
                        curr->mReferenceCount++;
                        return curr->mValue;
                    }
                    curr = curr->mNext;
                }
            }
        }
        return Val(nullptr);
    }

    /**
     * The Peek() of a value-matched lookup: reads without taking a reference,
     * for callers that look a value up and are done with it.
     */
    Val PeekValue(HashMapCacheCmp2PVoid fun, void* param)
    {
        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                while (curr != nullptr) {
                    if (fun(curr->mValue, param)) {
                        return curr->mValue;
                    }
                    curr = curr->mNext;
                }
            }
        }
        return Val(nullptr);
    }

    void GetValues(String& str, HashMapWalker walker)
    {
        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                while (curr != nullptr) {
                    walker(str, curr->mKey, curr->mValue, curr->lastAccessTime);
                    curr = curr->mNext;
                }
            }
        }
    }

    unsigned int GetDataNumber()
    {
        return mCount;
    }

    int CleanUpExpiredData()
    {
        int num = 0;

        struct timespec currentTime;
        clock_gettime(CLOCK_MONOTONIC, &currentTime);

        if ((currentTime.tv_sec - mLastCheanTime.tv_sec) < GetCleanUpPeriod()) {
            return 0;
        }

        mLastCheanTime = currentTime;

        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                Bucket* prev = curr;
                while (curr != nullptr) {
                    /**
                     * Being expired is enough, and being held is not a
                     * reason to keep an entry. Somebody who took it with
                     * Get() or GetValue() may never hand it back with
                     * Remove() - a caller whose process has died leaves its
                     * reference out for good - and an entry nobody is
                     * going to let go of is exactly what the timeout is
                     * here for: waiting on a taker that is gone would keep
                     * it in forever. What is given up here is the bucket,
                     * and what a taker was given was a copy of the value,
                     * so nothing a taker is holding is freed under it.
                     */
                    if ((currentTime.tv_sec - curr->lastAccessTime.tv_sec) >
                                                               mTimeoutBucket) {
                        if (curr == mBuckets[i]) {
                            mBuckets[i] = curr->mNext;
                            delete curr;
                            curr = mBuckets[i];
                        }
                        else {
                            prev->mNext = curr->mNext;
                            delete curr;
                            curr = prev->mNext;
                        }
                        mCount--;
                        num++;
                    }
                    else {
                        prev = curr;
                        curr = prev->mNext;
                    }
                }
            }
        }

        return num;
    }

    int RemoveByValue(Long value)
    {
        int num = 0;

        for (unsigned int i = 0u;  i < mBucketSize;  i++) {
            if (mBuckets[i] != nullptr) {
                Bucket* curr = mBuckets[i];
                Bucket* prev = curr;

                while (curr != nullptr) {
                    if (curr->mlValue == value) {
                        curr->mReferenceCount--;
                        if (0u == curr->mReferenceCount) {
                            if (curr == mBuckets[i]) {
                                mBuckets[i] = curr->mNext;
                                delete curr;
                                curr = mBuckets[i];
                            }
                            else {
                                prev->mNext = curr->mNext;
                                delete curr;
                                curr = prev->mNext;
                            }
                            mCount--;
                            num++;
                        }
                    }
                    else {
                        prev = curr;
                        curr = prev->mNext;
                    }
                }
            }
        }

        return num;
    }

private:
    unsigned long long int HashKey(
        /* [in] */ const Key& key)
    {
        HashFunc<Key> hashF;
        return hashF(key);
    }

    /**
     * The data is only swept from time to time, because walking every bucket
     * is expensive. The period is never longer than the time the data is
     * allowed to live, though: a cache that would keep the data longer than
     * its timeout would answer with data that has expired.
     */
    int GetCleanUpPeriod() const
    {
        return (mTimeoutBucket < (unsigned int)CHECK_EXPIRES_PERIOD)
                ? (int)mTimeoutBucket
                : CHECK_EXPIRES_PERIOD;
    }

    void Rehash()
    {
        if (mBucketSize == MAX_BUCKET_SIZE) {
            return;
        }
        unsigned int oldBucketSize = mBucketSize;
        mBucketSize = oldBucketSize * 2u + 1u;
        if (mBucketSize > MAX_BUCKET_SIZE || mBucketSize < 0u) {
            mBucketSize = MAX_BUCKET_SIZE;
        }
        Bucket** newBuckets = static_cast<Bucket**>(calloc(sizeof(Bucket*), mBucketSize));
        if (nullptr == newBuckets) {
            mBucketSize = oldBucketSize;
            return;
        }
        for (unsigned int i = 0u;  i < oldBucketSize;  i++) {
            Bucket* curr = mBuckets[i];
            while (curr != nullptr) {
                Bucket* next = curr->mNext;
                curr->mNext = nullptr;
                PutBucket(newBuckets, mBucketSize, curr);
                curr = next;
            }
        }
        free(mBuckets);
        mBuckets = newBuckets;
        mThreshold = (unsigned int)((double)mBucketSize * LOAD_FACTOR);
    }

    void PutBucket(
        /* [in] */ Bucket** buckets,
        /* [in] */ unsigned int bucketSize,
        /* [in] */ Bucket* bucket)
    {
        unsigned int index = bucket->mHash % bucketSize;
        if (nullptr == buckets[index]) {
            buckets[index] = bucket;
        }
        else {
            Bucket* prev = buckets[index];
            while (prev->mNext != nullptr) {
                prev = prev->mNext;
            }
            prev->mNext = bucket;
        }
    }

private:
    static constexpr float LOAD_FACTOR = 0.75;
    static constexpr int MAX_BUCKET_SIZE = INT32_MAX - 8;
    static constexpr int CHECK_EXPIRES_PERIOD = 300;        // second

    unsigned int mTimeoutBucket = 600;
    unsigned int mThreshold;
    unsigned int mCount;
    unsigned int mBucketSize;
    Bucket     **mBuckets;
    struct timespec mLastCheanTime;
};

} // namespace como

#endif // __COMO_HASHMAP_CACHE_H__
