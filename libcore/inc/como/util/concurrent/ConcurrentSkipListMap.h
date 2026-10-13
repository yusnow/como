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

#ifndef COMO_UTIL_CONCURRENT_CONCURRENTSKIPLISTMAP_H_
#define COMO_UTIL_CONCURRENT_CONCURRENTSKIPLISTMAP_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.IConcurrentSkipListMap.h"
#include <mutex>
#include <random>
#include <vector>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * A map that keeps what it holds in the order of its keys and that more than
 * one thread may change at once, the counterpart of
 * java.util.concurrent.ConcurrentSkipListMap.
 *
 * It is a skip list: a number of linked lists one above the other, the
 * bottom one holding everything and each one above holding some of it, so
 * that a key is found by walking along the higher ones and dropping down,
 * which costs more the more keys there are but grows slowly. Because it is
 * kept in the order of its keys, it can be asked for the smallest and the
 * largest of them, which a hash map cannot be asked for.
 *
 * How it is kept safe is where this cannot be what java's is: java changes
 * it with single instructions that fail and are tried again, so several
 * threads change it at the same time. Here every change is made under one
 * lock, so several threads may change it, but not at the same moment. What
 * that costs is that a thread changing it keeps the others waiting; what it
 * buys is that a change is never seen half made, which a caller can tell
 * either way.
 *
 * A key has to be an object that can be ordered against another one, which
 * is what como::core::IComparable asks of it. Two keys that compare as equal
 * are one key as far as this map is concerned.
 */
class COM_PUBLIC ConcurrentSkipListMap
    : public SyncObject
    , public IConcurrentSkipListMap
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ~ConcurrentSkipListMap();

    ECode Put(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value,
        /* [out] */ AutoPtr<IInterface>& prev) override;

    ECode Get(
        /* [in] */ IInterface* key,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode Remove(
        /* [in] */ IInterface* key,
        /* [out] */ AutoPtr<IInterface>& prev) override;

    ECode ContainsKey(
        /* [in] */ IInterface* key,
        /* [out] */ Boolean& contains) override;

    ECode ContainsValue(
        /* [in] */ IInterface* value,
        /* [out] */ Boolean& contains) override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode Clear() override;

    ECode FirstKey(
        /* [out] */ AutoPtr<IInterface>& key) override;

    ECode LastKey(
        /* [out] */ AutoPtr<IInterface>& key) override;

private:
    /**
     * One held key and what it holds, together with the way on to the next
     * one at each of the levels it stands on.
     */
    struct Node
    {
        Node(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value);

        AutoPtr<IInterface> mKey;
        AutoPtr<IInterface> mValue;

        /**
         * The way on from here at each level, of which there are as many as
         * the tallest node there can be, so that a node can be asked for any
         * of them whichever level it stands on itself.
         */
        std::vector<Node*> mForward;
    };

    /**
     * How tall a node is allowed to be, which is how many keys can be walked
     * over in one step at the most. Two to the power of this is far more
     * keys than a map is likely to hold.
     */
    static const Integer MOST_LEVELS = 32;

    /**
     * Asks the keys themselves which of them comes first, which is what a key
     * has to be able to answer for this map to hold it.
     */
    static ECode WhichComesFirst(
        /* [in] */ IInterface* one,
        /* [in] */ IInterface* other,
        /* [out] */ Integer& order);

    /**
     * Walks to where key stands or would stand, and answers the node that
     * holds it when one does. update is filled with the node before it at
     * each level, which is what putting in and taking out need.
     */
    ECode WalkTo(
        /* [in] */ IInterface* key,
        /* [out] */ std::vector<Node*>& update,
        /* [out] */ Node** found);

    /**
     * How tall a new node is, which is asked of chance: half of them stand on
     * one level, half of those on two, and so on, which is what makes the
     * walk short.
     */
    Integer HowTall();

private:
    std::mutex mMutex;

    /**
     * The node every walk begins at. It holds no key and stands on every
     * level there is.
     */
    Node* mHead;

    /**
     * How many levels are standing now, which is the height of the tallest
     * node there is.
     */
    Integer mLevels;

    Integer mSize;

    std::mt19937 mChance;
};

}
}
}

#endif  // COMO_UTIL_CONCURRENT_CONCURRENTSKIPLISTMAP_H_
