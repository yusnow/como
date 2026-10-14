/**
 * What is asked of an object held together with a number that says which time
 * of holding it this is: CAtomicStampedReference, the counterpart of
 * java.util.concurrent.atomic.AtomicStampedReference.
 *
 * What is asked here is what it exists for - that a change is made only when
 * both the object and the stamp are still what the caller expected, so that
 * taking an object out and putting the very same object back is told apart
 * from never having touched it - and that the two of them are always
 * answered from the same moment.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.atomic.CAtomicStampedReference.h"
#include "como.util.concurrent.atomic.IAtomicStampedReference.h"
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicStampedReference;
using como::util::concurrent::atomic::IAtomicStampedReference;
using como::util::concurrent::atomic::IID_IAtomicStampedReference;

static AutoPtr<IInterface> NewNumber(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> box;
    CInteger::New(value, IID_IInteger, (IInterface**)&box);
    return box;
}

static Integer NumberOf(
    /* [in] */ IInterface* box)
{
    AutoPtr<IInteger> number = IInteger::Probe(box);
    if (nullptr == number.Get()) {
        return -1;
    }
    Integer value = -1;
    number->GetValue(value);
    return value;
}

static AutoPtr<IAtomicStampedReference> NewHeld(
    /* [in] */ IInterface* reference,
    /* [in] */ Integer stamp)
{
    AutoPtr<IAtomicStampedReference> held;
    CAtomicStampedReference::New(reference, stamp,
            IID_IAtomicStampedReference, (IInterface**)&held);
    return held;
}

/** What is asked of one the moment it is made. */
TEST(AtomicStampedReferenceTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 7);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get());

    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->GetStamp(stamp));
    EXPECT_EQ(7, stamp);
}

/** The object and the stamp are answered from the same moment. */
TEST(AtomicStampedReferenceTest, WhatIsAskedForIsAnsweredFromOneMoment)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_EQ(0, stamp);

    // Changed together: asking the two of them together cannot answer an
    // object from before the change and a stamp from after it.
    EXPECT_EQ(NOERROR, held->Set(NewNumber(2), 5));
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_EQ(2, NumberOf(got));
    EXPECT_EQ(5, stamp);
}

/** A change is made when both are what was expected, and only then. */
TEST(AtomicStampedReferenceTest, WhatIsChangedIsChangedOnlyWhenBothStillAre)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    // The stamp is not what it was, so nothing is changed however well the
    // object matches.
    Boolean did = false;
    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, 1, 2, &did));
    EXPECT_FALSE(did);

    AutoPtr<IInterface> got;
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_EQ(0, stamp);

    // The object is not what it was, so nothing is changed however well the
    // stamp matches.
    EXPECT_EQ(NOERROR, held->CompareAndSet(two, two, 0, 2, &did));
    EXPECT_FALSE(did);
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_EQ(0, stamp);

    // Both are, so it is changed.
    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, 0, 3, &did));
    EXPECT_TRUE(did);
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(two.Get() == got.Get());
    EXPECT_EQ(3, stamp) << "the stamp goes with the object, and is whatever "
                           "the caller made it";
}

/** Two boxes holding the same number are two different things here. */
TEST(AtomicStampedReferenceTest, TwoBoxesHoldingTheSameNumberAreTwoThings)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> anotherOne = NewNumber(1);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    // What java compares is the reference, and a box made apart from the one
    // that was put in is not that reference, whatever it holds.
    Boolean did = true;
    EXPECT_EQ(NOERROR, held->CompareAndSet(anotherOne, anotherOne, 0, 1, &did));
    EXPECT_FALSE(did);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get());
}

/** The stamp can be changed on its own, but only while the object is the same. */
TEST(AtomicStampedReferenceTest, TheStampIsChangedWhileTheObjectStays)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    Boolean did = false;
    EXPECT_EQ(NOERROR, held->AttemptStamp(two, 4, &did))
            << "the object is not what it was, so the stamp is not touched";
    EXPECT_FALSE(did);

    EXPECT_EQ(NOERROR, held->AttemptStamp(one, 4, &did));
    EXPECT_TRUE(did);

    AutoPtr<IInterface> got;
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get()) << "the object held is not changed";
    EXPECT_EQ(4, stamp);
}

/** What is changed is answered as what it was, which is java's getAndSet. */
TEST(AtomicStampedReferenceTest, WhatWasHeldIsAnsweredWhenItIsChanged)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, held->GetAndSet(two, 9, was));
    EXPECT_TRUE(one.Get() == was.Get());

    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(was, stamp));
    EXPECT_EQ(2, NumberOf(was));
    EXPECT_EQ(9, stamp);
}

/**
 * A thread that changes what is held over and over, each time saying which
 * stamp it expects - so that a change of anybody's is lost only if two of
 * them were answered yes for the same stamp, which is what the stamp is
 * there to stop.
 */
class Changer
    : public Thread
{
public:
    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            AutoPtr<IInterface> mine = NewNumber(sWhich);
            while (true) {
                AutoPtr<IInterface> held;
                Integer stamp = -1;
                sHeld->Get(held, stamp);
                Boolean did = false;
                sHeld->CompareAndSet(held.Get(), mine, stamp, stamp + 1, &did);
                if (did) {
                    sDone++;
                    break;
                }
            }
        }
        return NOERROR;
    }

    static IAtomicStampedReference* sHeld;
    static Integer sTimes;
    static Integer sWhich;
    static std::atomic<Integer> sDone;
};

IAtomicStampedReference* Changer::sHeld = nullptr;
Integer Changer::sTimes = 0;
Integer Changer::sWhich = 0;
std::atomic<Integer> Changer::sDone(0);

/** Many threads changing it at once lose nothing. */
TEST(AtomicStampedReferenceTest, ManyThreadsChangingItAtOnceLoseNothing)
{
    const Integer THREADS = 8;
    const Integer TIMES = 200;

    AutoPtr<IInterface> one = NewNumber(0);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    Changer::sHeld = held.Get();
    Changer::sTimes = TIMES;
    Changer::sWhich = 1;
    Changer::sDone = 0;

    std::vector<AutoPtr<Changer>> changers;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Changer> changer = new Changer();
        changer->Constructor();
        ASSERT_EQ(NOERROR, changer->Start());
        changers.push_back(changer);
    }
    for (AutoPtr<Changer>& changer : changers) {
        ASSERT_EQ(NOERROR, changer->Join(30000));
    }

    EXPECT_EQ(THREADS * TIMES, Changer::sDone.load())
            << "every change that was answered yes was one that was made";

    // The stamp is how many times it was changed, because every change made
    // it one more than the stamp it was given with.
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->GetStamp(stamp));
    EXPECT_EQ(THREADS * TIMES, stamp)
            << "the stamp counts the changes, and two threads were never "
               "answered yes for the same one";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
