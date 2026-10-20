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

#ifndef COMO_UTIL_CONCURRENT_CONCURRENTLINKEDQUEUE_H_
#define COMO_UTIL_CONCURRENT_CONCURRENTLINKEDQUEUE_H_

#include "como/core/volatile.h"
#include "como/util/AbstractQueue.h"
#include "como.io.ISerializable.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.IConcurrentLinkedQueue.h"
#include <comosp.h>
#include <comoobj.h>
#include <comoref.h>
#include <atomic>
#include <mutex>
#include <utility>
#include <vector>

using como::io::ISerializable;

namespace como {
namespace util {
namespace concurrent {

class COM_PUBLIC ConcurrentLinkedQueue
    : public AbstractQueue
    , public IConcurrentLinkedQueue
    , public ISerializable
{
private:
    class Node
        : public Object
    {
    public:
        VOLATILE AutoPtr<IInterface> mItem;
        VOLATILE AutoPtr<Node> mNext;
        VOLATILE Boolean mIsOff = false;
    };

    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ ConcurrentLinkedQueue* owner);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        ConcurrentLinkedQueue* mOwner;
        AutoPtr<Node> mNextNode;

        AutoPtr<IInterface> mNextItem;

        AutoPtr<Node> mLastRet;
    };

public:
    COMO_INTERFACE_DECL();

    static AutoPtr<Node> NewNode(
        /* [in] */ IInterface* item);

    static Boolean CasItem(
        /* [in] */ Node* node,
        /* [in] */ IInterface* cmp,
        /* [in] */ IInterface* val);

    static void LazySetNext(
        /* [in] */ Node* node,
        /* [in] */ Node* val);

    static void LazySetOff(
        /* [in] */ Node* node,
        /* [in] */ Boolean val);

    static Boolean CasNext(
        /* [in] */ Node* node,
        /* [in] */ Node* cmp,
        /* [in] */ Node* val);

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ICollection* c);

    ECode Add(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    void UpdateHead(
        /* [in] */ Node* h,
        /* [in] */ Node* p);

    AutoPtr<Node> Succ(
        /* [in] */ Node* p);

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Poll(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& head) override;

    virtual AutoPtr<Node> First();

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode ToString(
        /* [out] */ String& desc) override;

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode Clear() override;

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& result) override;

    ECode Element(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    ECode Remove(
        /* [out] */ IInterface** head = nullptr) override;

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

private:
    /**
     * What is taken out of the chain waits here before it is let go of.
     *
     * A node, or the thing a node holds, is read out of the chain in two
     * steps: the pointer is read first and a reference is added to what it
     * points at afterwards. In between the two the slot it came from may
     * already have handed its own reference on, and if that was the last
     * one there was, what the second step adds to is already gone. So what
     * is taken out is handed over to this limbo instead of being let go
     * of: it keeps standing until no thread can be inside that stretch any
     * more. java has no such stretch - there a value read into a local
     * variable is a root from the moment it is read.
     */
    struct Limbo
    {
        /**
         * How many threads are inside the stretch between reading a pointer
         * out of the chain and adding a reference to it, and whether a
         * harvest is going on, are kept in the one word. Counting on its own
         * cannot arrange what the note above asks for: the count would be
         * read at the head of a harvest and the entries let go of further
         * down, and a reader walking in between would stand there holding
         * nothing but a pointer to one of them. One word closes that - a
         * reader is let in only while the flag is down, a harvest begins
         * only while the count stands at zero, and so the two can never hold
         * at the same time. Winning that exchange is what says no reader can
         * walk in, and none does until the flag is taken down again.
         */
        enum : Long
        {
            Harvesting = 1LL << 62,
            NoHarvest = ~Harvesting,
            NoEpoch = 0x7FFFFFFFFFFFFFFFLL
        };

        std::atomic<Long> state;
        std::atomic<Long> quietEpoch;
        /**
         * The youngest epoch still waiting here, or NoEpoch when both lists
         * are empty. A harvest reads it to see whether shutting the stretch
         * would have anything at all to let go of - which is most of what
         * keeps the readers from being held up in vain.
         */
        std::atomic<Long> oldestEpoch;
        std::atomic<Boolean> anyWaiting;
        std::mutex guardian;
        std::vector<std::pair<Long, Node*>> nodes;
        std::vector<std::pair<Long, IInterface*>> things;

        Limbo()
            : state(0)
            , quietEpoch(0)
            , oldestEpoch(NoEpoch)
            , anyWaiting(false)
        {}
    };

    static Limbo& TheLimbo();

    /**
     * Stands over the short stretch between reading a pointer out of the
     * chain and adding a reference to what it points at.
     */
    struct ReadGuard
    {
        ReadGuard();

        ~ReadGuard();

    private:
        /** Whether this one was let into the count, or waved through. */
        Boolean counted;
    };

    static void HandOver(
        /* [in] */ Node* former);

    static void HandOver(
        /* [in] */ IInterface* former);

    static void Reclaim();

    /**
     * Takes the thing a node holds out of that node without letting go of
     * it there and then.
     */
    void TakeTheThingOutOf(
        /* [in] */ Node* node);

    AutoPtr<Node> ReadTheHead();

    AutoPtr<Node> ReadTheTail();

    AutoPtr<Node> ReadTheNextOf(
        /* [in] */ Node* p);

    AutoPtr<IInterface> ReadTheItemOf(
        /* [in] */ Node* p);

    Array<IInterface*> ToArrayInternal();

    Array<IInterface*> ToArrayInternal(
        /* [in] */ const InterfaceID& iid);

    Boolean CasTail(
        /* [in] */ Node* cmp,
        /* [in] */ Node* val);

    Boolean CasHead(
        /* [in] */ Node* cmp,
        /* [in] */ Node* val);

private:
    VOLATILE AutoPtr<Node> mHead;
    VOLATILE AutoPtr<Node> mTail;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_CONCURRENTLINKEDQUEUE_H_
