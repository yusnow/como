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
#include "como.util.concurrent.locks.CReentrantReadWriteLock.h"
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
using como::util::concurrent::locks::CReentrantReadWriteLock;
using como::util::concurrent::locks::CStampedLock;
using como::util::concurrent::locks::ICondition;
using como::util::concurrent::locks::ILock;
using como::util::concurrent::locks::IID_IReadWriteLock;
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


//--------------------------------------------------------------------------
// What java.util.concurrent.locks.StampedLock and the two locks it hands out
// answer to one thread that asks everything there is to ask, and the same
// questions asked of this lock below.
//
//   n   make a lock    i  interrupt the asking thread    ic is the interrupt still there
//
// Asked of the lock itself. A stamp is kept in one of three places and asked
// about by its number afterwards, for a stamp is a number no two runs agree on:
//   wl:K  WriteLock()            tw:K  TryWriteLock()
//   twt:K:MS TryWriteLock(MS)    wli:K WriteLockInterruptibly()
//   rl:K  ReadLock()             tr:K  TryReadLock()
//   trt:K:MS TryReadLock(MS)     rli:K ReadLockInterruptibly()
//   to:K  TryOptimisticRead()    uw:K  UnlockWrite(K)   ur:K UnlockRead(K)
//   un:K  Unlock(K)              v:K   Validate(K)
//   cw:K  TryConvertToWriteLock(K)     cr:K TryConvertToReadLock(K)
//   co:K  TryConvertToOptimisticRead(K)
//   tuw   TryUnlockWrite()       tur   TryUnlockRead()
//   iw    IsWriteLocked()        ir    IsReadLocked()   rc GetReadLockCount()
//   rw    AsReadWriteLock()      - the two below are asked of it
//   rlv:OP the lock that is read with      wrv:OP the lock that is written with
//   OP is l Lock()  li LockInterruptibly()  u Unlock()  t TryLock()
//      w:MS TryLock(MS)   c NewCondition()   il IsLocked()
//
// A stamp that comes back is never written down: 0 is what failure looks like
// and - is what success looks like. IsLocked is not a question java's two views
// answer either - it is asked of the lock itself there (IsReadLocked for the one
// that is read with, IsWriteLocked for the one that is written with), which is
// the same thing being asked.
//--------------------------------------------------------------------------

/** The name java would have called it, so that the two tables read alike. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION) {
        return String("IllegalMonitorStateException");
    }
    if (ec == como::core::E_INTERRUPTED_EXCEPTION) {
        return String("InterruptedException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
    }
    return String::Format("%d", ec);
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        out += String("!") + NameOfWhatWentWrong(ec);
    }
    else {
        out += String("-");
    }
    out += String(",");
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ Boolean b)
{
    out += (b ? String("true,") : String("false,"));
}

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer n)
{
    out += String::Format("%d", n) + String(",");
}

/** A stamp is a number no two runs agree on: 0 is what failure looks like. */
static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ Long stamp)
{
    out += (0 == stamp) ? String("0,") : String("-,");
}

/** The milliseconds written after the last colon of a step such as twt:1:50. */
static Long MillisecondsIn(
    /* [in] */ const String& step)
{
    return (Long)atoll(step.Substring(step.LastIndexOf(":") + 1,
            step.GetLength()).string());
}

/** The number of the place a stamp is kept in, of a step such as wl:2. */
static Integer PlaceIn(
    /* [in] */ const String& step)
{
    return atoi(step.Substring(step.IndexOf(":") + 1, step.GetLength()).string());
}

/** Asks the lock everything the row asks, and answers the way java did. */
static String AskOfALock(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IStampedLock> lock;
    AutoPtr<IReadWriteLock> pair;
    AutoPtr<ILock> readView;
    AutoPtr<ILock> writeView;
    AutoPtr<ITimeUnit> millis;
    Long stamp[4];

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        if (step.Equals("n")) {
            lock = NewStampedLock();
            pair = nullptr;
            readView = nullptr;
            writeView = nullptr;
            millis = nullptr;
            for (Integer i = 0; i < 4; i++) {
                stamp[i] = 0;
            }
            out += String("-,");
        }
        else if (step.Equals("iw")) {
            Boolean locked = true;
            ECode ec = lock->IsWriteLocked(locked);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, locked);
            }
        }
        else if (step.Equals("ir")) {
            Boolean locked = true;
            ECode ec = lock->IsReadLocked(locked);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, locked);
            }
        }
        else if (step.Equals("rc")) {
            Integer count = -1;
            ECode ec = lock->GetReadLockCount(count);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, count);
            }
        }
        else if (step.Equals("tuw")) {
            Boolean unlocked = false;
            ECode ec = lock->TryUnlockWrite(unlocked);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, unlocked);
            }
        }
        else if (step.Equals("tur")) {
            Boolean unlocked = false;
            ECode ec = lock->TryUnlockRead(unlocked);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, unlocked);
            }
        }

        else if (step.StartsWith("wl:") || step.StartsWith("wli:")
                || step.StartsWith("tw:") || step.StartsWith("twt:")
                || step.StartsWith("rl:") || step.StartsWith("rli:")
                || step.StartsWith("tr:") || step.StartsWith("trt:")
                || step.StartsWith("to:") || step.StartsWith("cw:")
                || step.StartsWith("cr:") || step.StartsWith("co:")) {
            Integer at = PlaceIn(step);
            Long got = 0;
            ECode ec = NOERROR;
            if (step.StartsWith("wl:")) {
                ec = lock->WriteLock(got);
            }
            else if (step.StartsWith("wli:")) {
                ec = lock->WriteLockInterruptibly(got);
            }
            else if (step.StartsWith("twt:")) {
                if (nullptr == millis) {
                    millis = NewMilliseconds();
                }
                ec = lock->TryWriteLock(MillisecondsIn(step), millis, got);
            }
            else if (step.StartsWith("tw:")) {
                ec = lock->TryWriteLock(got);
            }
            else if (step.StartsWith("rl:")) {
                ec = lock->ReadLock(got);
            }
            else if (step.StartsWith("rli:")) {
                ec = lock->ReadLockInterruptibly(got);
            }
            else if (step.StartsWith("trt:")) {
                if (nullptr == millis) {
                    millis = NewMilliseconds();
                }
                ec = lock->TryReadLock(MillisecondsIn(step), millis, got);
            }
            else if (step.StartsWith("tr:")) {
                ec = lock->TryReadLock(got);
            }
            else if (step.StartsWith("to:")) {
                ec = lock->TryOptimisticRead(got);
            }
            else if (step.StartsWith("cw:")) {
                ec = lock->TryConvertToWriteLock(stamp[at], got);
            }
            else if (step.StartsWith("cr:")) {
                ec = lock->TryConvertToReadLock(stamp[at], got);
            }
            else {
                ec = lock->TryConvertToOptimisticRead(stamp[at], got);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                stamp[at] = got;
                AppendWhatCameOfIt(out, got);
            }
        }

        else if (step.StartsWith("uw:") || step.StartsWith("ur:")
                || step.StartsWith("un:") || step.StartsWith("v:")) {
            Integer at = PlaceIn(step);
            ECode ec = NOERROR;
            if (step.StartsWith("uw:")) {
                ec = lock->UnlockWrite(stamp[at]);
            }
            else if (step.StartsWith("ur:")) {
                ec = lock->UnlockRead(stamp[at]);
            }
            else if (step.StartsWith("un:")) {
                ec = lock->Unlock(stamp[at]);
            }
            else {
                Boolean valid = false;
                ec = lock->Validate(stamp[at], valid);
                if (SUCCEEDED(ec)) {
                    AppendWhatCameOfIt(out, valid);
                    continue;
                }
            }
            AppendWhatCameOfIt(out, ec);
        }

        else if (step.Equals("rw")) {
            AutoPtr<IReadWriteLock> made;
            ECode ec = lock->AsReadWriteLock(made);
            if (SUCCEEDED(ec)) {
                pair = made;
                pair->ReadLock(readView);
                pair->WriteLock(writeView);
            }
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.StartsWith("rlv:") || step.StartsWith("wrv:")) {
            AutoPtr<ILock>& view = step.StartsWith("rlv:") ? readView : writeView;
            String ask = step.Substring(4, step.GetLength());
            if (ask.Equals("l")) {
                ECode ec = view->Lock();
                AppendWhatCameOfIt(out, ec);
            }
            else if (ask.Equals("li")) {
                ECode ec = view->LockInterruptibly();
                AppendWhatCameOfIt(out, ec);
            }
            else if (ask.Equals("u")) {
                ECode ec = view->Unlock();
                AppendWhatCameOfIt(out, ec);
            }
            else if (ask.Equals("t")) {
                Boolean taken = false;
                ECode ec = view->TryLock(&taken);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, taken);
                }
            }
            else if (ask.StartsWith("w:")) {
                if (nullptr == millis) {
                    millis = NewMilliseconds();
                }
                Boolean taken = false;
                ECode ec = view->TryLock(MillisecondsIn(step), millis, &taken);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, taken);
                }
            }
            else if (ask.Equals("c")) {
                AutoPtr<ICondition> made;
                ECode ec = view->NewCondition(made);
                AppendWhatCameOfIt(out, ec);
            }
            else if (ask.Equals("il")) {
                Boolean locked = false;
                ECode ec = view->IsLocked(locked);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, locked);
                }
            }
            else {
                out += String("!UnknownAsk,");
            }
        }
        else if (step.Equals("i")) {
            AutoPtr<como::core::IThread> self;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->Interrupt();
            }
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.Equals("ic")) {
            AppendWhatCameOfIt(out, Thread::Interrupted());
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfALock
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfALock JAVA_ANSWERED_OF_A_LOCK[] = {
    { "n;iw;ir;rc", "-,false,false,0," },
    { "n;tuw;tur", "-,false,false," },
    { "n;wl:1;iw;ir;rc;uw:1;iw;rc", "-,-,true,false,0,-,false,0," },
    { "n;uw:1", "-,!IllegalMonitorStateException," },
    { "n;wl:1;uw:1;uw:1", "-,-,-,!IllegalMonitorStateException," },
    { "n;wl:1;ur:1", "-,-,!IllegalMonitorStateException," },
    { "n;un:1", "-,!IllegalMonitorStateException," },
    { "n;tw:1;iw;uw:1;iw", "-,-,true,-,false," },
    { "n;wl:1;tw:2;iw", "-,-,0,true," },
    { "n;wl:1;twt:2:0;iw", "-,-,0,true," },
    { "n;twt:1:0;iw;uw:1;iw", "-,-,true,-,false," },
    { "n;twt:1:-5;iw", "-,-,true," },
    { "n;tw:1;tuw;iw;uw:1", "-,-,true,false,!IllegalMonitorStateException," },
    { "n;tur;ir", "-,false,false," },
    { "n;rl:1;ir;iw;rc;ur:1;ir;rc", "-,-,true,false,1,-,false,0," },
    { "n;rl:1;rl:2;rc;ur:1;rc;ur:2;rc", "-,-,-,2,-,1,-,0," },
    { "n;ur:1", "-,!IllegalMonitorStateException," },
    { "n;rl:1;ur:1;ur:1", "-,-,-,!IllegalMonitorStateException," },
    { "n;rl:1;uw:1", "-,-,!IllegalMonitorStateException," },
    { "n;tr:1;ir;rc;ur:1;rc", "-,-,true,1,-,0," },
    { "n;wl:1;tr:2;ir", "-,-,0,false," },
    { "n;rl:1;tr:2;rc", "-,-,-,2," },
    { "n;rl:1;tw:2;iw", "-,-,0,false," },
    { "n;trt:1:0;ir;ur:1;ir", "-,-,true,-,false," },
    { "n;trt:1:-5;ir", "-,-,true," },
    { "n;rl:1;tur;ir;rc", "-,-,true,false,0," },
    { "n;to:1;v:1", "-,-,true," },
    { "n;v:1", "-,false," },
    { "n;wl:1;to:2;v:2;uw:1", "-,-,0,false,-," },
    { "n;to:1;wl:2;v:1;uw:2;v:1", "-,-,-,false,-,false," },
    { "n;to:1;rl:2;v:1;ur:2;v:1", "-,-,-,true,-,true," },
    { "n;to:1;uw:1", "-,-,!IllegalMonitorStateException," },
    { "n;to:1;ur:1", "-,-,!IllegalMonitorStateException," },
    { "n;to:1;un:1", "-,-,!IllegalMonitorStateException," },
    { "n;rl:1;cw:1;iw;ir;rc;uw:1;iw", "-,-,-,true,false,0,-,false," },
    { "n;to:1;cw:1;iw;uw:1;iw", "-,-,-,true,-,false," },
    { "n;wl:1;cr:1;iw;ir;rc;ur:1;ir", "-,-,-,false,true,1,-,false," },
    { "n;wl:1;co:1;iw;v:1", "-,-,-,false,true," },
    { "n;rl:1;cr:1;ir;rc;ur:1;rc", "-,-,-,true,1,-,0," },
    { "n;to:1;co:1;v:1", "-,-,-,true," },
    { "n;cw:1;iw", "-,0,false," },
    { "n;cr:1;ir", "-,0,false," },
    { "n;co:1", "-,0," },
    { "n;rl:1;ur:1;cw:1;iw", "-,-,-,0,false," },
    { "n;wl:1;uw:1;cr:1;ir", "-,-,-,0,false," },
    { "n;rw;wrv:l;iw;ir;wrv:u;iw", "-,-,-,true,false,-,false," },
    { "n;rw;rlv:l;ir;iw;rc;rlv:u;ir;rc", "-,-,-,true,false,1,-,false,0," },
    { "n;rw;wrv:u", "-,-,!IllegalMonitorStateException," },
    { "n;rw;rlv:u", "-,-,!IllegalMonitorStateException," },
    { "n;rw;wrv:l;wrv:u;wrv:u", "-,-,-,-,!IllegalMonitorStateException," },
    { "n;rw;wrv:t;iw;wrv:u;iw", "-,-,true,true,-,false," },
    { "n;rw;rlv:t;ir;rlv:u;ir", "-,-,true,true,-,false," },
    { "n;rw;wrv:l;rlv:t;ir", "-,-,-,false,false," },
    { "n;rw;wrv:l;wrv:t;iw", "-,-,-,false,true," },
    { "n;rw;rlv:l;wrv:t;iw", "-,-,-,false,false," },
    { "n;rw;rlv:l;rlv:t;rc;rlv:u;rc", "-,-,-,true,2,-,1," },
    { "n;rw;wrv:w:0;iw;wrv:u;iw", "-,-,true,true,-,false," },
    { "n;rw;wrv:l;wrv:w:0;iw", "-,-,-,false,true," },
    { "n;rw;rlv:l;wrv:w:0;iw", "-,-,-,false,false," },
    { "n;rw;wrv:il;rlv:il", "-,-,false,false," },
    { "n;rw;wrv:l;wrv:il;rlv:il;wrv:u;wrv:il", "-,-,-,true,false,-,false," },
    { "n;rw;rlv:l;rlv:il;wrv:il;rlv:u;rlv:il", "-,-,-,true,false,-,false," },
    { "n;rw;rlv:c", "-,-,!UnsupportedOperationException," },
    { "n;rw;wrv:c", "-,-,!UnsupportedOperationException," },
    { "n;rw;rlv:l;rlv:c", "-,-,-,!UnsupportedOperationException," },
    { "n;rw;wrv:l;wrv:c;wrv:u", "-,-,-,!UnsupportedOperationException,-," },
    { "n;i;wli:1;iw;ic", "-,-,!InterruptedException,false,false," },
    { "n;i;rli:1;ir;ic", "-,-,!InterruptedException,false,false," },
    { "n;i;wl:1;iw;ic;uw:1", "-,-,-,true,true,-," },
    { "n;i;tw:1;iw;ic", "-,-,-,true,true," },
    { "n;i;tr:1;ir;ic", "-,-,-,true,true," },
    { "n;i;twt:1:0;iw;ic", "-,-,!InterruptedException,false,false," },
    { "n;i;trt:1:0;ir;ic", "-,-,!InterruptedException,false,false," },
    { "n;wl:1;i;wli:2;iw;ic;uw:1;iw", "-,-,-,!InterruptedException,true,false,-,false," },
    { "n;rl:1;i;rli:2;ir;ic;ur:1;ir", "-,-,-,!InterruptedException,true,false,-,false," },
    { "n;rw;i;wrv:li;iw;ic", "-,-,-,!InterruptedException,false,false," },
    { "n;rw;i;rlv:li;ir;ic", "-,-,-,!InterruptedException,false,false," },
    { "n;rw;i;wrv:l;iw;ic;wrv:u;iw", "-,-,-,-,true,true,-,false," },
    { "n;rw;i;wrv:t;iw;ic;wrv:u;iw", "-,-,-,true,true,true,-,false," },
    { "n;rw;i;wrv:w:0;iw;ic", "-,-,-,!InterruptedException,false,false," },
    { "n;rw;i;rlv:w:0;ir;ic", "-,-,-,!InterruptedException,false,false," },
};

/**
 * Every row of the table above, asked of this lock in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.locks.StampedLock itself, so a row that disagrees is a
 * place where this lock and that one part company.
 */
TEST(StampedLockTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_LOCK) /
            sizeof(JAVA_ANSWERED_OF_A_LOCK[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfALock(JAVA_ANSWERED_OF_A_LOCK[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_LOCK[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_LOCK[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_LOCK[i].answers;
    }
}


/**
 * Whether one certain thread is waiting, asked of the two locks this one hands
 * out while a thread of our own is waiting for the one that is written with.
 */
TEST(StampedLockTest, WhetherAThreadIsWaitingIsAskedOfTheTwoLocksItHandsOut)
{
    static AutoPtr<ILock> sWriting;
    static Boolean sGotIn = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sWriting->Lock();
            sGotIn = true;
            sWriting->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<IReadWriteLock> pair;
    AutoPtr<ILock> reading;
    AutoPtr<ILock> writing;
    ASSERT_EQ(NOERROR, lock->AsReadWriteLock(pair));
    ASSERT_EQ(NOERROR, pair->ReadLock(reading));
    ASSERT_EQ(NOERROR, pair->WriteLock(writing));
    sWriting = writing;
    sGotIn = false;

    Boolean queued = true;
    EXPECT_EQ(NOERROR, writing->HasQueuedThreads(queued));
    EXPECT_FALSE(queued) << "nobody has asked for it yet";

    EXPECT_EQ(NOERROR, writing->Lock());

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    for (Integer i = 0; i < 500 && !queued; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, writing->HasQueuedThreads(queued));
    }
    ASSERT_TRUE(queued) << "the thread did not come to wait";

    AutoPtr<como::core::IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread(&self));

    // The thread that waits is answered as waiting, and by either of the two:
    // it is one and the same lock they are the pair of.
    EXPECT_EQ(NOERROR, writing->HasQueuedThread(waiter.Get(), queued));
    EXPECT_TRUE(queued);
    EXPECT_EQ(NOERROR, reading->HasQueuedThread(waiter.Get(), queued));
    EXPECT_TRUE(queued);

    // This one holds it, so it is not waiting for it.
    EXPECT_EQ(NOERROR, writing->HasQueuedThread(self, queued));
    EXPECT_FALSE(queued);

    // Nothing at all is not a thread anybody can be asked about.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            writing->HasQueuedThread(nullptr, queued));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            reading->HasQueuedThread(nullptr, queued));

    EXPECT_EQ(NOERROR, writing->Unlock());
    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_TRUE(sGotIn);

    // Having been given it, it is not waiting for it any more.
    EXPECT_EQ(NOERROR, writing->HasQueuedThread(waiter.Get(), queued));
    EXPECT_FALSE(queued);
}

/**
 * What the two locks this one hands out say about waiting, and about how much
 * this thread holds while another thread holds it too.
 */
TEST(StampedLockTest, WhatTheTwoLocksItHandsOutSayOfWaitingAndOfHowMuchIsHeld)
{
    static AutoPtr<ILock> sReading;
    static Boolean sHolding = false;

    class Reader
        : public Thread
    {
    public:
        ECode Run() override
        {
            sReading->Lock();
            sHolding = true;
            while (sHolding) {
                Thread::Sleep(10, 0);
            }
            sReading->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<IStampedLock> lock = NewStampedLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<IReadWriteLock> pair;
    AutoPtr<ILock> reading;
    AutoPtr<ILock> writing;
    ASSERT_EQ(NOERROR, lock->AsReadWriteLock(pair));
    ASSERT_EQ(NOERROR, pair->ReadLock(reading));
    ASSERT_EQ(NOERROR, pair->WriteLock(writing));
    sReading = reading;
    sHolding = false;

    // Nothing is held yet: not by this thread, and not by anybody.
    Integer held = -1;
    EXPECT_EQ(NOERROR, reading->GetHoldCount(held));
    EXPECT_EQ(0, held);
    Boolean byThisThread = true;
    EXPECT_EQ(NOERROR, reading->IsHeldByCurrentThread(byThisThread));
    EXPECT_FALSE(byThisThread);
    EXPECT_EQ(NOERROR, writing->IsHeldByCurrentThread(byThisThread));
    EXPECT_FALSE(byThisThread);

    // This thread takes it twice with the view, which is not reentrant, so it
    // holds it twice and has to let it go twice.
    EXPECT_EQ(NOERROR, reading->Lock());
    EXPECT_EQ(NOERROR, reading->Lock());
    EXPECT_EQ(NOERROR, reading->GetHoldCount(held));
    EXPECT_EQ(2, held);
    Integer readers = -1;
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(2, readers);

    // Another thread reads with it at the same time: what is counted for this
    // thread stays at two, and what is counted for everyone goes to three.
    AutoPtr<Reader> reader = new Reader();
    reader->Constructor();
    ASSERT_EQ(NOERROR, reader->Start());
    for (Integer i = 0; i < 500 && !sHolding; i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sHolding) << "the thread did not come to read";

    EXPECT_EQ(NOERROR, reading->GetHoldCount(held));
    EXPECT_EQ(2, held);
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(3, readers);
    byThisThread = false;
    EXPECT_EQ(NOERROR, reading->IsHeldByCurrentThread(byThisThread));
    EXPECT_TRUE(byThisThread);
    EXPECT_EQ(NOERROR, writing->IsHeldByCurrentThread(byThisThread));
    EXPECT_FALSE(byThisThread);

    // Writing is kept out while it is held by anybody at all.
    Boolean taken = true;
    EXPECT_EQ(NOERROR, writing->TryLock(&taken));
    EXPECT_FALSE(taken);

    // No condition is one of theirs: this lock makes none at all, so whatever
    // anybody could hand here is one of another's.
    AutoPtr<IReadWriteLock> elsewhere;
    ASSERT_EQ(NOERROR, CReentrantReadWriteLock::New(IID_IReadWriteLock,
            (IInterface**)&elsewhere));
    AutoPtr<ILock> theirWriting;
    ASSERT_EQ(NOERROR, elsewhere->WriteLock(theirWriting));
    AutoPtr<ICondition> theirs;
    ASSERT_EQ(NOERROR, theirWriting->NewCondition(theirs));
    ASSERT_TRUE(nullptr != theirs.Get());

    Boolean waiting = false;
    Integer length = -1;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            reading->HasWaiters(theirs, waiting));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            writing->HasWaiters(theirs, waiting));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            reading->GetWaitQueueLength(theirs, length));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            writing->GetWaitQueueLength(theirs, length));

    // Nothing at all is not a condition anybody can be asked about.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            reading->HasWaiters(nullptr, waiting));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            writing->GetWaitQueueLength(nullptr, length));

    sHolding = false;
    ASSERT_EQ(NOERROR, reader->Join(10000));

    EXPECT_EQ(NOERROR, reading->Unlock());
    EXPECT_EQ(NOERROR, reading->Unlock());
    EXPECT_EQ(NOERROR, reading->GetHoldCount(held));
    EXPECT_EQ(0, held);
    EXPECT_EQ(NOERROR, lock->GetReadLockCount(readers));
    EXPECT_EQ(0, readers);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
