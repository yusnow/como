/**
 * What is asked of an object held together with a mark that is either on it
 * or not: CAtomicMarkableReference, the counterpart of
 * java.util.concurrent.atomic.AtomicMarkableReference.
 *
 * It is the same thing as a reference with a stamp for a caller that has two
 * times of holding to tell apart rather than a great many, so what is asked
 * of it is what is asked of that one, told with a mark.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.atomic.CAtomicMarkableReference.h"
#include "como.util.concurrent.atomic.IAtomicMarkableReference.h"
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
using como::util::concurrent::atomic::CAtomicMarkableReference;
using como::util::concurrent::atomic::IAtomicMarkableReference;
using como::util::concurrent::atomic::IID_IAtomicMarkableReference;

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

static AutoPtr<IAtomicMarkableReference> NewHeld(
    /* [in] */ IInterface* reference,
    /* [in] */ Boolean marked)
{
    AutoPtr<IAtomicMarkableReference> held;
    CAtomicMarkableReference::New(reference, marked,
            IID_IAtomicMarkableReference, (IInterface**)&held);
    return held;
}

/** What is asked of one the moment it is made. */
TEST(AtomicMarkableReferenceTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, true);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get());

    Boolean marked = false;
    EXPECT_EQ(NOERROR, held->IsMarked(marked));
    EXPECT_TRUE(marked);
}

/** The object and the mark are answered from the same moment. */
TEST(AtomicMarkableReferenceTest, WhatIsAskedForIsAnsweredFromOneMoment)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    Boolean marked = true;
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_FALSE(marked);

    EXPECT_EQ(NOERROR, held->Set(NewNumber(2), true));
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_EQ(2, NumberOf(got));
    EXPECT_TRUE(marked);
}

/** A change is made when both are what was expected, and only then. */
TEST(AtomicMarkableReferenceTest, WhatIsChangedIsChangedOnlyWhenBothStillAre)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    Boolean did = false;
    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, true, true, &did))
            << "the mark is not as it was said to be, so nothing is changed";
    EXPECT_FALSE(did);

    EXPECT_EQ(NOERROR, held->CompareAndSet(two, two, false, true, &did))
            << "the object is not what it was, so nothing is changed";
    EXPECT_FALSE(did);

    AutoPtr<IInterface> got;
    Boolean marked = true;
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_FALSE(marked);

    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, false, true, &did));
    EXPECT_TRUE(did);
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_EQ(2, NumberOf(got));
    EXPECT_TRUE(marked);
}

/** The mark can be set on its own, but only while the object is the same. */
TEST(AtomicMarkableReferenceTest, TheMarkIsSetWhileTheObjectStays)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    Boolean did = false;
    EXPECT_EQ(NOERROR, held->AttemptMark(two, true, &did));
    EXPECT_FALSE(did);

    EXPECT_EQ(NOERROR, held->AttemptMark(one, true, &did));
    EXPECT_TRUE(did);

    AutoPtr<IInterface> got;
    Boolean marked = false;
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_TRUE(one.Get() == got.Get()) << "the object held is not changed";
    EXPECT_TRUE(marked);
}

/** What is changed is answered as what it was, which is java's getAndSet. */
TEST(AtomicMarkableReferenceTest, WhatWasHeldIsAnsweredWhenItIsChanged)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, held->GetAndSet(two, true, was));
    EXPECT_TRUE(one.Get() == was.Get());

    Boolean marked = false;
    EXPECT_EQ(NOERROR, held->Get(was, marked));
    EXPECT_EQ(2, NumberOf(was));
    EXPECT_TRUE(marked);
}

/**
 * A thread that marks what is held and takes the mark off again, over and
 * over, each time saying how it expects to find it.
 */
class Marker
    : public Thread
{
public:
    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            while (true) {
                AutoPtr<IInterface> held;
                Boolean marked = false;
                sHeld->Get(held, marked);
                Boolean did = false;
                sHeld->CompareAndSet(held.Get(), held.Get(), marked, ! marked,
                        &did);
                if (did) {
                    sDone++;
                    break;
                }
            }
        }
        return NOERROR;
    }

    static IAtomicMarkableReference* sHeld;
    static Integer sTimes;
    static std::atomic<Integer> sDone;
};

IAtomicMarkableReference* Marker::sHeld = nullptr;
Integer Marker::sTimes = 0;
std::atomic<Integer> Marker::sDone(0);

/** Many threads turning the mark over at once lose nothing. */
TEST(AtomicMarkableReferenceTest, ManyThreadsTurningTheMarkLoseNothing)
{
    const Integer THREADS = 8;
    const Integer TIMES = 200;

    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    Marker::sHeld = held.Get();
    Marker::sTimes = TIMES;
    Marker::sDone = 0;

    std::vector<AutoPtr<Marker>> markers;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Marker> marker = new Marker();
        marker->Constructor();
        ASSERT_EQ(NOERROR, marker->Start());
        markers.push_back(marker);
    }
    for (AutoPtr<Marker>& marker : markers) {
        ASSERT_EQ(NOERROR, marker->Join(30000));
    }

    EXPECT_EQ(THREADS * TIMES, Marker::sDone.load())
            << "every turn of the mark that was answered yes was one that "
               "was made";

    // An even number of turns leaves the mark as it was; nobody was answered
    // yes twice for the same way of finding it, or the count would not be
    // this.
    Boolean marked = true;
    EXPECT_EQ(NOERROR, held->IsMarked(marked));
    EXPECT_FALSE(marked) << "an even number of turns leaves it as it was";

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get()) << "and the object held never moved";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
