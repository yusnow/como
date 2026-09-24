//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

// What is asked here is a typed buffer of its own - DoubleBuffer::Allocate,
// Wrap, and the five classes like it - rather than a typed view taken over a
// ByteBuffer, which is what testByteBufferViews covers. One of these is built
// on a Heap*Buffer of its own kind, a class that no other test reaches, with
// index arithmetic of its own over the array behind it.
//
// Every case below runs once for each of the six kinds, and names the kind it
// fails in.

#include <como/io/CharBuffer.h>
#include <como/io/DoubleBuffer.h>
#include <como/io/FloatBuffer.h>
#include <como/io/IntegerBuffer.h>
#include <como/io/LongBuffer.h>
#include <como/io/ShortBuffer.h>
#include "como.io.IBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como.io.IDoubleBuffer.h"
#include "como.io.IFloatBuffer.h"
#include "como.io.IIntegerBuffer.h"
#include "como.io.ILongBuffer.h"
#include "como.io.IShortBuffer.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::CharBuffer;
using como::io::DoubleBuffer;
using como::io::E_BUFFER_OVERFLOW_EXCEPTION;
using como::io::E_BUFFER_UNDERFLOW_EXCEPTION;
using como::io::E_INVALID_MARK_EXCEPTION;
using como::io::E_READ_ONLY_BUFFER_EXCEPTION;
using como::io::FloatBuffer;
using como::io::IBuffer;
using como::io::ICharBuffer;
using como::io::IDoubleBuffer;
using como::io::IFloatBuffer;
using como::io::IIntegerBuffer;
using como::io::IntegerBuffer;
using como::io::ILongBuffer;
using como::io::IShortBuffer;
using como::io::LongBuffer;
using como::io::ShortBuffer;

namespace {

//-------------------------------------------------------------------------
// One kind of typed buffer: the class that makes it, the type it holds, and
// the interface it is asked through.
//-------------------------------------------------------------------------
template<typename TBuf, typename TVal, typename IBuf>
class Kind
{
public:
    using Ifc = IBuf;
    using Elem = TVal;

    explicit Kind(
        /* [in] */ const char* name)
        : mName(name)
    {}

    ECode Allocate(
        /* [in] */ Integer capacity,
        /* [out] */ IBuf** buffer) const
    {
        return TBuf::Allocate(capacity, buffer);
    }

    ECode WrapWhole(
        /* [in] */ const Array<TVal>& array,
        /* [out] */ IBuf** buffer) const
    {
        return TBuf::Wrap(array, buffer);
    }

    ECode WrapPart(
        /* [in] */ const Array<TVal>& array,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ IBuf** buffer) const
    {
        return TBuf::Wrap(array, offset, length, buffer);
    }

    // Counting up from one rather than from zero: thereby a value is different
    // from what an empty place already holds, so a read that was answered with
    // nothing can be told from one that was answered with something.
    TVal Value(
        /* [in] */ Integer n) const
    {
        return static_cast<TVal>(n + 1);
    }

    // Not one: enough room for what the cases below ask of it, including runs
    // that are longer than what is left.
    Integer Capacity() const
    {
        return 8;
    }

    const char* Name() const
    {
        return mName;
    }

private:
    const char* mName;
};

#define RUN_EACH_KIND(BODY)                                                   \
    {                                                                         \
        SCOPED_TRACE("DoubleBuffer");                                         \
        BODY(Kind<DoubleBuffer, Double, IDoubleBuffer>("DoubleBuffer"));      \
    }                                                                         \
    {                                                                         \
        SCOPED_TRACE("FloatBuffer");                                          \
        BODY(Kind<FloatBuffer, Float, IFloatBuffer>("FloatBuffer"));          \
    }                                                                         \
    {                                                                         \
        SCOPED_TRACE("LongBuffer");                                           \
        BODY(Kind<LongBuffer, Long, ILongBuffer>("LongBuffer"));              \
    }                                                                         \
    {                                                                         \
        SCOPED_TRACE("IntegerBuffer");                                        \
        BODY(Kind<IntegerBuffer, Integer, IIntegerBuffer>("IntegerBuffer"));  \
    }                                                                         \
    {                                                                         \
        SCOPED_TRACE("ShortBuffer");                                          \
        BODY(Kind<ShortBuffer, Short, IShortBuffer>("ShortBuffer"));          \
    }                                                                         \
    {                                                                         \
        SCOPED_TRACE("CharBuffer");                                           \
        BODY(Kind<CharBuffer, Char, ICharBuffer>("CharBuffer"));              \
    }

//-------------------------------------------------------------------------
// A buffer answers each of these through an out parameter, and nearly every
// assertion below is about one of them.
//-------------------------------------------------------------------------
Integer CapacityOf(
    /* [in] */ IBuffer* buffer)
{
    Integer capacity = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetCapacity(capacity)));
    return capacity;
}

Integer PositionOf(
    /* [in] */ IBuffer* buffer)
{
    Integer position = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetPosition(position)));
    return position;
}

Integer LimitOf(
    /* [in] */ IBuffer* buffer)
{
    Integer limit = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetLimit(limit)));
    return limit;
}

Integer RemainingOf(
    /* [in] */ IBuffer* buffer)
{
    Integer remaining = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->Remaining(remaining)));
    return remaining;
}

Boolean HasRemainingOf(
    /* [in] */ IBuffer* buffer)
{
    Boolean has = false;
    EXPECT_TRUE(SUCCEEDED(buffer->HasRemaining(has)));
    return has;
}

//-------------------------------------------------------------------------
// Allocate: what it makes, and what it refuses to make.
//-------------------------------------------------------------------------

/**
 * Allocated, a buffer is as wide as it was asked to be, and is at the very
 * beginning of itself with the whole of itself still to be written into.
 */
template<typename K>
static void AllocateGivesABufferOfThatCapacityBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    ASSERT_NE(nullptr, buffer.Get());

    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());
    EXPECT_EQ(kind.Capacity(), CapacityOf(asBuffer));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(kind.Capacity(), LimitOf(asBuffer));
    EXPECT_EQ(kind.Capacity(), RemainingOf(asBuffer));
    EXPECT_TRUE(HasRemainingOf(asBuffer));

    // One of these is not a direct buffer: it is array-backed, whether it was
    // made with an array or not.
    Boolean direct = true;
    EXPECT_EQ(NOERROR, asBuffer->IsDirect(direct));
    EXPECT_FALSE(direct);

    Boolean readOnly = true;
    EXPECT_EQ(NOERROR, asBuffer->IsReadOnly(readOnly));
    EXPECT_FALSE(readOnly);
}

TEST(TypedBuffers, AllocateGivesABufferOfThatCapacity)
{
    RUN_EACH_KIND(AllocateGivesABufferOfThatCapacityBody);
}

/**
 * A buffer of no capacity is one that nothing can be put into and nothing can
 * be taken out of, in every one of the ways either is asked.
 */
template<typename K>
static void AllocateOfNoCapacityHoldsNothingBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(0, &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    EXPECT_EQ(0, CapacityOf(asBuffer));
    EXPECT_EQ(0, RemainingOf(asBuffer));
    EXPECT_FALSE(HasRemainingOf(asBuffer));

    Elem v = kind.Value(0);
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put(v));
    EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->Get(v));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Put(0, v));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(0, v));
}

TEST(TypedBuffers, AllocateOfNoCapacityHoldsNothing)
{
    RUN_EACH_KIND(AllocateOfNoCapacityHoldsNothingBody);
}

/**
 * A width that is not a width at all is refused rather than made.
 */
template<typename K>
static void AllocateRefusesANegativeCapacityBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;

    AutoPtr<Ifc> buffer;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, kind.Allocate(-1, &buffer));
}

TEST(TypedBuffers, AllocateRefusesANegativeCapacity)
{
    RUN_EACH_KIND(AllocateRefusesANegativeCapacityBody);
}

//-------------------------------------------------------------------------
// Wrap: a buffer over an array it does not own.
//-------------------------------------------------------------------------

/**
 * Wrapped over the whole of an array, the buffer is the width of that array,
 * and what goes into it goes into the array.
 */
template<typename K>
static void WrapWholeWritesThroughToTheArrayBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    Array<Elem> backing(4);
    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.WrapWhole(backing, &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    EXPECT_EQ(4, CapacityOf(asBuffer));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(4, LimitOf(asBuffer));

    Boolean hasArray = false;
    EXPECT_EQ(NOERROR, buffer->HasArray(hasArray));
    EXPECT_TRUE(hasArray);

    Elem written = kind.Value(2);
    ASSERT_EQ(NOERROR, buffer->Put(2, written));

    // It is the array that was given that was written in, not a copy of it.
    EXPECT_EQ(written, backing[2]);
    EXPECT_EQ((Elem)0, backing[0]);

    Elem read = (Elem)0;
    ASSERT_EQ(NOERROR, buffer->Get(2, read));
    EXPECT_EQ(written, read);
}

TEST(TypedBuffers, WrapWholeWritesThroughToTheArray)
{
    RUN_EACH_KIND(WrapWholeWritesThroughToTheArrayBody);
}

/**
 * Wrapped over part of an array, the buffer is only ever as wide as that part:
 * what is outside it is not there to be written in or read out.
 */
template<typename K>
static void WrapPartIsOnlyThatWideBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    Array<Elem> backing = { (Elem)0, (Elem)0, (Elem)0, (Elem)0,
                            (Elem)0, (Elem)0 };
    AutoPtr<Ifc> buffer;
    // The middle two, and neither of the two outside them.
    ASSERT_EQ(NOERROR, kind.WrapPart(backing, 2, 2, &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    // Wrapped over two places in the middle, it is as wide as the array as a
    // whole: it is the limit, not the width, that is only those two places.
    EXPECT_EQ(backing.GetLength(), CapacityOf(asBuffer));
    EXPECT_EQ(2, PositionOf(asBuffer));
    EXPECT_EQ(4, LimitOf(asBuffer));

    EXPECT_EQ(NOERROR, buffer->Put((Elem)kind.Value(0)));
    EXPECT_EQ(NOERROR, buffer->Put((Elem)kind.Value(1)));
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put((Elem)kind.Value(2)));

    EXPECT_EQ(kind.Value(0), backing[2]);
    EXPECT_EQ(kind.Value(1), backing[3]);
    EXPECT_EQ((Elem)0, backing[1]);
    EXPECT_EQ((Elem)0, backing[4]);
}

TEST(TypedBuffers, WrapPartIsOnlyThatWide)
{
    RUN_EACH_KIND(WrapPartIsOnlyThatWideBody);
}

/**
 * A part of an array that is not there cannot be wrapped.
 */
template<typename K>
static void WrapRefusesAPartThatIsNotThereBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    Array<Elem> backing(4);
    AutoPtr<Ifc> buffer;

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              kind.WrapPart(backing, -1, 2, &buffer));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              kind.WrapPart(backing, 0, -1, &buffer));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              kind.WrapPart(backing, 0, 5, &buffer));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              kind.WrapPart(backing, 3, 2, &buffer));
}

TEST(TypedBuffers, WrapRefusesAPartThatIsNotThere)
{
    RUN_EACH_KIND(WrapRefusesAPartThatIsNotThereBody);
}

//-------------------------------------------------------------------------
// Get and Put in their relative form: they move the buffer along.
//-------------------------------------------------------------------------

/**
 * Put and Get walk the buffer forward, and each of them stops where it must:
 * reading stopped by the limit rather than by the width of it.
 */
template<typename K>
static void RelativeGetAndPutWalkThePositionBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    Integer n = LimitOf(asBuffer);
    for (Integer i = 0; i < n; i++) {
        ASSERT_EQ(NOERROR, buffer->Put(kind.Value(i)));
        EXPECT_EQ(i + 1, PositionOf(asBuffer));
    }
    EXPECT_EQ(0, RemainingOf(asBuffer));

    // One whole one more than it holds is refused, and the refusal does not
    // move it.
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put(kind.Value(n)));
    EXPECT_EQ(n, PositionOf(asBuffer));

    ASSERT_EQ(NOERROR, asBuffer->Flip());
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(n, LimitOf(asBuffer));

    Elem v = (Elem)0;
    for (Integer i = 0; i < n; i++) {
        ASSERT_EQ(NOERROR, buffer->Get(v));
        EXPECT_EQ(kind.Value(i), v);
        EXPECT_EQ(i + 1, PositionOf(asBuffer));
    }
    EXPECT_FALSE(HasRemainingOf(asBuffer));

    EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->Get(v));
    EXPECT_EQ(n, PositionOf(asBuffer));
}

TEST(TypedBuffers, RelativeGetAndPutWalkThePosition)
{
    RUN_EACH_KIND(RelativeGetAndPutWalkThePositionBody);
}

/**
 * What is asked for by place is answered without the buffer being moved: the
 * place it is at afterwards is the place it was at. The two places that are
 * not in it are refused, the one under it and the one just over it.
 */
template<typename K>
static void AbsoluteGetAndPutLeaveThePositionAloneBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());
    ASSERT_EQ(NOERROR, asBuffer->SetPosition(1));

    Integer last = CapacityOf(asBuffer) - 1;
    EXPECT_EQ(NOERROR, buffer->Put(0, kind.Value(0)));
    EXPECT_EQ(NOERROR, buffer->Put(last, kind.Value(last)));
    EXPECT_EQ(1, PositionOf(asBuffer));

    Elem v = (Elem)0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Put(-1, v));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(-1, v));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Put(last + 1, v));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(last + 1, v));
    EXPECT_EQ(1, PositionOf(asBuffer));

    ASSERT_EQ(NOERROR, buffer->Get(0, v));
    EXPECT_EQ(kind.Value(0), v);
    ASSERT_EQ(NOERROR, buffer->Get(last, v));
    EXPECT_EQ(kind.Value(last), v);
}

TEST(TypedBuffers, AbsoluteGetAndPutLeaveThePositionAlone)
{
    RUN_EACH_KIND(AbsoluteGetAndPutLeaveThePositionAloneBody);
}

//-------------------------------------------------------------------------
// Get and Put a run of values at a time.
//-------------------------------------------------------------------------

/**
 * A run of values is moved together, and comes back out in the order it went
 * in.
 */
template<typename K>
static void BulkGetAndPutMoveARunAtATimeBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    Array<Elem> three = { kind.Value(0), kind.Value(1), kind.Value(2) };
    ASSERT_EQ(NOERROR, buffer->Put(three));
    EXPECT_EQ(3, PositionOf(asBuffer));

    ASSERT_EQ(NOERROR, asBuffer->Flip());
    Array<Elem> out(3);
    ASSERT_EQ(NOERROR, buffer->Get(out));
    EXPECT_EQ(kind.Value(0), out[0]);
    EXPECT_EQ(kind.Value(1), out[1]);
    EXPECT_EQ(kind.Value(2), out[2]);
    EXPECT_EQ(3, PositionOf(asBuffer));
}

TEST(TypedBuffers, BulkGetAndPutMoveARunAtATime)
{
    RUN_EACH_KIND(BulkGetAndPutMoveARunAtATimeBody);
}

/**
 * A run longer than what is left is refused, whichever end of it overflows,
 * and nothing is moved by the refusal.
 */
template<typename K>
static void BulkGetAndPutRefuseARunThatDoesNotFitBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(4, &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    Array<Elem> five = { kind.Value(0), kind.Value(1), kind.Value(2),
                         kind.Value(3), kind.Value(4) };

    // More than there is room for.
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put(five));
    EXPECT_EQ(0, PositionOf(asBuffer));

    EXPECT_EQ(NOERROR, buffer->Put(five, 0, 2));
    EXPECT_EQ(2, PositionOf(asBuffer));
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put(five, 0, 3));
    EXPECT_EQ(2, PositionOf(asBuffer));

    ASSERT_EQ(NOERROR, asBuffer->Flip());

    Array<Elem> out(5);
    EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->Get(out));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->Get(out, 0, 3));
    EXPECT_EQ(0, PositionOf(asBuffer));

    // A run asked for at a place that is not in the destination, whatever its
    // length.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(out, -1, 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(out, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(out, 5, 1));
    EXPECT_EQ(0, PositionOf(asBuffer));
}

TEST(TypedBuffers, BulkGetAndPutRefuseARunThatDoesNotFit)
{
    RUN_EACH_KIND(BulkGetAndPutRefuseARunThatDoesNotFitBody);
}

/**
 * Another buffer's remaining contents can be poured in, but not more than
 * there is room for.
 */
template<typename K>
static void PutAnotherBuffersContentsBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> source;
    ASSERT_EQ(NOERROR, kind.Allocate(4, &source));
    // Written into and then turned around, so that what is left of it is what
    // was written into it rather than the room that is left in it.
    ASSERT_EQ(NOERROR, source->Put(kind.Value(0)));
    ASSERT_EQ(NOERROR, source->Put(kind.Value(1)));
    AutoPtr<IBuffer> asSource = IBuffer::Probe(source);
    ASSERT_NE(nullptr, asSource.Get());
    ASSERT_EQ(NOERROR, asSource->Flip());
    ASSERT_EQ(2, RemainingOf(asSource));

    AutoPtr<Ifc> destination;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &destination));
    AutoPtr<IBuffer> asDestination = IBuffer::Probe(destination);
    ASSERT_NE(nullptr, asDestination.Get());

    ASSERT_EQ(NOERROR, destination->Put(source));
    EXPECT_EQ(2, PositionOf(asDestination));

    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, destination->Get(0, v));
    EXPECT_EQ(kind.Value(0), v);
    ASSERT_EQ(NOERROR, destination->Get(1, v));
    EXPECT_EQ(kind.Value(1), v);

    // Nothing left in the one it came from, so there is nothing more to take,
    // and asking again is not an error: it simply moves nothing.
    EXPECT_EQ(NOERROR, destination->Put(source));
    EXPECT_EQ(2, PositionOf(asDestination));
}

TEST(TypedBuffers, PutAnotherBuffersContents)
{
    RUN_EACH_KIND(PutAnotherBuffersContentsBody);
}

/**
 * A buffer cannot be poured into itself.
 */
template<typename K>
static void PutItselfIsRefusedBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, buffer->Put(buffer));
}

TEST(TypedBuffers, PutItselfIsRefused)
{
    RUN_EACH_KIND(PutItselfIsRefusedBody);
}

//-------------------------------------------------------------------------
// Derived buffers: read-only, slice, duplicate.
//-------------------------------------------------------------------------

/**
 * Asked for one that cannot be written in, it gives back the same values and
 * refuses every way of writing.
 */
template<typename K>
static void AsReadOnlyBufferRefusesWritingBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(0)));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(1)));

    AutoPtr<Ifc> readOnly;
    ASSERT_EQ(NOERROR, buffer->AsReadOnlyBuffer(readOnly));
    ASSERT_NE(nullptr, readOnly.Get());
    AutoPtr<IBuffer> asReadOnly = IBuffer::Probe(readOnly);
    ASSERT_NE(nullptr, asReadOnly.Get());

    Boolean isReadOnly = false;
    ASSERT_EQ(NOERROR, asReadOnly->IsReadOnly(isReadOnly));
    EXPECT_TRUE(isReadOnly);

    ASSERT_EQ(NOERROR, asReadOnly->SetPosition(0));
    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, readOnly->Get(v));
    EXPECT_EQ(kind.Value(0), v);

    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, readOnly->Put(kind.Value(9)));
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, readOnly->Put(0, kind.Value(9)));

    Array<Elem> run = { kind.Value(9) };
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, readOnly->Put(run));

    // Sliced further, the piece of it is one that cannot be written in either.
    AutoPtr<Ifc> piece;
    ASSERT_EQ(NOERROR, readOnly->Slice(piece));
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, piece->Put(kind.Value(9)));
}

TEST(TypedBuffers, AsReadOnlyBufferRefusesWriting)
{
    RUN_EACH_KIND(AsReadOnlyBufferRefusesWritingBody);
}

/**
 * Sliced, a buffer gives its remaining contents only: as wide as what was left
 * of it, and starting again at the beginning of that.
 */
template<typename K>
static void SliceIsWhatIsLeftOfItBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(0)));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(1)));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(2)));

    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());
    ASSERT_EQ(NOERROR, asBuffer->SetPosition(1));

    AutoPtr<Ifc> slice;
    ASSERT_EQ(NOERROR, buffer->Slice(slice));
    AutoPtr<IBuffer> asSlice = IBuffer::Probe(slice);
    ASSERT_NE(nullptr, asSlice.Get());

    EXPECT_EQ(kind.Capacity() - 1, CapacityOf(asSlice));
    EXPECT_EQ(0, PositionOf(asSlice));
    EXPECT_EQ(kind.Capacity() - 1, LimitOf(asSlice));

    // Written in the slice, it is in the buffer it was cut from.
    ASSERT_EQ(NOERROR, slice->Put(0, kind.Value(9)));
    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, buffer->Get(1, v));
    EXPECT_EQ(kind.Value(9), v);
}

TEST(TypedBuffers, SliceIsWhatIsLeftOfIt)
{
    RUN_EACH_KIND(SliceIsWhatIsLeftOfItBody);
}

/**
 * Duplicated, it is the same contents with a place of its own: moving one does
 * not move the other.
 */
template<typename K>
static void DuplicateSharesTheContentsButNotThePlaceBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(0)));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(1)));

    AutoPtr<Ifc> duplicate;
    ASSERT_EQ(NOERROR, buffer->Duplicate(duplicate));
    AutoPtr<IBuffer> asDuplicate = IBuffer::Probe(duplicate);
    ASSERT_NE(nullptr, asDuplicate.Get());

    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());
    EXPECT_EQ(CapacityOf(asBuffer), CapacityOf(asDuplicate));

    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, duplicate->Get(1, v));
    EXPECT_EQ(kind.Value(1), v);

    // Moved, the copy is not moved with it: it keeps the place it had when it
    // was made.
    ASSERT_EQ(NOERROR, asBuffer->SetPosition(0));
    EXPECT_EQ(2, PositionOf(asDuplicate));

    // Written through one, it is there for the other.
    ASSERT_EQ(NOERROR, duplicate->Put(2, kind.Value(9)));
    ASSERT_EQ(NOERROR, buffer->Get(2, v));
    EXPECT_EQ(kind.Value(9), v);
}

TEST(TypedBuffers, DuplicateSharesTheContentsButNotThePlace)
{
    RUN_EACH_KIND(DuplicateSharesTheContentsButNotThePlaceBody);
}

//-------------------------------------------------------------------------
// The state a buffer is in: the place it is at, and where it reads up to.
//-------------------------------------------------------------------------

/**
 * Marked where it is and read on, it can be put back where it was marked;
 * asked to go back after being moved behind the mark, it is refused.
 */
template<typename K>
static void MarkAndResetGoBackToThePlaceMarkedBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(0)));
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(1)));

    ASSERT_EQ(NOERROR, asBuffer->Mark());
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(2)));
    EXPECT_EQ(3, PositionOf(asBuffer));

    ASSERT_EQ(NOERROR, asBuffer->Reset());
    EXPECT_EQ(2, PositionOf(asBuffer));

    // Moved behind the mark, the mark is given up, and then there is nowhere
    // to go back to.
    ASSERT_EQ(NOERROR, asBuffer->SetPosition(1));
    EXPECT_EQ(E_INVALID_MARK_EXCEPTION, asBuffer->Reset());

    // Written where the buffer was put back to, the new value is there; what
    // was written before it, before the buffer was put back, is still there.
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(3)));
    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, buffer->Get(0, v));
    EXPECT_EQ(kind.Value(0), v);
}

TEST(TypedBuffers, MarkAndResetGoBackToThePlaceMarked)
{
    RUN_EACH_KIND(MarkAndResetGoBackToThePlaceMarkedBody);
}

/**
 * Cleared, the place it is at and the length it reads up to are given up, but
 * what is in it is not.
 */
template<typename K>
static void ClearGivesUpThePlaceAndKeepsTheContentsBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(0)));
    ASSERT_EQ(NOERROR, asBuffer->Flip());
    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, buffer->Get(v));
    EXPECT_EQ(kind.Value(0), v);
    EXPECT_EQ(1, PositionOf(asBuffer));

    ASSERT_EQ(NOERROR, asBuffer->Clear());
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(kind.Capacity(), LimitOf(asBuffer));

    ASSERT_EQ(NOERROR, buffer->Get(0, v));
    EXPECT_EQ(kind.Value(0), v);
}

TEST(TypedBuffers, ClearGivesUpThePlaceAndKeepsTheContents)
{
    RUN_EACH_KIND(ClearGivesUpThePlaceAndKeepsTheContentsBody);
}

/**
 * Compacted, what has not been read out of it is moved to the front, and the
 * buffer is left right after that with the rest of itself still to write into.
 */
template<typename K>
static void CompactMovesWhatWasNotReadForwardBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    AutoPtr<Ifc> buffer;
    ASSERT_EQ(NOERROR, kind.Allocate(kind.Capacity(), &buffer));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_NE(nullptr, asBuffer.Get());

    for (Integer i = 0; i < 5; i++) {
        ASSERT_EQ(NOERROR, buffer->Put(kind.Value(i)));
    }
    ASSERT_EQ(NOERROR, asBuffer->SetPosition(3));

    ASSERT_EQ(NOERROR, buffer->Compact());

    EXPECT_EQ(kind.Capacity() - 3, PositionOf(asBuffer));
    EXPECT_EQ(kind.Capacity(), LimitOf(asBuffer));

    // What had been read past is gone; what had not is at the front, and in
    // the order it was written in.
    Elem v = (Elem)0;
    ASSERT_EQ(NOERROR, buffer->Get(0, v));
    EXPECT_EQ(kind.Value(3), v);
    ASSERT_EQ(NOERROR, buffer->Get(1, v));
    EXPECT_EQ(kind.Value(4), v);

    // Written after it, the new value is after what was moved forward.
    ASSERT_EQ(NOERROR, buffer->Put(kind.Value(8)));
    ASSERT_EQ(NOERROR, buffer->Get(kind.Capacity() - 3, v));
    EXPECT_EQ(kind.Value(8), v);
}

TEST(TypedBuffers, CompactMovesWhatWasNotReadForward)
{
    RUN_EACH_KIND(CompactMovesWhatWasNotReadForwardBody);
}

}  // namespace

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
