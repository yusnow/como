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

#include "como/util/concurrent/ConcurrentSkipListMap.h"

#include "como.core.IComparable.h"

#include <chrono>

using como::core::IComparable;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(ConcurrentSkipListMap, SyncObject, IConcurrentSkipListMap);

ConcurrentSkipListMap::Node::Node(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
    : mKey(key)
    , mValue(value)
{
    mForward.assign(MOST_LEVELS, nullptr);
}

ECode ConcurrentSkipListMap::WhichComesFirst(
    /* [in] */ IInterface* one,
    /* [in] */ IInterface* other,
    /* [out] */ Integer& order)
{
    AutoPtr<IComparable> asked = IComparable::Probe(one);
    if (nullptr == asked) {
        // A key that cannot be ordered against another one cannot be held
        // here, which is what java raises as ClassCastException.
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    return asked->CompareTo(other, order);
}

/**
 * Asks a key whether it can be ordered against another one, which is what
 * this map asks of every key. Asking it at the door rather than only when
 * there is something to compare it against is what makes a key that cannot
 * be ordered refused even when the map holds nothing to compare it with -
 * which is what java does, and what a map that waited for something to
 * compare against would not do.
 */
static ECode AskItToBeOrdered(
    /* [in] */ IInterface* key)
{
    if (nullptr == IComparable::Probe(key)) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    return NOERROR;
}

ECode ConcurrentSkipListMap::WalkTo(
    /* [in] */ IInterface* key,
    /* [out] */ std::vector<Node*>& update,
    /* [out] */ Node** found)
{
    update.assign(MOST_LEVELS, nullptr);

    Node* at = mHead;
    for (Integer level = mLevels - 1; level >= 0; level--) {
        while (nullptr != at->mForward[level]) {
            Integer order = 0;
            FAIL_RETURN(WhichComesFirst(
                    at->mForward[level]->mKey, key, order));
            if (order < 0) {
                at = at->mForward[level];
            }
            else {
                break;
            }
        }
        update[level] = at;
    }

    Node* next = at->mForward[0];
    *found = nullptr;
    if (nullptr != next) {
        Integer order = 0;
        FAIL_RETURN(WhichComesFirst(next->mKey, key, order));
        if (0 == order) {
            *found = next;
        }
    }
    return NOERROR;
}

Integer ConcurrentSkipListMap::HowTall()
{
    Integer tall = 1;
    std::uniform_real_distribution<Double> chance(0.0, 1.0);
    while (tall < MOST_LEVELS && chance(mChance) < 0.5) {
        tall++;
    }
    return tall;
}

ECode ConcurrentSkipListMap::Constructor()
{
    mHead = new Node(nullptr, nullptr);
    if (nullptr == mHead) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mLevels = 1;
    mSize = 0;
    mChance.seed((unsigned)std::chrono::steady_clock::now()
            .time_since_epoch().count());
    return NOERROR;
}

ConcurrentSkipListMap::~ConcurrentSkipListMap()
{
    // What the map holds is let go of when it is let go of itself.
    Node* at = mHead;
    while (nullptr != at) {
        Node* on = at->mForward[0];
        delete at;
        at = on;
    }
    mHead = nullptr;
    mLevels = 0;
    mSize = 0;
}

ECode ConcurrentSkipListMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ AutoPtr<IInterface>& prev)
{
    if (nullptr == key || nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(AskItToBeOrdered(key));

    std::lock_guard<std::mutex> guard(mMutex);

    std::vector<Node*> update;
    Node* found = nullptr;
    FAIL_RETURN(WalkTo(key, update, &found));

    if (nullptr != found) {
        // It is held already: what it held is answered and the new one takes
        // its place, which is what putting in does for a key that is there.
        prev = found->mValue;
        found->mValue = value;
        return NOERROR;
    }

    Integer tall = HowTall();
    if (tall > mLevels) {
        for (Integer level = mLevels; level < tall; level++) {
            update[level] = mHead;
        }
        mLevels = tall;
    }

    Node* made = new Node(key, value);
    if (nullptr == made) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer level = 0; level < tall; level++) {
        made->mForward[level] = update[level]->mForward[level];
        update[level]->mForward[level] = made;
    }
    mSize++;
    prev = nullptr;
    return NOERROR;
}

ECode ConcurrentSkipListMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(AskItToBeOrdered(key));

    std::lock_guard<std::mutex> guard(mMutex);

    std::vector<Node*> update;
    Node* found = nullptr;
    FAIL_RETURN(WalkTo(key, update, &found));

    value = (nullptr == found) ? nullptr : found->mValue;
    return NOERROR;
}

ECode ConcurrentSkipListMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& prev)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    std::vector<Node*> update;
    Node* found = nullptr;
    FAIL_RETURN(WalkTo(key, update, &found));

    if (nullptr == found) {
        prev = nullptr;
        return NOERROR;
    }

    for (Integer level = 0; level < mLevels; level++) {
        if (update[level]->mForward[level] != found) {
            break;
        }
        update[level]->mForward[level] = found->mForward[level];
    }

    prev = found->mValue;
    delete found;
    mSize--;

    while (mLevels > 1 && nullptr == mHead->mForward[mLevels - 1]) {
        mLevels--;
    }
    return NOERROR;
}

ECode ConcurrentSkipListMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& contains)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    std::vector<Node*> update;
    Node* found = nullptr;
    FAIL_RETURN(WalkTo(key, update, &found));

    contains = (nullptr != found);
    return NOERROR;
}

ECode ConcurrentSkipListMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& contains)
{
    if (nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    // What is asked of a value is only whether it is there, and a value need
    // not be orderable the way a key has to be: one that can be ordered
    // against another is looked for by being ordered against each, and one
    // that cannot is looked for by being the same object.
    AutoPtr<IComparable> asked = IComparable::Probe(value);
    IInterface* which = value->Probe(IID_IInterface);

    for (Node* at = mHead->mForward[0]; nullptr != at; at = at->mForward[0]) {
        if (nullptr == asked) {
            if (at->mValue->Probe(IID_IInterface) == which) {
                contains = true;
                return NOERROR;
            }
            continue;
        }
        Integer order = 0;
        if (SUCCEEDED(asked->CompareTo(at->mValue, order)) && 0 == order) {
            contains = true;
            return NOERROR;
        }
    }
    contains = false;
    return NOERROR;
}

ECode ConcurrentSkipListMap::GetSize(
    /* [out] */ Integer& size)
{
    std::lock_guard<std::mutex> guard(mMutex);
    size = mSize;
    return NOERROR;
}

ECode ConcurrentSkipListMap::IsEmpty(
    /* [out] */ Boolean& empty)
{
    std::lock_guard<std::mutex> guard(mMutex);
    empty = (0 == mSize);
    return NOERROR;
}

ECode ConcurrentSkipListMap::Clear()
{
    std::lock_guard<std::mutex> guard(mMutex);

    Node* at = mHead->mForward[0];
    while (nullptr != at) {
        Node* on = at->mForward[0];
        delete at;
        at = on;
    }
    for (Integer level = 0; level < MOST_LEVELS; level++) {
        mHead->mForward[level] = nullptr;
    }
    mLevels = 1;
    mSize = 0;
    return NOERROR;
}

ECode ConcurrentSkipListMap::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    std::lock_guard<std::mutex> guard(mMutex);
    key = (nullptr == mHead->mForward[0]) ? nullptr : mHead->mForward[0]->mKey;
    return NOERROR;
}

ECode ConcurrentSkipListMap::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    std::lock_guard<std::mutex> guard(mMutex);

    Node* at = mHead;
    for (Integer level = mLevels - 1; level >= 0; level--) {
        while (nullptr != at->mForward[level]) {
            at = at->mForward[level];
        }
    }
    key = (at == mHead) ? nullptr : at->mKey;
    return NOERROR;
}

}
}
}
