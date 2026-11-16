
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

#ifndef COMO_UTIL_CONCURRENT_CONCURRENTLINKEDDEQUE_H_
#define COMO_UTIL_CONCURRENT_CONCURRENTLINKEDDEQUE_H_

#include "como/util/AbstractCollection.h"
#include "como.io.ISerializable.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.IConcurrentLinkedDeque.h"
#include <comosp.h>
#include <comoobj.h>
#include <comoref.h>
#include <mutex>
#include <vector>

using como::io::ISerializable;

namespace como {
namespace util {
namespace concurrent {

/**
 * A deque that several threads may use at once, the counterpart of
 * java.util.concurrent.ConcurrentLinkedDeque. An element goes in at either
 * end and comes out at either end, and it is kept on a linked chain rather
 * than on an array, which is what lets it have no bound.
 *
 * What is not the same as in java is how it is kept safe for several
 * threads at once. java's deque is built so that no thread ever waits: it
 * holds a link to the previous element as well as to the next one and walks
 * both ways, trusting that what a link points at stays alive as long as any
 * link points at it. This library counts what holds what instead: a link
 * that pointed backwards and held what it points at would hold it forever in
 * a chain of two, and a link that pointed backwards and did not hold it
 * could find it gone. So the chain here is worked on under one lock, which
 * is what LinkedBlockingDeque does with its chain too. Every call is made
 * whole either way, and no caller is left looking at half a change.
 *
 * The lock is not taken to answer what the deque holds: a walk over it
 * copies what is there first and then answers from the copy, so a walk
 * neither stops anybody from changing the deque nor is disturbed by a change
 * made while it goes on. That is what java calls weakly consistent, and here
 * the copy is made at one moment, so an element put in while the walk goes
 * on is not handed out by that walk, which java does not promise either way.
 */
class COM_PUBLIC ConcurrentLinkedDeque
    : public AbstractCollection
    , public IConcurrentLinkedDeque
    , public IDeque
    , public ISerializable
{
private:
    /**
     * One place in the chain. What is held is held by the chain: the next
     * link holds the next place, so the head holds the whole chain, and the
     * link to the previous place points at it without holding it, which is
     * why it is a plain pointer and why it is only ever read while the lock
     * that keeps the chain whole is held.
     */
    class Node
        : public Object
    {
    public:
        Node(
            /* [in] */ IInterface* item)
            : mItem(item) {}

    public:
        AutoPtr<IInterface> mItem;
        AutoPtr<Node> mNext;
        Node* mPrev = nullptr;
    };

    /**
     * The walk over what the deque held when the walk was asked for. It
     * holds that copy itself, so the walk goes on being answerable however
     * often the deque is changed afterwards, and it can take out of the
     * deque what it last handed out, which is what java's walk over a deque
     * does too.
     */
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ ConcurrentLinkedDeque* owner,
            /* [in] */ std::vector<AutoPtr<IInterface>>& things)
            : mOwner(owner)
            , mThings(things)
            , mAt(0) {}

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        AutoPtr<ConcurrentLinkedDeque> mOwner;   // held (see AbstractList.h)
        std::vector<AutoPtr<IInterface>> mThings;
        Integer mAt;
        AutoPtr<IInterface> mLastHandedOut;
    };

public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ICollection* c);

    //---- The two ends ---------------------------------------------------

    ECode Add(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode AddFirst(
        /* [in] */ IInterface* obj) override;

    ECode AddLast(
        /* [in] */ IInterface* obj) override;

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode OfferFirst(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode OfferLast(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Push(
        /* [in] */ IInterface* e) override;

    ECode Element(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode GetFirst(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode GetLast(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PeekFirst(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PeekLast(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Poll(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PollFirst(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PollLast(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Pop(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Remove(
        /* [out] */ IInterface** e = nullptr) override;

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RemoveFirst(
        /* [out] */ IInterface** e = nullptr) override;

    ECode RemoveFirstOccurrence(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RemoveLast(
        /* [out] */ IInterface** e = nullptr) override;

    ECode RemoveLastOccurrence(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    //---- What it holds --------------------------------------------------

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Clear() override;

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& result) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode GetDescendingIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode ToString(
        /* [out] */ String& desc) override;

private:
    /**
     * Puts the element at the head, or at the tail, of the chain. The lock
     * is held by the caller.
     */
    void LinkFirst(
        /* [in] */ IInterface* e);

    void LinkLast(
        /* [in] */ IInterface* e);

    /**
     * Takes the element at the head, or at the tail, out of the chain and
     * answers it, or answers nothing when the chain is empty. The lock is
     * held by the caller.
     */
    AutoPtr<IInterface> UnlinkFirst();

    AutoPtr<IInterface> UnlinkLast();

    /**
     * Takes the given place out of the chain, whatever end of it that place
     * is at, and answers whether there was such a place still in it. The
     * lock is held by the caller.
     */
    Boolean Unlink(
        /* [in] */ Node* x);

    /**
     * Copies what the deque holds, from the head to the tail or from the
     * tail to the head, into things; the lock is taken for the copy only.
     */
    void Snapshot(
        /* [out] */ std::vector<AutoPtr<IInterface>>& things,
        /* [in] */ Boolean fromTheTail);

private:
    /**
     * The lock every look at the chain and every change to it is made
     * under, so that two changes cannot be made in the same moment and no
     * caller is ever handed a chain that is half a change.
     */
    std::mutex mMutex;

    AutoPtr<Node> mHead;

    AutoPtr<Node> mTail;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_CONCURRENTLINKEDDEQUE_H_
