//=========================================================================

/**
 * What is asked of a lock that is taken with a number by way of a receipt:
 * CStampedLock, the counterpart of java.util.concurrent.locks.StampedLock.
 *
 * Every number here that says what java answers was run on a JDK on this
 * machine first (/home/xilong/hd8t/tmp/jprobe/St1.java, St2.java), including
 * the ones about reading with a hope going bad, the ones about changing what a
 * stamp is the receipt of, and the ones about what is answered for a stamp that
 * is no receipt of anything. The numbers in the waiting cases are this
 * machine's, not java's.
 *
 * Three ways of taking it: writing, which one thread does at a time; reading,
 * which any number of threads do at once; and reading with a hope, which takes
 * nothing at all. It is not reentrant - a thread that takes the same one twice
 * holds it twice - and a stamp is a receipt, so any thread may hand one back.
 */
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.locks.CStampedLock.h"
#include "como.util.concurrent.locks.ICondition.h"
#include "como.util.concurrent.locks.ILock.h"
#include "como.util.concurrent.locks.IReadWriteLock.h"
#include "como.util.concurrent.locks.IStampedLock.h"

#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <chrono>
#include <mutex>
#include <vector>

using namespace como;
using namespace std;

using como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::locks::CStampedLock;
using como::util::concurrent::locks::ICondition;
using como::util::concurrent::locks::ILock;
using como::util::concurrent::locks::IID_IStampedLock;
using como::util::concurrent::locks::IReadWriteLock;
using como::util::concurrent::locks::IStampedLock;

static AutoPtr<IStampedLock> NewStampedLock()
{
    AutoPtr<IStampedLock> lock;
    CStampedLock::New(IID_IStampedLock, (IInterface**)&lock);
    return lock;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

static Long MillisecondsSince(
    /* [in] */ std::chrono::steady_clock::time_point since)
{
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - since).count();
}

/** What is asked of it, in the order
 * written with / read with / how many read with it. */
static void Ask(
    /* [in] */ IStampedLock* lock,
    /* [out] */ Boolean& written,
    /* [out] */ Boolean& read,
    /* [out] */ Integer& readers)
{
    ASSERT_EQ(NOERROR, lock->IsWriteLocked(written));
    ASSERT_EQ(NOERROR, lock->IsReadLocked(read));
    ASSERT_EQ(NOERROR, lock->GetReadLockCount(readers));
}

//-------------------------------------------------------------------------

/**
 * What one that no thread holds is asked for.
 */
TEST(StampedLockTest, WhatIsAskedOfOneNoThreadHolds)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    Boolean written = true, read = true;
    Integer readers = -1;
    Ask(lock, written, read, readers);
    EXPECT_FALSE(written);
    EXPECT_FALSE(read);
    EXPECT_EQ(0, readers);

    // There is hope while no thread writes with it.
    Long hoped = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(hoped));
    EXPECT_NE(0, hoped);

    Boolean valid = false;
    EXPECT_EQ(NOERROR, lock->Validate(hoped, valid));
    EXPECT_TRUE(valid);

    // Nothing is no stamp at all, and is answered as no good.
    EXPECT_EQ(NOERROR, lock->Validate(0, valid));
    EXPECT_FALSE(valid);
}

/**
 * Taking it in the way that is written with: what is answered, and what is
 * kept out while it is held.
 */
TEST(StampedLockTest, TakingItInTheWayThatIsWrittenWith)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    Long before = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(before));
    EXPECT_NE(0, before);

    Long stamp = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(stamp));
    EXPECT_NE(0, stamp);

    Boolean written = false, read = true;
    Integer readers = -1;
    Ask(lock, written, read, readers);
    EXPECT_TRUE(written);
    EXPECT_FALSE(read);
    EXPECT_EQ(0, readers);

    // No hope, and nothing may be taken, while a thread writes with it.
    Long hoped = -1;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(hoped));
    EXPECT_EQ(0, hoped);

    Long asked = -1;
    EXPECT_EQ(NOERROR, lock->TryReadLock(asked));
    EXPECT_EQ(0, asked);
    asked = -1;
    EXPECT_EQ(NOERROR, lock->TryWriteLock(asked));
    EXPECT_EQ(0, asked);

    Boolean valid = true;
    EXPECT_EQ(NOERROR, lock->Validate(before, valid));
    EXPECT_FALSE(valid) << "a thread has written since";
    // A stamp of writing is good while it is held, which is what java answers
    // too.
    EXPECT_EQ(NOERROR, lock->Validate(stamp, valid));
    EXPECT_TRUE(valid);

    EXPECT_EQ(NOERROR, lock->UnlockWrite(stamp));
    Ask(lock, written, read, readers);
    EXPECT_FALSE(written);

    // It has gone bad, and so has the stamp that was given back.
    EXPECT_EQ(NOERROR, lock->Validate(before, valid));
    EXPECT_FALSE(valid);
    EXPECT_EQ(NOERROR, lock->Validate(stamp, valid));
    EXPECT_FALSE(valid);

    // A round of writing is over, so a stamp of hope is a new one.
    Long after = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(after));
    EXPECT_NE(0, after);
    EXPECT_NE(before, after);
    EXPECT_EQ(NOERROR, lock->Validate(after, valid));
    EXPECT_TRUE(valid);
}

/**
 * Taking it in the way that is read with: any number of threads at once, and
 * nothing is kept out but writing.
 */
TEST(StampedLockTest, TakingItInTheWayThatIsReadWith)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    Long before = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(before));
    EXPECT_NE(0, before);

    Long first = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(first));
    EXPECT_NE(0, first);

    Boolean written = true, read = false;
    Integer readers = -1;
    Ask(lock, written, read, readers);
    EXPECT_TRUE(read);
    EXPECT_FALSE(written);
    EXPECT_EQ(1, readers);

    // There is still hope while threads only read with it, and a stamp of hope
    // taken before is still good, which is what java answers too.
    Long hoped = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(hoped));
    EXPECT_NE(0, hoped);
    Boolean valid = false;
    EXPECT_EQ(NOERROR, lock->Validate(before, valid));
    EXPECT_TRUE(valid);

    // Writing is what is kept out.
    Long asked = -1;
    EXPECT_EQ(NOERROR, lock->TryWriteLock(asked));
    EXPECT_EQ(0, asked);

    // A second thread may read with it at the same time.
    Long second = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(second));
    Ask(lock, written, read, readers);
    EXPECT_EQ(2, readers);

    EXPECT_EQ(NOERROR, lock->UnlockRead(second));
    Ask(lock, written, read, readers);
    EXPECT_EQ(1, readers);
    EXPECT_EQ(NOERROR, lock->UnlockRead(first));
    Ask(lock, written, read, readers);
    EXPECT_EQ(0, readers);
    EXPECT_FALSE(read);

    // Reading let go of does not make a stamp go bad: no thread wrote.
    EXPECT_EQ(NOERROR, lock->Validate(first, valid));
    EXPECT_TRUE(valid);
}

/**
 * What is answered for a stamp that is no receipt of anything held now, which
 * is what java answers there by raising IllegalMonitorStateException.
 */
TEST(StampedLockTest, WhatComesOfAStampThatIsNoReceiptOfAnythingHeld)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    // A number that is no stamp of anything at all.
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->UnlockRead(1));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->UnlockWrite(1));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->Unlock(1));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->Unlock(0));

    // A stamp of reading is no receipt of writing, and the other way about.
    Long read = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(read));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->UnlockWrite(read));
    EXPECT_EQ(NOERROR, lock->Unlock(read));

    // And it is no receipt of anything once it has been let go of.
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->UnlockRead(read));

    Long written = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(written));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->UnlockRead(written));
    EXPECT_EQ(NOERROR, lock->UnlockWrite(written));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->UnlockWrite(written))
            << "it is let go of once, and not twice";

    // Letting go of a hope is letting go of nothing, which java refuses too.
    Long hoped = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(hoped));
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->Unlock(hoped));
}

/**
 * Reading with a hope goes bad as soon as any thread writes, and not because
 * of anything else.
 */
TEST(StampedLockTest, ReadingWithAHopeGoesBadWhenAThreadWrites)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    Long hoped = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(hoped));

    Boolean valid = false;
    EXPECT_EQ(NOERROR, lock->Validate(hoped, valid));
    EXPECT_TRUE(valid);

    // Reading with it does not make it go bad.
    Long read = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(read));
    EXPECT_EQ(NOERROR, lock->UnlockRead(read));
    EXPECT_EQ(NOERROR, lock->Validate(hoped, valid));
    EXPECT_TRUE(valid);

    // Writing does, and letting go of writing does not make it good again.
    Long written = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(written));
    EXPECT_EQ(NOERROR, lock->Validate(hoped, valid));
    EXPECT_FALSE(valid);
    EXPECT_EQ(NOERROR, lock->UnlockWrite(written));
    EXPECT_EQ(NOERROR, lock->Validate(hoped, valid));
    EXPECT_FALSE(valid);

    // A thread of its own writing does it too.
    static IStampedLock* sLock;
    sLock = lock;

    class Writer
        : public Thread
    {
    public:
        ECode Run() override
        {
            Long stamp = 0;
            FAIL_RETURN(sLock->WriteLock(stamp));
            return sLock->UnlockWrite(stamp);
        }
    };

    Long fresh = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(fresh));
    EXPECT_EQ(NOERROR, lock->Validate(fresh, valid));
    EXPECT_TRUE(valid);

    AutoPtr<Writer> writer = new Writer();
    writer->Constructor();
    ASSERT_EQ(NOERROR, writer->Start());
    ASSERT_EQ(NOERROR, writer->Join(10000));
    EXPECT_EQ(NOERROR, lock->Validate(fresh, valid));
    EXPECT_FALSE(valid);
}

/**
 * Changing what a stamp is the receipt of, there and then, or not at all.
 */
TEST(StampedLockTest, ChangingWhatAStampIsTheReceiptOf)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    // Reading, alone, may be changed into writing.
    Long read = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(read));
    Long written = -1;
    EXPECT_EQ(NOERROR, lock->TryConvertToWriteLock(read, written));
    EXPECT_NE(0, written);

    Boolean locked = false, read_ = true;
    Integer readers = -1;
    Ask(lock, locked, read_, readers);
    EXPECT_TRUE(locked);
    EXPECT_EQ(0, readers);

    // And back again, and then into a hope.
    Long back = -1;
    EXPECT_EQ(NOERROR, lock->TryConvertToReadLock(written, back));
    EXPECT_NE(0, back);
    Ask(lock, locked, read_, readers);
    EXPECT_FALSE(locked);
    EXPECT_EQ(1, readers);

    Long hoped = -1;
    EXPECT_EQ(NOERROR, lock->TryConvertToOptimisticRead(back, hoped));
    EXPECT_NE(0, hoped);
    Ask(lock, locked, read_, readers);
    EXPECT_EQ(0, readers);
    Boolean valid = false;
    EXPECT_EQ(NOERROR, lock->Validate(hoped, valid));
    EXPECT_TRUE(valid);

    // Not while another thread reads with it too.
    Long one = 0, two = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(one));
    EXPECT_EQ(NOERROR, lock->ReadLock(two));
    Long none = -1;
    EXPECT_EQ(NOERROR, lock->TryConvertToWriteLock(one, none));
    EXPECT_EQ(0, none);
    EXPECT_EQ(NOERROR, lock->UnlockRead(two));
    // Now it is the last one, so it may be changed after all.
    EXPECT_EQ(NOERROR, lock->TryConvertToWriteLock(one, none));
    EXPECT_NE(0, none);
    EXPECT_EQ(NOERROR, lock->UnlockWrite(none));

    // A hope, while nothing is held, may be changed into either.
    Long fresh = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(fresh));
    Long got = -1;
    EXPECT_EQ(NOERROR, lock->TryConvertToWriteLock(fresh, got));
    EXPECT_NE(0, got);
    EXPECT_EQ(NOERROR, lock->UnlockWrite(got));

    // A stamp that has gone bad is changed into nothing.
    Long stale = 0;
    EXPECT_EQ(NOERROR, lock->TryOptimisticRead(stale));
    Long wasted = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(wasted));
    EXPECT_EQ(NOERROR, lock->UnlockWrite(wasted));
    Long nothing = -1;
    EXPECT_EQ(NOERROR, lock->TryConvertToWriteLock(stale, nothing));
    EXPECT_EQ(0, nothing);
    EXPECT_EQ(NOERROR, lock->TryConvertToReadLock(stale, nothing));
    EXPECT_EQ(0, nothing);
    EXPECT_EQ(NOERROR, lock->TryConvertToOptimisticRead(stale, nothing));
    EXPECT_EQ(0, nothing);
}

/**
 * Letting go without a stamp: whichever thread took it, and whichever stamp
 * came back then.
 */
TEST(StampedLockTest, LettingGoWithoutAStamp)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    Boolean letGo = true;
    EXPECT_EQ(NOERROR, lock->TryUnlockWrite(letGo));
    EXPECT_FALSE(letGo);
    EXPECT_EQ(NOERROR, lock->TryUnlockRead(letGo));
    EXPECT_FALSE(letGo);

    Long stamp = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(stamp));
    // Reading is not what is held, so letting go of that is answered as no.
    EXPECT_EQ(NOERROR, lock->TryUnlockRead(letGo));
    EXPECT_FALSE(letGo);
    EXPECT_EQ(NOERROR, lock->TryUnlockWrite(letGo));
    EXPECT_TRUE(letGo);

    Boolean locked = true;
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(locked));
    EXPECT_FALSE(locked);

    EXPECT_EQ(NOERROR, lock->ReadLock(stamp));
    EXPECT_EQ(NOERROR, lock->TryUnlockRead(letGo));
    EXPECT_TRUE(letGo);
    Integer readers = -1;
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(0, readers);
    EXPECT_EQ(NOERROR, lock->TryUnlockRead(letGo));
    EXPECT_FALSE(letGo);
}

/**
 * What a thread does while another thread holds it: reading waits for writing
 * to be let go of, and writing waits for reading.
 */
TEST(StampedLockTest, WhatAThreadDoesWhileAnotherThreadHoldsIt)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    static IStampedLock* sLock;
    static Long sStampR;
    static Long sStampW;
    static Long sWaitedR;
    static Long sWaitedW;
    static Boolean sBackR;
    static Boolean sBackW;
    static Boolean sLetGo;
    sLock = lock;
    sStampR = 0;
    sStampW = 0;
    sWaitedR = -1;
    sWaitedW = -1;
    sBackR = false;
    sBackW = false;
    sLetGo = false;

    // It reads with it, and holds it until it is told to let go.
    class Reader
        : public Thread
    {
    public:
        ECode Run() override
        {
            std::chrono::steady_clock::time_point before =
                    std::chrono::steady_clock::now();
            ECode ec = sLock->ReadLock(sStampR);
            sWaitedR = MillisecondsSince(before);
            sBackR = true;
            if (FAILED(ec)) {
                return ec;
            }
            while (!sLetGo) {
                Thread::Sleep(5, 0);
            }
            return sLock->UnlockRead(sStampR);
        }
    };

    class Writer
        : public Thread
    {
    public:
        ECode Run() override
        {
            std::chrono::steady_clock::time_point before =
                    std::chrono::steady_clock::now();
            ECode ec = sLock->WriteLock(sStampW);
            sWaitedW = MillisecondsSince(before);
            sBackW = true;
            return ec;
        }
    };

    // Writing is held, so reading waits for it to be let go of.
    Long held = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(held));

    AutoPtr<Reader> reader = new Reader();
    reader->Constructor();
    ASSERT_EQ(NOERROR, reader->Start());

    Thread::Sleep(200);
    EXPECT_FALSE(sBackR) << "it is waiting";
    Integer readers = -1;
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(0, readers);

    EXPECT_EQ(NOERROR, lock->UnlockWrite(held));
    for (Integer ask = 0; ask < 600 && !sBackR; ask++) {
        Thread::Sleep(5, 0);
    }
    ASSERT_TRUE(sBackR);
    EXPECT_GE(sWaitedR, 150);
    EXPECT_LT(sWaitedR, 10000);
    EXPECT_NE(0, sStampR);
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(1, readers);

    // And writing waits for reading to be let go of.
    AutoPtr<Writer> writer = new Writer();
    writer->Constructor();
    ASSERT_EQ(NOERROR, writer->Start());

    Thread::Sleep(200);
    EXPECT_FALSE(sBackW) << "it is waiting for the reader";
    Boolean written = true;
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(written));
    EXPECT_FALSE(written);

    sLetGo = true;
    ASSERT_EQ(NOERROR, reader->Join(10000));
    ASSERT_EQ(NOERROR, writer->Join(10000));
    EXPECT_TRUE(sBackW);
    EXPECT_GE(sWaitedW, 150);
    EXPECT_NE(0, sStampW);
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(written));
    EXPECT_TRUE(written);
    EXPECT_EQ(NOERROR, lock->UnlockWrite(sStampW));
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(written));
    EXPECT_FALSE(written);
}

TEST(StampedLockTest, AskingWithoutWaitingAndBeingToldHowLongToWait)
{
    AutoPtr<ITimeUnit> unit = NewMilliseconds();
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    // Nothing is held, so asking without waiting is answered at once.
    Long stamp = 0;
    EXPECT_EQ(NOERROR, lock->TryWriteLock(stamp));
    EXPECT_NE(0, stamp);
    Boolean locked = false;
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(locked));
    EXPECT_TRUE(locked);

    // While it is held, nothing is answered, however long the wait was to be.
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Long asked = -1;
    EXPECT_EQ(NOERROR, lock->TryWriteLock(150, unit, asked));
    EXPECT_EQ(0, asked);
    EXPECT_GE(MillisecondsSince(before), 100);
    EXPECT_LT(MillisecondsSince(before), 5000);

    before = std::chrono::steady_clock::now();
    asked = -1;
    EXPECT_EQ(NOERROR, lock->TryReadLock(150, unit, asked));
    EXPECT_EQ(0, asked);
    EXPECT_GE(MillisecondsSince(before), 100);

    // A time that is not positive is asked once, there and then.
    before = std::chrono::steady_clock::now();
    asked = -1;
    EXPECT_EQ(NOERROR, lock->TryReadLock(0, unit, asked));
    EXPECT_EQ(0, asked);
    EXPECT_LT(MillisecondsSince(before), 100);

    // Being told how to count the time is not to be left out.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, lock->TryReadLock(10, nullptr, asked));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, lock->TryWriteLock(10, nullptr, asked));

    EXPECT_EQ(NOERROR, lock->UnlockWrite(stamp));

    // And now there is nothing to wait for.
    before = std::chrono::steady_clock::now();
    asked = -1;
    EXPECT_EQ(NOERROR, lock->TryReadLock(5000, unit, asked));
    EXPECT_NE(0, asked);
    EXPECT_LT(MillisecondsSince(before), 100);
    EXPECT_EQ(NOERROR, lock->UnlockRead(asked));
}

/**
 * An interrupt ends the two waits that may be interrupted, and not the two
 * that may not: that is what java's own four ways of taking it are apart on.
 */
TEST(StampedLockTest, AnInterruptEndsTheWaitsThatMayBeInterruptedAndNotTheOthers)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    static IStampedLock* sLock;
    static ECode sEc;
    static Boolean sBack;
    static Boolean sStillSet;
    sLock = lock;
    sEc = NOERROR;
    sBack = false;

    class InterruptibleReader
        : public Thread
    {
    public:
        ECode Run() override
        {
            Long stamp = 0;
            sEc = sLock->ReadLockInterruptibly(stamp);
            sBack = true;
            return NOERROR;
        }
    };

    class InterruptibleWriter
        : public Thread
    {
    public:
        ECode Run() override
        {
            Long stamp = 0;
            sEc = sLock->WriteLockInterruptibly(stamp);
            sBack = true;
            return NOERROR;
        }
    };

    Long held = 0;
    EXPECT_EQ(NOERROR, lock->WriteLock(held));

    AutoPtr<InterruptibleReader> reader = new InterruptibleReader();
    reader->Constructor();
    ASSERT_EQ(NOERROR, reader->Start());
    Thread::Sleep(200);
    EXPECT_FALSE(sBack) << "it is waiting";
    EXPECT_EQ(NOERROR, reader->Interrupt());
    ASSERT_EQ(NOERROR, reader->Join(10000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sEc);

    sBack = false;
    sEc = NOERROR;
    AutoPtr<InterruptibleWriter> writer = new InterruptibleWriter();
    writer->Constructor();
    ASSERT_EQ(NOERROR, writer->Start());
    Thread::Sleep(200);
    EXPECT_FALSE(sBack);
    EXPECT_EQ(NOERROR, writer->Interrupt());
    ASSERT_EQ(NOERROR, writer->Join(10000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sEc);

    // Reading without being interruptible waits an interrupt out, which is
    // what java.util.concurrent.locks.StampedLock.readLock does: the thread
    // gets in once writing is let go of, with its interrupt still on it.
    class Reader
        : public Thread
    {
    public:
        ECode Run() override
        {
            // It interrupts itself before it asks, for it is the asking that
            // is not to be ended by it.
            Interrupt();
            Long stamp = 0;
            sEc = sLock->ReadLock(stamp);
            Boolean set = false;
            IsInterrupted(set);
            sStillSet = set;
            sBack = true;
            return NOERROR;
        }
    };

    sBack = false;
    sStillSet = false;
    AutoPtr<Reader> plain = new Reader();
    plain->Constructor();
    ASSERT_EQ(NOERROR, plain->Start());

    Thread::Sleep(300);
    EXPECT_FALSE(sBack) << "the interrupt did not end this wait";
    EXPECT_EQ(NOERROR, lock->UnlockWrite(held));
    ASSERT_EQ(NOERROR, plain->Join(10000));
    EXPECT_TRUE(sBack);
    EXPECT_TRUE(sStillSet) << "the interrupt was left alone";
    EXPECT_EQ(NOERROR, sEc);
    Boolean letGo = false;
    EXPECT_EQ(NOERROR, lock->TryUnlockRead(letGo));
    EXPECT_TRUE(letGo);
}

/**
 * The same pair of locks every time it is asked for, and what the two of them
 * do.
 */
TEST(StampedLockTest, TheSamePairEveryTimeItIsAskedFor)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    AutoPtr<IReadWriteLock> pair;
    EXPECT_EQ(NOERROR, lock->AsReadWriteLock(pair));
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<IReadWriteLock> again;
    EXPECT_EQ(NOERROR, lock->AsReadWriteLock(again));
    EXPECT_TRUE(pair.Get() == again.Get()) << "one and the same pair";

    AutoPtr<ILock> reading;
    EXPECT_EQ(NOERROR, pair->ReadLock(reading));
    ASSERT_TRUE(nullptr != reading.Get());
    AutoPtr<ILock> writing;
    EXPECT_EQ(NOERROR, pair->WriteLock(writing));
    ASSERT_TRUE(nullptr != writing.Get());

    Boolean fair = true;
    EXPECT_EQ(NOERROR, reading->IsFair(fair));
    EXPECT_FALSE(fair);

    // Reading with the view is reading with it.
    EXPECT_EQ(NOERROR, reading->Lock());
    Boolean locked = false, read = false;
    Integer readers = -1;
    Ask(lock, locked, read, readers);
    EXPECT_TRUE(read);
    EXPECT_EQ(1, readers);

    // Writing is kept out while it is held.
    Boolean taken = true;
    EXPECT_EQ(NOERROR, writing->TryLock(&taken));
    EXPECT_FALSE(taken);

    // What a thread holds is answered as it stands.
    Integer held = -1;
    EXPECT_EQ(NOERROR, reading->GetHoldCount(held));
    EXPECT_EQ(1, held);
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(held));
    EXPECT_EQ(1, held);
    EXPECT_EQ(NOERROR, pair->GetWriteHoldCount(held));
    EXPECT_EQ(0, held);
    EXPECT_EQ(NOERROR, reading->IsHeldByCurrentThread(read));
    EXPECT_TRUE(read);

    EXPECT_EQ(NOERROR, reading->Unlock());
    Ask(lock, locked, read, readers);
    EXPECT_FALSE(read);
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, reading->Unlock())
            << "nothing is held to let go of";

    // Writing with the view is writing with it.
    EXPECT_EQ(NOERROR, writing->Lock());
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(locked));
    EXPECT_TRUE(locked);
    Boolean byMe = false;
    EXPECT_EQ(NOERROR, pair->IsWriteLockedByCurrentThread(byMe));
    EXPECT_TRUE(byMe);
    EXPECT_EQ(NOERROR, pair->GetWriteHoldCount(held));
    EXPECT_EQ(1, held);
    EXPECT_EQ(NOERROR, writing->Unlock());
    EXPECT_EQ(NOERROR, lock->IsWriteLocked(locked));
    EXPECT_FALSE(locked);

    // No condition goes with either of them, which is what java's own views
    // answer there by raising UnsupportedOperationException.
    AutoPtr<ICondition> cond;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, reading->NewCondition(cond));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, writing->NewCondition(cond));
}

/**
 * It is not reentrant: a thread that takes the same one twice holds it twice,
 * and has to let it go twice.
 */
TEST(StampedLockTest, OneThreadMayTakeItTwiceAndHasToLetItGoTwice)
{
    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    Long one = 0, two = 0;
    EXPECT_EQ(NOERROR, lock->ReadLock(one));
    EXPECT_EQ(NOERROR, lock->ReadLock(two));
    EXPECT_NE(0, one);
    EXPECT_NE(0, two);

    Integer readers = -1;
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(2, readers);

    AutoPtr<IReadWriteLock> pair;
    EXPECT_EQ(NOERROR, lock->AsReadWriteLock(pair));
    Integer held = -1;
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(held));
    EXPECT_EQ(2, held);

    EXPECT_EQ(NOERROR, lock->UnlockRead(two));
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(1, readers);
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(held));
    EXPECT_EQ(1, held);

    EXPECT_EQ(NOERROR, lock->UnlockRead(one));
    Boolean read = true;
    EXPECT_EQ(NOERROR, lock->IsReadLocked(read));
    EXPECT_FALSE(read);
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(held));
    EXPECT_EQ(0, held);
}

/**
 * Many threads reading with it at once, and none of them keeping another out.
 */
TEST(StampedLockTest, ManyThreadsReadingWithItAtOnce)
{
    const Integer THREADS = 8;

    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_TRUE(nullptr != lock.Get());

    static IStampedLock* sLock;
    static Integer sAtOnce;
    static Integer sSeen;
    static std::mutex sGuard;
    static Integer sWrong;
    sLock = lock;
    sAtOnce = 0;
    sSeen = -1;
    sWrong = 0;

    class Reader
        : public Thread
    {
    public:
        ECode Run() override
        {
            Long stamp = 0;
            FAIL_RETURN(sLock->ReadLock(stamp));

            {
                std::lock_guard<std::mutex> held(sGuard);
                sAtOnce++;
                // The one that comes in last is the one that can say how many
                // of them are in it at once.
                if (sAtOnce == THREADS) {
                    Integer readers = -1;
                    FAIL_RETURN(sLock->GetReadLockCount(readers));
                    sSeen = readers;
                }
            }

            // It lets go only once every one of them is in, so the last one to
            // come finds all of the others still holding it.
            Integer waited = 0;
            while ((sAtOnce < THREADS) && (waited < 3000)) {
                Thread::Sleep(5, 0);
                waited += 5;
            }
            if (sAtOnce != THREADS) {
                std::lock_guard<std::mutex> held(sGuard);
                sWrong++;
            }

            FAIL_RETURN(sLock->UnlockRead(stamp));
            return NOERROR;
        }
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Reader> reader = new Reader();
        reader->Constructor();
        ASSERT_EQ(NOERROR, reader->Start());
        threads.push_back((Thread*)reader.Get());
    }
    for (AutoPtr<Thread>& t : threads) {
        ASSERT_EQ(NOERROR, t->Join(60000));
    }

    EXPECT_EQ(0, sWrong) << "every one of them got in before any let go";
    EXPECT_EQ(THREADS, sAtOnce);
    EXPECT_EQ(THREADS, sSeen) << "all of them held it in the way that is read with at once";

    // Writing may be taken once every one of them has let go.
    Long stamp = 0;
    EXPECT_EQ(NOERROR, lock->TryWriteLock(stamp));
    EXPECT_NE(0, stamp);
    Boolean read = true;
    EXPECT_EQ(NOERROR, lock->IsReadLocked(read));
    EXPECT_FALSE(read);
    EXPECT_EQ(NOERROR, lock->UnlockWrite(stamp));
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
