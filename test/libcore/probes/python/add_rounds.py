import io
import sys

PATH = "/home/xilong/como/como/test/libcore/como/util/concurrent/soak/main.cpp"
src = io.open(PATH, encoding="utf-8").read()

ROUNDS = r'''
//-------------------------------------------------------------------------
// The round over the boxes with stamps and marks and slots
//-------------------------------------------------------------------------

/** How a boxed Integer is read back, nothing standing for nothing yet. */
static Long ValueOfBoxed(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return -1;
    }
    AutoPtr<IInteger> boxed = IInteger::Probe(obj);
    if (nullptr == boxed.Get()) {
        return -1;
    }
    Integer value = -1;
    if (FAILED(boxed->GetValue(value))) {
        return -1;
    }
    return value;
}

/**
 * The array of atomic references: every thread raises the cell it stands on
 * by one through a compare-and-set loop, so however the threads interleave,
 * the cells together hold exactly what all of them raised - and every slot
 * keeps to the length it was made with.
 */
static void RoundOverTheStampedBoxes(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    // The array of atomic references.
    {
        const Integer CELLS = threads + 4;
        AutoPtr<IAtomicReferenceArray> cells;
        if (FAILED(CAtomicReferenceArray::New(CELLS, IID_IAtomicReferenceArray,
                (IInterface**)&cells)) || nullptr == cells) {
            found.callsRefused++;
            return;
        }
        Integer length = -1;
        if (FAILED(cells->GetLength(length)) || length != CELLS) {
            found.stampedSaidOtherwise++;
        }
        std::atomic<Long> raised(0);
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&cells, &raised, i, number, CELLS] {
                for (Integer j = 0; j < number; j++) {
                    Integer cell = (Integer)(((Long)i * number + j) % CELLS);
                    for (Integer tries = 0; tries < 100000; tries++) {
                        AutoPtr<IInterface> was;
                        cells->Get(cell, was);
                        Long held = ValueOfBoxed(was.Get());
                        if (held < 0) {
                            held = 0;
                        }
                        AutoPtr<IInterface> next;
                        CInteger::New((Integer)(held + 1), IID_IInteger,
                                (IInterface**)&next);
                        Boolean went = false;
                        if (FAILED(cells->CompareAndSet(cell, was.Get(),
                                next.Get(), &went))) {
                            return;
                        }
                        if (went) {
                            raised++;
                            break;
                        }
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Long sum = 0;
        for (Integer cell = 0; cell < CELLS; cell++) {
            AutoPtr<IInterface> was;
            cells->Get(cell, was);
            Long held = ValueOfBoxed(was.Get());
            if (held < 0) {
                held = 0;
            }
            sum += held;
        }
        if (sum != raised.load()) {
            found.stampedSaidOtherwise++;
        }
        found.addedToTotals += raised.load();
    }

    // The reference with a stamp: the stamp is the count of the times the
    // pair was moved, so the stamp at the end says exactly how many moves
    // were made, whoever made them.
    {
        AutoPtr<IAtomicStampedReference> box;
        if (FAILED(CAtomicStampedReference::New(
                IID_IAtomicStampedReference, (IInterface**)&box))
                || nullptr == box) {
            found.callsRefused++;
            return;
        }
        AutoPtr<IInterface> first;
        CInteger::New(0, IID_IInteger, (IInterface**)&first);
        box->Set(first.Get(), 0);
        std::atomic<Long> moved(0);
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&box, &moved, i, number] {
                for (Integer j = 0; j < number; j++) {
                    for (Integer tries = 0; tries < 100000; tries++) {
                        AutoPtr<IInterface> was;
                        Integer stamp = -1;
                        box->Get(was, stamp);
                        Long held = ValueOfBoxed(was.Get());
                        if (held < 0 || stamp < 0) {
                            return;
                        }
                        AutoPtr<IInterface> next;
                        CInteger::New((Integer)(held + 1), IID_IInteger,
                                (IInterface**)&next);
                        Boolean went = false;
                        if (FAILED(box->CompareAndSet(was.Get(), next.Get(),
                                stamp, stamp + 1, &went))) {
                            return;
                        }
                        if (went) {
                            moved++;
                            break;
                        }
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Integer stampAtTheEnd = -1;
        box->GetStamp(stampAtTheEnd);
        if (stampAtTheEnd != (Integer)moved.load()) {
            found.stampedSaidOtherwise++;
        }
    }

    // The reference with a mark: threads move the value on and leave the
    // mark as they found it or set it; at the end the box holds a thing.
    {
        AutoPtr<IAtomicMarkableReference> box;
        if (FAILED(CAtomicMarkableReference::New(
                IID_IAtomicMarkableReference, (IInterface**)&box))
                || nullptr == box) {
            found.callsRefused++;
            return;
        }
        AutoPtr<IInterface> first;
        CInteger::New(0, IID_IInteger, (IInterface**)&first);
        box->Set(first.Get(), false);
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&box, i, number] {
                for (Integer j = 0; j < number; j++) {
                    for (Integer tries = 0; tries < 100000; tries++) {
                        AutoPtr<IInterface> was;
                        Boolean marked = false;
                        box->Get(was, marked);
                        Long held = ValueOfBoxed(was.Get());
                        if (held < 0) {
                            return;
                        }
                        AutoPtr<IInterface> next;
                        CInteger::New((Integer)(held + 1), IID_IInteger,
                                (IInterface**)&next);
                        Boolean went = false;
                        if (FAILED(box->CompareAndSet(was.Get(), next.Get(),
                                marked, (j % 2) == 0, &went))) {
                            return;
                        }
                        if (went) {
                            break;
                        }
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        AutoPtr<IInterface> heldAtTheEnd;
        box->GetReference(heldAtTheEnd);
        if (nullptr == heldAtTheEnd.Get()) {
            found.stampedSaidOtherwise++;
        }
    }
}

//-------------------------------------------------------------------------
// The round over the queue of things that come due
//-------------------------------------------------------------------------

namespace {

/**
 * A thing that comes due millis after it was made, and says so: what the
 * DelayQueue asks of what stands in it.
 */
class SoakDelay
    : public SyncObject
    , public IDelayed
{
public:
    SoakDelay(
        /* [in] */ Integer which,
        /* [in] */ Long millis)
        : mWhich(which)
        , mEnd(NowNanos() + millis * 1000000LL)
    {}

    COMO_INTERFACE_DECL();

    ECode GetDelay(
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& delay) override
    {
        if (nullptr == unit) {
            return E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<ITimeUnit> nanos;
        CTimeUnit::New(ITimeUnit::NANOSECONDS, IID_ITimeUnit,
                (IInterface**)&nanos);
        return unit->Convert(mEnd - NowNanos(), nanos, delay);
    }

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        SoakDelay* that = (SoakDelay*)IDelayed::Probe(other);
        if (nullptr == that) {
            return E_CLASS_CAST_EXCEPTION;
        }
        result = (mEnd < that->mEnd) ? -1 : ((mEnd == that->mEnd) ? 0 : 1);
        return NOERROR;
    }

    /** How long it still has, in milliseconds. */
    Long MillisStillToGo()
    {
        return (mEnd - NowNanos()) / 1000000LL;
    }

    Integer mWhich;
    Long mEnd;
};

COMO_INTERFACE_IMPL_1(SoakDelay, SyncObject, IDelayed);

}  // namespace

/**
 * The DelayQueue: what is put in comes out when it comes due and not before,
 * everything that was put in comes out exactly once, and nothing stands in
 * the queue once all of it is due and taken.
 */
static void RoundOverTheDelays(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<IBlockingQueue> queue;
    if (FAILED(CDelayQueue::New(IID_IBlockingQueue,
            (IInterface**)&queue)) || nullptr == queue) {
        found.callsRefused++;
        return;
    }
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    AutoPtr<ITimeUnit> millis;
    if (FAILED(CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis)) || nullptr == millis) {
        found.callsRefused++;
        return;
    }

    const Long expected = (Long)threads * number;
    std::atomic<Long> produced(0);
    std::atomic<Long> taken(0);
    std::atomic<Long> handedBeforeDue(0);

    std::vector<AutoPtr<Thread>> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&queue, &produced, i, number] {
            for (Integer j = 0; j < number; j++) {
                // Every thread's things come due in a stretch of its own, so
                // the queue keeps them apart by their times, and some come
                // due while the round still runs.
                Long delay = 1 + (Long)((i + j) % 5) * 10;
                SoakDelay* thing = new SoakDelay(i * number + j, delay);
                AutoPtr<IInterface> held(thing);
                if (FAILED(queue->Put(held.Get()))) {
                    return;
                }
                produced++;
            }
        }));
    }
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&queue, millis, &taken, &handedBeforeDue,
                expected] {
            std::chrono::steady_clock::time_point giveUpAt =
                    std::chrono::steady_clock::now()
                    + std::chrono::seconds(30);
            while (taken.load() < expected
                    && std::chrono::steady_clock::now() < giveUpAt) {
                AutoPtr<IInterface> head;
                ECode ec = queue->Poll(2, millis, head);
                if (FAILED(ec)) {
                    return;
                }
                if (nullptr == head.Get()) {
                    continue;
                }
                SoakDelay* thing = (SoakDelay*)IDelayed::Probe(head.Get());
                if (nullptr != thing && thing->MillisStillToGo() > 0) {
                    // Handed over before it came due, which the queue never
                    // does: what stands in it waits for its time.
                    handedBeforeDue++;
                }
                taken++;
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }

    if (produced.load() != expected) {
        found.lostFromDelays++;
    }
    if (taken.load() != expected) {
        found.lostFromDelays++;
    }
    if (handedBeforeDue.load() != 0) {
        found.earlyFromDelays += handedBeforeDue.load();
    }
    Integer size = -1;
    if (FAILED(asCollection->GetSize(size)) || size != 0) {
        found.lostFromDelays++;
    }
    found.putInQueues += expected;
}

'''

anchor = "        RoundOverTheCopiesAndTheKeys(asked.threads, number, found);"
assert anchor in src, "anchor missing"
src = src.replace(anchor, ROUNDS + anchor, 1)
io.open(PATH, "w", encoding="utf-8", newline="").write(src)
print("rounds inserted")
