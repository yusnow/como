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

#include "coredef.h"
#include "como/util/Arrays.h"
#include "como/util/concurrent/Helpers.h"
#include "como/util/concurrent/ConcurrentLinkedQueue.h"
#include "como.util.IIterator.h"
#include <thread>

using como::io::IID_ISerializable;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_2(ConcurrentLinkedQueue, AbstractQueue, IConcurrentLinkedQueue, ISerializable);

//-------------------------------------------------------------------------
// The limbo, and the guard that stands over the short stretch it exists
// for. See the note on struct Limbo in the header.
//-------------------------------------------------------------------------

ConcurrentLinkedQueue::Limbo& ConcurrentLinkedQueue::TheLimbo()
{
    static Limbo* theOnlyOne = new Limbo();
    return *theOnlyOne;
}

namespace {
/**
 * Set on the thread that is inside Reclaim with the flag up. It is what lets
 * that thread walk into the stretch while it is harvesting: what it is
 * letting go of can have destructors, and a destructor is free to come back
 * to a queue.
 */
thread_local Boolean gTheHarvestIsThisThreads = false;
}

ConcurrentLinkedQueue::ReadGuard::ReadGuard()
    : counted(false)
{
    Limbo& limbo = TheLimbo();
    for (;;) {
        Long seen = limbo.state.load(std::memory_order_acquire);
        if (0 != (seen & Limbo::Harvesting)) {
            if (gTheHarvestIsThisThreads) {
                /**
                 * The harvest is this thread's own, and whatever is being let
                 * go of down there can have a destructor that comes back to a
                 * queue. A guard that stood still here would never be
                 * answered, because the thread that could answer it is this
                 * one. Nobody else can walk in while the flag is up, and this
                 * thread is not going to be walking beside itself, so the
                 * count has nothing left to say.
                 */
                return;
            }
            std::this_thread::yield();
            continue;
        }
        if (limbo.state.compare_exchange_weak(seen, seen + 1,
                                              std::memory_order_acq_rel,
                                              std::memory_order_acquire)) {
            counted = true;
            return;
        }
        // compare_exchange has put the word it found back into `seen`.
    }
}

ConcurrentLinkedQueue::ReadGuard::~ReadGuard()
{
    Limbo& limbo = TheLimbo();
    if (counted) {
        limbo.state.fetch_sub(1, std::memory_order_acq_rel);
    }
    if (limbo.anyWaiting.load(std::memory_order_acquire)) {
        Reclaim();
    }
}

void ConcurrentLinkedQueue::Reclaim()
{
    Limbo& limbo = TheLimbo();
    if (! limbo.anyWaiting.load(std::memory_order_acquire)) {
        return;
    }

    /**
     * Being due never goes away again once it has happened: what was retired
     * before the epoch last moved stays older than the epoch for good.
     * Moving the epoch on lets nothing go by itself - it only says that a
     * moment at which nobody was inside the stretch has passed, and every
     * entry retired before it is old enough to be let go of at the next such
     * moment. So it needs no quietness of its own, and is done here where
     * nobody is held up.
     */
    const Long epoch = limbo.quietEpoch.fetch_add(1, std::memory_order_acq_rel) + 1;

    /**
     * A harvest lets go for good, so it may only run while nobody can be
     * inside the stretch - and that has to hold for the whole of it, not
     * merely at the head of it. Counting alone cannot arrange that: the
     * count would be read here and the entries let go of further down, and
     * a reader walking in between would stand there holding nothing but a
     * pointer to one of them, watching it go. The flag is what shuts the
     * stretch; see the note on Limbo. Nothing is shut, and no reader is held
     * up, unless there is something old enough to let go of.
     */
    if (limbo.oldestEpoch.load(std::memory_order_acquire) >= epoch) {
        return;
    }
    Long seen = limbo.state.load(std::memory_order_acquire);
    if (0 != (seen & Limbo::NoHarvest)) {
        // Somebody is inside the stretch, or another harvest is going on.
        // The lot stays where it is; the thread that walks out last - or the
        // harvest that is already going on - takes it.
        limbo.anyWaiting.store(true, std::memory_order_release);
        return;
    }
    if (0 == limbo.state.compare_exchange_strong(seen,
                                                 seen | Limbo::Harvesting,
                                                 std::memory_order_acq_rel,
                                                 std::memory_order_acquire)) {
        // A reader walked in between the word above and this exchange, or
        // another harvest got there first. Either way the harvest comes round
        // again: the reader that walked in will call it on its way out.
        return;
    }

    gTheHarvestIsThisThreads = true;
    std::vector<Node*> dueNodes;
    std::vector<IInterface*> dueThings;
    {
        std::lock_guard<std::mutex> held(limbo.guardian);

        /**
         * Both lists are retired in the order they are made, so their epochs
         * never go down, and this stops at the first one still too young.
         */
        size_t read = 0, kept = 0;
        for (; read < limbo.nodes.size(); read++) {
            if (limbo.nodes[read].first < epoch) {
                dueNodes.push_back(limbo.nodes[read].second);
            } else {
                limbo.nodes[kept++] = limbo.nodes[read];
            }
        }
        limbo.nodes.resize(kept);
        read = 0;
        kept = 0;
        for (; read < limbo.things.size(); read++) {
            if (limbo.things[read].first < epoch) {
                dueThings.push_back(limbo.things[read].second);
            } else {
                limbo.things[kept++] = limbo.things[read];
            }
        }
        limbo.things.resize(kept);

        Long oldest = Limbo::NoEpoch;
        for (size_t k = 0; k < limbo.nodes.size(); k++) {
            if (limbo.nodes[k].first < oldest) {
                oldest = limbo.nodes[k].first;
            }
        }
        for (size_t k = 0; k < limbo.things.size(); k++) {
            if (limbo.things[k].first < oldest) {
                oldest = limbo.things[k].first;
            }
        }
        limbo.oldestEpoch.store(oldest, std::memory_order_release);
        if (limbo.nodes.empty() && limbo.things.empty()) {
            limbo.anyWaiting.store(false, std::memory_order_release);
        }
    }
    for (size_t i = 0; i < dueNodes.size(); i++) {
        REFCOUNT_RELEASE(dueNodes[i]);
    }
    for (size_t i = 0; i < dueThings.size(); i++) {
        REFCOUNT_RELEASE(dueThings[i]);
    }
    // Only now may a reader walk in. Everything that has just been let go of
    // was already out of every slot when it came here, so a reader that
    // comes now cannot come by it - see the note on Limbo.
    limbo.state.fetch_and(Limbo::NoHarvest, std::memory_order_release);
    gTheHarvestIsThisThreads = false;
}

void ConcurrentLinkedQueue::HandOver(
    /* [in] */ Node* former)
{
    if (nullptr == former) {
        return;
    }
    REFCOUNT_ADD(former);
    REFCOUNT_RELEASE(former);

    Limbo& limbo = TheLimbo();
    const Long epoch = limbo.quietEpoch.load(std::memory_order_acquire);
    {
        std::lock_guard<std::mutex> held(limbo.guardian);
        limbo.nodes.push_back(std::make_pair(epoch, former));
    }
    /**
     * What the harvest looks at to see whether anything is old enough to let
     * go of. A push that loses this race can only leave it too new, which
     * makes the harvest wait one round longer than it had to - and the round
     * after it the epoch has moved on past it anyway.
     */
    Long wasOldest = limbo.oldestEpoch.load(std::memory_order_relaxed);
    if (epoch < wasOldest) {
        limbo.oldestEpoch.store(epoch, std::memory_order_relaxed);
    }
    limbo.anyWaiting.store(true, std::memory_order_release);
    Reclaim();
}

void ConcurrentLinkedQueue::HandOver(
    /* [in] */ IInterface* former)
{
    if (nullptr == former) {
        return;
    }
    REFCOUNT_ADD(former);
    REFCOUNT_RELEASE(former);

    Limbo& limbo = TheLimbo();
    const Long epoch = limbo.quietEpoch.load(std::memory_order_acquire);
    {
        std::lock_guard<std::mutex> held(limbo.guardian);
        limbo.things.push_back(std::make_pair(epoch, former));
    }
    /**
     * What the harvest looks at to see whether anything is old enough to let
     * go of. A push that loses this race can only leave it too new, which
     * makes the harvest wait one round longer than it had to - and the round
     * after it the epoch has moved on past it anyway.
     */
    Long wasOldest = limbo.oldestEpoch.load(std::memory_order_relaxed);
    if (epoch < wasOldest) {
        limbo.oldestEpoch.store(epoch, std::memory_order_relaxed);
    }
    limbo.anyWaiting.store(true, std::memory_order_release);
    Reclaim();
}

void ConcurrentLinkedQueue::TakeTheThingOutOf(
    /* [in] */ Node* node)
{
    AutoPtr<IInterface> former = ReadTheItemOf(node);
    if (nullptr == former) {
        return;
    }
    /**
     * The reference the slot itself holds goes over into the limbo with the
     * HandOver of whoever wins the race for the slot below, so the slot is
     * only ever emptied by the CAS that wins it. Emptying it here as well -
     * which is what letting go of it without a CAS does - hands out one
     * release too many when the race is lost, and what was held by the slot
     * is then let go of once too often.
     */
    CasItem(node, former, nullptr);
}

AutoPtr<ConcurrentLinkedQueue::Node> ConcurrentLinkedQueue::ReadTheHead()
{
    ReadGuard guard;
    AutoPtr<Node> answer;
    VOLATILE_GET(answer, mHead);
    return answer;
}

AutoPtr<ConcurrentLinkedQueue::Node> ConcurrentLinkedQueue::ReadTheTail()
{
    ReadGuard guard;
    AutoPtr<Node> answer;
    VOLATILE_GET(answer, mTail);
    return answer;
}

AutoPtr<ConcurrentLinkedQueue::Node> ConcurrentLinkedQueue::ReadTheNextOf(
    /* [in] */ Node* p)
{
    ReadGuard guard;
    AutoPtr<Node> answer;
    VOLATILE_GET(answer, p->mNext);
    return answer;
}

AutoPtr<IInterface> ConcurrentLinkedQueue::ReadTheItemOf(
    /* [in] */ Node* p)
{
    ReadGuard guard;
    AutoPtr<IInterface> answer;
    VOLATILE_GET(answer, p->mItem);
    return answer;
}

AutoPtr<ConcurrentLinkedQueue::Node> ConcurrentLinkedQueue::NewNode(
    /* [in] */ IInterface* item)
{
    AutoPtr<Node> node = new Node();
    PUT_OBJECT(node, mItem, item);
    return node;
}

Boolean ConcurrentLinkedQueue::CasItem(
    /* [in] */ Node* node,
    /* [in] */ IInterface* cmp,
    /* [in] */ IInterface* val)
{
    /**
     * The reference the slot is going to own is taken BEFORE the swap. The
     * other order lets another thread read the new value out of the slot and
     * let go of it while its count still does not have the slot's own, so the
     * last of those drops reaches zero with the slot still pointing at it -
     * the same shape B276 had in ConcurrentHashMap, see CasTabAt there.
     */
    Boolean changes = (cmp != val);
    if (changes) {
        REFCOUNT_ADD(val);
    }
    Boolean success = COMPARE_AND_SWAP_OBJECT(node, mItem, cmp, val);
    if (!success) {
        if (changes) {
            REFCOUNT_RELEASE(val);
        }
        return false;
    }
    if (changes) {
        HandOver(cmp);
    }
    return true;
}

void ConcurrentLinkedQueue::LazySetNext(
    /* [in] */ Node* node,
    /* [in] */ Node* val)
{
    PUT_ORDERED_OBJECT(node, mNext, val);
}

void ConcurrentLinkedQueue::LazySetOff(
    /* [in] */ Node* node,
    /* [in] */ Boolean val)
{
    PUT_ORDERED_OBJECT(node, mIsOff, val);
}

Boolean ConcurrentLinkedQueue::CasNext(
    /* [in] */ Node* node,
    /* [in] */ Node* cmp,
    /* [in] */ Node* val)
{
    /** The same order, and for the same reason, as in CasItem. */
    Boolean changes = (cmp != val);
    if (changes) {
        REFCOUNT_ADD(val);
    }
    Boolean success = COMPARE_AND_SWAP_OBJECT(node, mNext, cmp, val);
    if (!success) {
        if (changes) {
            REFCOUNT_RELEASE(val);
        }
        return false;
    }
    if (changes) {
        HandOver(cmp);
    }
    return true;
}

ECode ConcurrentLinkedQueue::Constructor()
{
    AutoPtr<Node> node = NewNode(nullptr);
    VOLATILE_SET(mHead, node);
    VOLATILE_SET(mTail, node);
    return NOERROR;
}

ECode ConcurrentLinkedQueue::Constructor(
    /* [in] */ ICollection* c)
{
    /**
     * Nothing to gather the things out of is refused: java/util/concurrent/
     * ConcurrentLinkedQueue.java answers a NullPointerException there, and
     * walking a gathering that is not there would read through nothing at
     * all. It used to crash the process instead.
     */
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<Node> h, t;
    FOR_EACH(IInterface*, e, , c)
    {
        if (nullptr == e) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<Node> newNode = NewNode(e);
        if (nullptr == h) {
            h = t = newNode;
        } else {
            LazySetNext(t, newNode);
            t = newNode;
        }
    }
    END_FOR_EACH();
    if (nullptr == h) {
        h = t = NewNode(nullptr);
    }
    VOLATILE_SET(mHead, h);
    VOLATILE_SET(mTail, t);
    return NOERROR;
}

ECode ConcurrentLinkedQueue::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return Offer(e, changed);
}

void ConcurrentLinkedQueue::UpdateHead(
    /* [in] */ Node* h,
    /* [in] */ Node* p)
{
    if (h != p && CasHead(h, p)) {
        LazySetOff(h, true);
    }
}

AutoPtr<ConcurrentLinkedQueue::Node> ConcurrentLinkedQueue::Succ(
    /* [in] */ Node* p)
{
    VOLATILE_GET(Boolean off, p->mIsOff);
    AutoPtr<Node> next;
    if (off) {
        next = ReadTheHead();
    } else {
        next = ReadTheNextOf(p);
    }
    return next;
}

ECode ConcurrentLinkedQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<Node> newNode = NewNode(e);

    AutoPtr<Node> t = ReadTheTail();
    for (AutoPtr<Node> p = t;;) {
        AutoPtr<Node> q = ReadTheNextOf(p);
        if (nullptr == q) {
            // p is last node
            if (CasNext(p, nullptr, newNode)) {
                // Successful CAS is the linearization point
                // for e to become an element of this queue,
                // and for newNode to become "live".
                if (p != t) {             // hop two nodes at a time
                    CasTail(t, newNode);  // Failure is OK.
                }
                if (nullptr != changed) {
                    *changed = true;
                }
                return NOERROR;
            }
            // Lost CAS race to another thread; re-read next
        } else {
            VOLATILE_GET(Boolean off, p->mIsOff);
            if (off) {
                // We have fallen off list.  If tail is unchanged, it
                // will also be off-list, in which case we need to
                // jump to head, from which all live nodes are always
                // reachable.  Else the new tail is a better bet.
                AutoPtr<Node> oldT = t;
                t = ReadTheTail();
                if (oldT != t) {
                    p = t;
                } else {
                    p = ReadTheHead();
                }
            } else {
                // Check for tail updates after two hops.
                if (p != t) {
                    AutoPtr<Node> oldT = t;
                    t = ReadTheTail();
                    p = (oldT != t) ? t : q;
                } else {
                    p = q;
                }
            }
        }
    }
}

ECode ConcurrentLinkedQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
RESTART_FROM_HEAD:
    for (;;) {
        AutoPtr<Node> h = ReadTheHead();
        for (AutoPtr<Node> p = h, q;;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);

            if (nullptr != item && CasItem(p, item, nullptr)) {
                // Successful CAS is the linearization point
                // for item to be removed from this queue.
                if (p != h) {  // hop two nodes at a time
                    q = ReadTheNextOf(p);
                    UpdateHead(h, (nullptr != q) ? q : p);
                }
                head = item;
                return NOERROR;
            } else {
                q = ReadTheNextOf(p);
                if (nullptr == q) {
                    UpdateHead(h, p);
                    head = nullptr;
                    return NOERROR;
                } else {
                    VOLATILE_GET(Boolean off, p->mIsOff);
                    if (off) {
                        goto RESTART_FROM_HEAD;
                    } else {
                        p = q;
                    }
                }
            }
        }
    }
}

ECode ConcurrentLinkedQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
RESTART_FROM_HEAD:
    for (;;) {
        AutoPtr<Node> h = ReadTheHead();
        for (AutoPtr<Node> p = h, q;;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item) {
                UpdateHead(h, p);
                head = std::move(item);
                return NOERROR;
            } else {
                q = ReadTheNextOf(p);
                if (nullptr == q) {
                    UpdateHead(h, p);
                    head = std::move(item);
                    return NOERROR;
                } else {
                    VOLATILE_GET(Boolean off, p->mIsOff);
                    if (off) {
                        goto RESTART_FROM_HEAD;
                    } else {
                        p = q;
                    }
                }
            }
        }
    }
}

AutoPtr<ConcurrentLinkedQueue::Node> ConcurrentLinkedQueue::First()
{
RESTART_FROM_HEAD:
    for (;;) {
        AutoPtr<Node> h = ReadTheHead();
        for (AutoPtr<Node> p = h, q;;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            Boolean hasItem = nullptr != item;
            if (hasItem) {
                UpdateHead(h, p);
                return p;
            } else {
                q = ReadTheNextOf(p);
                if (nullptr == q) {
                    UpdateHead(h, p);
                    return nullptr;
                } else {
                    VOLATILE_GET(Boolean off, p->mIsOff);
                    if (off) {
                        goto RESTART_FROM_HEAD;
                    } else {
                        p = q;
                    }
                }
            }
        }
    }
}

ECode ConcurrentLinkedQueue::IsEmpty(
    /* [out] */ Boolean& empty)
{
    empty = nullptr == First();
    return NOERROR;
}

ECode ConcurrentLinkedQueue::GetSize(
    /* [out] */ Integer& size)
{
RESTART_FROM_HEAD:
    for (;;) {
        Integer count = 0;
        for (AutoPtr<Node> p = First(); nullptr != p;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item) {
                if (++count == IInteger::MAX_VALUE) {
                    break;
                }
            }
            VOLATILE_GET(Boolean off, p->mIsOff);
            if (off) {
                goto RESTART_FROM_HEAD;
            }
            p = ReadTheNextOf(p);
        }
        size = count;
        return NOERROR;
    }
}

ECode ConcurrentLinkedQueue::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (nullptr != obj) {
        for (AutoPtr<Node> p = First(); nullptr != p; p = Succ(p)) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item && Object::Equals(obj, item)) {
                result = true;
                return NOERROR;
            }
        }
    }
    result = false;
    return NOERROR;
}

ECode ConcurrentLinkedQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr != obj) {
        AutoPtr<Node> next, pred;
        for (AutoPtr<Node> p = First(); nullptr != p; pred = p, p = next) {
            Boolean removed = false;
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item) {
                if (!Object::Equals(obj, item)) {
                    next = Succ(p);
                    continue;
                }
                removed = CasItem(p, item, nullptr);
            }

            next = Succ(p);
            if (nullptr != pred && nullptr != next) {  // unlink
                CasNext(pred, p, next);
            }
            if (removed) {
                if (nullptr != changed) {
                    *changed = true;
                }
                return NOERROR;
            }
        }
    }
    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

ECode ConcurrentLinkedQueue::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    if (c == (ICollection*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Copy c into a private chain of Nodes
    AutoPtr<Node> beginningOfTheEnd, last;
    FOR_EACH(IInterface*, e, , c)
    {
        if (nullptr == e) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<Node> newNode = NewNode(e);
        if (nullptr == beginningOfTheEnd) {
            beginningOfTheEnd = last = newNode;
        } else {
            LazySetNext(last, newNode);
            last = newNode;
        }
    }
    END_FOR_EACH()
    if (nullptr == beginningOfTheEnd) {
        if (nullptr != changed) {
            *changed = false;
        }
        return NOERROR;
    }

    // Atomically append the chain at the tail of this collection
    AutoPtr<Node> t = ReadTheTail();
    for (AutoPtr<Node> p = t;;) {
        AutoPtr<Node> q = ReadTheNextOf(p);
        if (nullptr == q) {
            // p is last node
            if (CasNext(p, nullptr, beginningOfTheEnd)) {
                // Successful CAS is the linearization point
                // for all elements to be added to this queue.
                if (!CasTail(t, last)) {
                    // Try a little harder to update tail,
                    // since we may be adding many elements.
                    t = ReadTheTail();
                    VOLATILE_GET(Node * next, last->mNext);
                    if (nullptr == next) {
                        CasTail(t, last);
                    }
                }
                if (nullptr != changed) {
                    *changed = true;
                }
                return NOERROR;
            }
            // Lost CAS race to another thread; re-read next
        } else {
            VOLATILE_GET(Boolean off, p->mIsOff);
            if (off) {
                // We have fallen off list.  If tail is unchanged, it
                // will also be off-list, in which case we need to
                // jump to head, from which all live nodes are always
                // reachable.  Else the new tail is a better bet.
                AutoPtr<Node> oldT = t;
                t = ReadTheTail();
                if (oldT != t) {
                    p = t;
                } else {
                    p = ReadTheHead();
                }
            } else {
                // Check for tail updates after two hops.
                if (p != t) {
                    AutoPtr<Node> oldT = t;
                    t = ReadTheTail();
                    p = (oldT != t) ? t : q;
                } else {
                    p = q;
                }
            }
        }
    }
}

ECode ConcurrentLinkedQueue::ToString(
    /* [out] */ String& desc)
{
    Array<String> a;
    Array<String>* aHeld = nullptr;
RESTART_FROM_HEAD:
    for (;;) {
        Integer charLength = 0;
        Integer size = 0;
        for (AutoPtr<Node> p = First(); nullptr != p;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item) {
                if (a.IsNull()) {
                    a = Array<String>(4);

                    if (a.IsNull()) {
                        return E_OUT_OF_MEMORY_ERROR;
                    }
                } else if (size == a.GetLength()) {
                    Arrays::CopyOf(a, 2 * size, &aHeld);
                    if (nullptr != aHeld) {
                        a = *aHeld;
                        delete aHeld;
                    }
                }
                String s = Object::ToString(item);
                a[size++] = s;
                charLength += s.GetLength();
            }
            VOLATILE_GET(Boolean off, p->mIsOff);
            if (off) {
                goto RESTART_FROM_HEAD;
            }
            p = ReadTheNextOf(p);
        }

        if (size == 0) {
            desc = "[]";
            return NOERROR;
        }

        desc = Helpers::ToString(a, size, charLength);
        return NOERROR;
    }
}

Array<IInterface*> ConcurrentLinkedQueue::ToArrayInternal()
{
    Array<IInterface*> x;
    Array<IInterface*>* xHeld = nullptr;
RESTART_FROM_HEAD:
    for (;;) {
        Integer size = 0;
        for (AutoPtr<Node> p = First(); nullptr != p;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item) {
                if (x.IsNull()) {
                    x = Array<IInterface*>(4);

                    if (x.IsNull()) {
                        return x;
                    }
                } else if (size == x.GetLength()) {
                    Arrays::CopyOf(x, 2 * (size + 4), &xHeld);
                    if (nullptr != xHeld) {
                        x = *xHeld;
                        delete xHeld;
                    }
                }
                x.Set(size++, item);
            }
            VOLATILE_GET(Boolean off, p->mIsOff);
            if (off) {
                goto RESTART_FROM_HEAD;
            }
            p = ReadTheNextOf(p);
        }
        if (x.IsNull()) {
            return Array<IInterface*>(0);
        }
        if (size == x.GetLength()) {
            return x;
        } else {
            Arrays::CopyOf(x, size, &xHeld);
            if (nullptr != xHeld) {
                x = *xHeld;
                delete xHeld;
            }
            return x;
        }
    }
}

Array<IInterface*> ConcurrentLinkedQueue::ToArrayInternal(
    /* [in] */ const InterfaceID& iid)
{
    Array<IInterface*> x;
    Array<IInterface*>* xHeld = nullptr;
RESTART_FROM_HEAD:
    for (;;) {
        Integer size = 0;
        for (AutoPtr<Node> p = First(); nullptr != p;) {
            AutoPtr<IInterface> item = ReadTheItemOf(p);
            if (nullptr != item) {
                if (x.IsNull()) {
                    x = Array<IInterface*>(4);

                    if (x.IsNull()) {
                        return x;
                    }
                } else if (size == x.GetLength()) {
                    Arrays::CopyOf(x, 2 * (size + 4), &xHeld);
                    if (nullptr != xHeld) {
                        x = *xHeld;
                        delete xHeld;
                    }
                }
                x.Set(size++, item->Probe(iid));
            }
            VOLATILE_GET(Boolean off, p->mIsOff);
            if (off) {
                goto RESTART_FROM_HEAD;
            }
            p = ReadTheNextOf(p);
        }
        if (x.IsNull()) {
            return Array<IInterface*>(0);
        }
        if (size == x.GetLength()) {
            return x;
        } else {
            Arrays::CopyOf(x, size, &xHeld);
            if (nullptr != xHeld) {
                x = *xHeld;
                delete xHeld;
            }
            return x;
        }
    }
}

ECode ConcurrentLinkedQueue::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(ToArrayInternal());
    return NOERROR;
}

ECode ConcurrentLinkedQueue::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(ToArrayInternal(iid));
    return NOERROR;
}

ECode ConcurrentLinkedQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new Itr(this);
    return NOERROR;
}

Boolean ConcurrentLinkedQueue::CasTail(
    /* [in] */ Node* cmp,
    /* [in] */ Node* val)
{
    /** The same order, and for the same reason, as in CasItem. */
    Boolean changes = (cmp != val);
    if (changes) {
        REFCOUNT_ADD(val);
    }
    Boolean success = COMPARE_AND_SWAP_OBJECT(this, mTail, cmp, val);
    if (!success) {
        if (changes) {
            REFCOUNT_RELEASE(val);
        }
        return false;
    }
    if (changes) {
        HandOver(cmp);
    }
    return true;
}

Boolean ConcurrentLinkedQueue::CasHead(
    /* [in] */ Node* cmp,
    /* [in] */ Node* val)
{
    /** The same order, and for the same reason, as in CasItem. */
    Boolean changes = (cmp != val);
    if (changes) {
        REFCOUNT_ADD(val);
    }
    Boolean success = COMPARE_AND_SWAP_OBJECT(this, mHead, cmp, val);
    if (!success) {
        if (changes) {
            REFCOUNT_RELEASE(val);
        }
        return false;
    }
    if (changes) {
        HandOver(cmp);
    }
    return true;
}

ECode ConcurrentLinkedQueue::Clear()
{
    return AbstractQueue::Clear();
}

ECode ConcurrentLinkedQueue::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractQueue::ContainsAll(c, result);
}

ECode ConcurrentLinkedQueue::Element(
    /* [out] */ AutoPtr<IInterface>& head)
{
    return AbstractQueue::Element(head);
}

ECode ConcurrentLinkedQueue::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return AbstractQueue::Equals(obj, result);
}

ECode ConcurrentLinkedQueue::GetHashCode(
    /* [out] */ Long& hash)
{
    return AbstractQueue::GetHashCode(hash);
}

ECode ConcurrentLinkedQueue::Remove(
    /* [out] */ IInterface** head)
{
    return AbstractQueue::Remove(head);
}

ECode ConcurrentLinkedQueue::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractQueue::RemoveAll(c, changed);
}

ECode ConcurrentLinkedQueue::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractQueue::RetainAll(c, changed);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(ConcurrentLinkedQueue::Itr, LightRefBase, IIterator);

ConcurrentLinkedQueue::Itr::Itr(
    /* [in] */ ConcurrentLinkedQueue* owner)
    : mOwner(owner)
{
RESTART_FROM_HEAD:
    for (;;) {
        AutoPtr<Node> h, p, q;
        h = mOwner->ReadTheHead();
        for (p = h;; p = q) {
            AutoPtr<IInterface> item = mOwner->ReadTheItemOf(p);
            if (nullptr != item) {
                mNextNode = p;
                mNextItem = item;
                break;
            }
            q = mOwner->ReadTheNextOf(p);
            if (nullptr == q) {
                break;
            } else {
                VOLATILE_GET(Boolean off, p->mIsOff);
                if (off) {
                    goto RESTART_FROM_HEAD;
                }
            }
        }
        mOwner->UpdateHead(h, p);
        return;
    }
}

ECode ConcurrentLinkedQueue::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = nullptr != mNextItem;
    return NOERROR;
}

ECode ConcurrentLinkedQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> pred = mNextNode;
    if (nullptr == pred) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastRet = pred;
    AutoPtr<IInterface> item;

    for (AutoPtr<Node> p = mOwner->Succ(pred), q;; p = q) {
        if (nullptr == p) {
            mNextNode = p;
            object = mNextItem;
            mNextItem = item;
            return NOERROR;
        }
        item = mOwner->ReadTheItemOf(p);
        if (nullptr != item) {
            mNextNode = p;
            object = mNextItem;
            mNextItem = item;
            return NOERROR;
        }
        // unlink deleted nodes
        if (nullptr != (q = mOwner->Succ(p))) {
            CasNext(pred, p, q);
        }
    }
}

ECode ConcurrentLinkedQueue::Itr::Remove()
{
    AutoPtr<Node> l = mLastRet;
    if (nullptr == l) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    // rely on a future traversal to relink.
    mOwner->TakeTheThingOutOf(l);
    mLastRet = nullptr;
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
