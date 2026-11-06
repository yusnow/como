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

#include <como/io/ByteBuffer.h>
#include <como/io/CharBuffer.h>
#include <como/io/DoubleBuffer.h>
#include <como/io/FloatBuffer.h>
#include <como/io/IntegerBuffer.h>
#include <como/io/LongBuffer.h>
#include <como/io/ShortBuffer.h>
#include "como.io.IBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como.io.ICharBufferFactory.h"
#include "como/core/CoreUtils.h"
#include "como.io.CCharBufferFactory.h"
#include "como.io.IByteBufferFactory.h"
#include "como.io.CByteBufferFactory.h"
#include "como.io.IByteBuffer.h"
#include "como/io/CharBufferFactory.h"
#include "como.io.IDoubleBuffer.h"
#include "como.io.IFloatBuffer.h"
#include "como.io.IIntegerBuffer.h"
#include "como.io.ILongBuffer.h"
#include "como.io.IShortBuffer.h"
#include <comosp.h>
#include "como.core.IComparable.h"
#include <como/core/Math.h>
#include <cstdlib>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::IObject;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::CoreUtils;
using como::core::IComparable;
using como::core::Math;
using como::io::ByteBuffer;
using como::io::CByteBufferFactory;
using como::io::IByteBuffer;
using como::io::IByteBufferFactory;
using como::io::IID_IByteBufferFactory;
using como::io::CCharBufferFactory;
using como::io::CharBufferFactory;
using como::io::ICharBufferFactory;
using como::io::IID_ICharBufferFactory;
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


//-------------------------------------------------------------------------
// What java answers about the order, the sameness and the hash of a pair of
// typed buffers: hashCode, equals and compareTo, one row for each of the six
// kinds. The numbers are written in hexadecimal because a float and a double
// are named by the bits they are - the only way to write down a NaN, or a zero
// that says which side of the zero it is on, the same way in both languages.
//-------------------------------------------------------------------------

/** One row of the table below, written  kind|bitsA|bitsB|at. */
struct WhatJavaAnsweredAboutAPairOfBuffers {
    const char* row;
    const char* answers;
};

/** The pieces of a text at every one of the given separator. */
static void FieldsAtSign(
    /* [in] */ const String& text,
    /* [in] */ Char separator,
    /* [out] */ std::vector<String>& fields)
{
    fields.clear();
    Integer from = 0;
    while (from <= text.GetLength()) {
        Integer at = text.IndexOf(separator, from);
        if (at < 0) {
            at = text.GetLength();
        }
        fields.push_back(text.Substring(from, at));
        from = at + 1;
    }
}

/** The numbers one field of a row names, written in hexadecimal. */
static void BitsNamedBy(
    /* [in] */ const String& written,
    /* [out] */ std::vector<unsigned long long>& bits)
{
    std::vector<String> pieces;
    FieldsAtSign(written, U',', pieces);

    bits.clear();
    for (size_t i = 0;  i < pieces.size();  i++) {
        if (pieces[i].GetLength() > 0) {
            bits.push_back(strtoull(pieces[i].string(), nullptr, 16));
        }
    }
}

/** One typed buffer of the given kind, holding those numbers from place zero. */
static AutoPtr<IBuffer> BufferOfOneKind(
    /* [in] */ const String& kind,
    /* [in] */ const std::vector<unsigned long long>& bits)
{
    AutoPtr<IBuffer> made;
    Integer n = (Integer)bits.size();
    ECode ec = NOERROR;

    if (kind.Equals("i")) {
        AutoPtr<IIntegerBuffer> one;
        ec = IntegerBuffer::Allocate(n, (IIntegerBuffer**)&one);
        for (Integer i = 0;  SUCCEEDED(ec) && i < n;  i++) {
            ec = one->Put(i, (Integer)bits[i]);
        }
        made = IBuffer::Probe(one.Get());
    }
    else if (kind.Equals("s")) {
        AutoPtr<IShortBuffer> one;
        ec = ShortBuffer::Allocate(n, (IShortBuffer**)&one);
        for (Integer i = 0;  SUCCEEDED(ec) && i < n;  i++) {
            ec = one->Put(i, (Short)bits[i]);
        }
        made = IBuffer::Probe(one.Get());
    }
    else if (kind.Equals("c")) {
        AutoPtr<ICharBuffer> one;
        ec = CharBuffer::Allocate(n, (ICharBuffer**)&one);
        for (Integer i = 0;  SUCCEEDED(ec) && i < n;  i++) {
            ec = one->Put(i, (Char)bits[i]);
        }
        made = IBuffer::Probe(one.Get());
    }
    else if (kind.Equals("l")) {
        AutoPtr<ILongBuffer> one;
        ec = LongBuffer::Allocate(n, (ILongBuffer**)&one);
        for (Integer i = 0;  SUCCEEDED(ec) && i < n;  i++) {
            ec = one->Put(i, (Long)bits[i]);
        }
        made = IBuffer::Probe(one.Get());
    }
    else if (kind.Equals("f")) {
        AutoPtr<IFloatBuffer> one;
        ec = FloatBuffer::Allocate(n, (IFloatBuffer**)&one);
        for (Integer i = 0;  SUCCEEDED(ec) && i < n;  i++) {
            ec = one->Put(i, Math::IntegerBitsToFloat((Integer)bits[i]));
        }
        made = IBuffer::Probe(one.Get());
    }
    else {
        AutoPtr<IDoubleBuffer> one;
        ec = DoubleBuffer::Allocate(n, (IDoubleBuffer**)&one);
        for (Integer i = 0;  SUCCEEDED(ec) && i < n;  i++) {
            ec = one->Put(i, Math::LongBitsToDouble((Long)bits[i]));
        }
        made = IBuffer::Probe(one.Get());
    }

    EXPECT_TRUE(SUCCEEDED(ec));
    return made;
}

/** One answer, after a bar unless it is the first of them. */
static void AppendOneAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

/**
 * One row of the table, answered the way the java probe answers it: the hash of
 * each of the two buffers, whether they are the same, and which side of the
 * other the first one is on.
 */
static String AskAboutAPairOfBuffers(
    /* [in] */ const char* row)
{
    std::vector<String> fields;
    FieldsAtSign(String(row), U'|', fields);
    if (fields.size() < 4) {
        return String("!RuntimeException");
    }

    std::vector<unsigned long long> left, right;
    BitsNamedBy(fields[1], left);
    BitsNamedBy(fields[2], right);
    Integer at = atoi(fields[3].string());

    AutoPtr<IBuffer> one = BufferOfOneKind(fields[0], left);
    AutoPtr<IBuffer> other = BufferOfOneKind(fields[0], right);
    if (nullptr == one.Get() || nullptr == other.Get()) {
        return String("!NullPointerException");
    }

    EXPECT_EQ(NOERROR, one->SetPosition(at));
    EXPECT_EQ(NOERROR, other->SetPosition(at));

    String out;

    AutoPtr<IObject> leftAsObject = IObject::Probe(one.Get());
    AutoPtr<IObject> rightAsObject = IObject::Probe(other.Get());
    EXPECT_NE(nullptr, leftAsObject.Get());
    EXPECT_NE(nullptr, rightAsObject.Get());

    Long hashLeft = 0, hashRight = 0;
    EXPECT_EQ(NOERROR, leftAsObject->GetHashCode(hashLeft));
    EXPECT_EQ(NOERROR, rightAsObject->GetHashCode(hashRight));
    // java answers this one with an int, this side with a long; they agree once
    // the long is narrowed the way the arithmetic of java narrows it.
    AppendOneAnswer(out, String::Format("%d", (Integer)hashLeft));
    AppendOneAnswer(out, String::Format("%d", (Integer)hashRight));

    Boolean same = false;
    EXPECT_EQ(NOERROR, leftAsObject->Equals(other.Get(), same));
    AppendOneAnswer(out, same ? String("true") : String("false"));

    AutoPtr<IComparable> comparable = IComparable::Probe(one.Get());
    if (nullptr == comparable.Get()) {
        AppendOneAnswer(out, String("!ClassCastException"));
    }
    else {
        Integer cmp = 0;
        EXPECT_EQ(NOERROR, comparable->CompareTo(other.Get(), cmp));
        // java promises the side, not the number: only its sign is asked.
        AppendOneAnswer(out, cmp < 0 ? String("-1")
                                   : (cmp > 0 ? String("1") : String("0")));
    }

    return out;
}

static const WhatJavaAnsweredAboutAPairOfBuffers
        JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS[] = {
    { "i|0|0|0", "31|31|true|0" },
    { "i|1|0|0", "32|31|false|1" },
    { "i|7fffffff|ffffffff|0", "-2147483618|30|false|1" },
    { "i|80000000|1|0", "-2147483617|32|false|-1" },
    { "i|ffffffff|0|0", "30|31|false|-1" },
    { "i|7fffffff|0|0", "-2147483618|31|false|1" },
    { "i|1,2,3|1,2,3|0", "32737|32737|true|0" },
    { "i|1,2,3|2,3|1", "1056|34|false|-1" },
    { "i|1|1,2|0", "32|1024|false|-1" },
    { "i|ffffffff|fffffffe|0", "30|29|false|1" },
    { "s|ffff|1|0", "30|32|false|-1" },
    { "s|7fff|0|0", "32798|31|false|1" },
    { "s|0|ffff|0", "31|30|false|1" },
    { "c|ffff|1|0", "65566|32|false|1" },
    { "c|41|42|0", "96|97|false|-1" },
    { "c|0|0|0", "31|31|true|0" },
    { "l|100000000|0|0", "31|31|false|1" },
    { "l|100000000|1|0", "31|32|false|1" },
    { "l|ffffffffffffffff|0|0", "30|31|false|-1" },
    { "l|8000000000000000|1|0", "31|32|false|-1" },
    { "l|1000000000000|0|0", "31|31|false|1" },
    { "l|1|0|0", "32|31|false|1" },
    { "l|1,2,3|2,3|1", "1056|34|false|-1" },
    { "f|0|80000000|0", "31|31|true|0" },
    { "f|80000000|0|0", "31|31|true|0" },
    { "f|3fc00000|0|0", "32|31|false|1" },
    { "f|7fc00000|7fc00000|0", "31|31|true|0" },
    { "f|7fc00000|3f800000|0", "31|32|false|1" },
    { "f|3f800000|7fc00000|0", "32|31|false|-1" },
    { "f|3f800000|40000000|0", "32|33|false|-1" },
    { "f|7f800000|ff800000|0", "-2147483618|-2147483617|false|1" },
    { "f|7f800000|0|0", "-2147483618|31|false|1" },
    { "f|ffffffff|7fc00000|0", "31|31|true|0" },
    { "f|00000001|0|0", "31|31|false|1" },
    { "f|80000000|80000000|0", "31|31|true|0" },
    { "d|3ff8000000000000|0|0", "32|31|false|1" },
    { "d|0|8000000000000000|0", "31|31|true|0" },
    { "d|8000000000000000|0|0", "31|31|true|0" },
    { "d|7ff8000000000000|7ff8000000000000|0", "31|31|true|0" },
    { "d|7ff8000000000000|3ff0000000000000|0", "31|32|false|1" },
    { "d|41f0000000000000|0|0", "-2147483618|31|false|1" },
    { "d|3ff0000000000000|4000000000000000|0", "32|33|false|-1" },
    { "d|7ff0000000000000|0|0", "-2147483618|31|false|1" },
    { "d|ffffffffffffffff|7ff8000000000000|0", "31|31|true|0" },
    { "d|4ff0000000000000|0|0", "-2147483618|31|false|1" },
};

#define HOW_MANY_JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS \
    ((Integer)(sizeof(JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS) / \
               sizeof(JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS[0])))

TEST(TypedBuffers, WhatJavaAnswersAboutTheOrderTheSamenessAndTheHashOfAPair)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS;  i++) {
        String got = AskAboutAPairOfBuffers(
                JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS[i].row);
        EXPECT_STREQ(JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS[i].answers, got.string())
                << "the row: " << JAVA_ANSWERED_ABOUT_A_PAIR_OF_BUFFERS[i].row;
    }
}

/**
 * CharBuffer.read(CharBuffer) - the counterpart of java's method of that name:
 * what is left of a buffer is handed to another, as much as the other has room
 * for, and the answer is how many chars that was.
 *
 * Three ways of not reading: a target that refuses writing (java raises
 * ReadOnlyBufferException), a buffer read into itself (java raises
 * IllegalArgumentException), and a target that is not there (java raises
 * NullPointerException). None of them may be answered as "read n chars" - that
 * is a loss reported as a success.
 */
TEST(TypedBuffers, ReadingOneCharBufferIntoAnother)
{
    AutoPtr<ICharBuffer> source;
    ASSERT_EQ(NOERROR, CharBuffer::Allocate(4, (ICharBuffer**)&source));
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_EQ(NOERROR, source->Put((Char)('a' + i)));
    }
    ASSERT_EQ(NOERROR, IBuffer::Probe(source)->Flip());

    // Room for two of the four: two are handed over and the source moves on.
    AutoPtr<ICharBuffer> target;
    ASSERT_EQ(NOERROR, CharBuffer::Allocate(2, (ICharBuffer**)&target));
    Integer number = -1;
    ASSERT_EQ(NOERROR, source->Read(target, number));
    EXPECT_EQ(2, number);
    ASSERT_EQ(NOERROR, IBuffer::Probe(target)->Flip());
    String got;
    ASSERT_EQ(NOERROR, target->ToString(got));
    EXPECT_STREQ("ab", got.string());
    Integer position = -1;
    ASSERT_EQ(NOERROR, IBuffer::Probe(source)->GetPosition(position));
    EXPECT_EQ(2, position);

    // A target that refuses every write is refused, and the source stays where
    // it was rather than being said to have been read.
    AutoPtr<ICharBuffer> readOnly;
    ASSERT_EQ(NOERROR, target->AsReadOnlyBuffer(readOnly));
    ASSERT_TRUE(readOnly != nullptr);
    Integer refused = -1;
    EXPECT_EQ(como::io::E_READ_ONLY_BUFFER_EXCEPTION, source->Read(readOnly, refused));
    ASSERT_EQ(NOERROR, IBuffer::Probe(source)->GetPosition(position));
    EXPECT_EQ(2, position) << "the source did not move for a refusal";

    // A buffer read into itself takes nothing from itself.
    Integer self = -1;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, source->Read(source, self));
    ASSERT_EQ(NOERROR, IBuffer::Probe(source)->GetPosition(position));
    EXPECT_EQ(2, position);

    // Nothing is not a buffer to read into.
    Integer none = -1;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, source->Read(nullptr, none));

    // What is left of the source goes into another buffer whole, and a buffer
    // with nothing left answers -1.
    AutoPtr<ICharBuffer> rest;
    ASSERT_EQ(NOERROR, CharBuffer::Allocate(2, (ICharBuffer**)&rest));
    Integer left = -1;
    ASSERT_EQ(NOERROR, source->Read(rest, left));
    EXPECT_EQ(2, left);
    ASSERT_EQ(NOERROR, IBuffer::Probe(rest)->Flip());
    ASSERT_EQ(NOERROR, rest->ToString(got));
    EXPECT_STREQ("cd", got.string());

    Integer empty = 0;
    ASSERT_EQ(NOERROR, source->Read(rest, empty));
    EXPECT_EQ(-1, empty);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//---- What java answers to a scripted run over a typed buffer ----

/**
 * One scripted run over a typed buffer of its own, answered the way the java
 * probe answers it.
 */
static String AskOfATypedBuffer(
    /* [in] */ const char* row)
{
    AutoPtr<IBuffer> cur;
    AutoPtr<IBuffer> made;
    Integer kind = (Integer)'i';
    String out;

    auto answer = [&out](const String& one) {
        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += one;
    };
    auto answerLong = [&answer](Long value) {
        answer(String::Format("%lld", value));
    };
    auto refused = [&answer](ECode ec) {
        String name;
        if (ec == como::io::E_BUFFER_UNDERFLOW_EXCEPTION) {
            name = String("BufferUnderflowException");
        }
        else if (ec == como::io::E_BUFFER_OVERFLOW_EXCEPTION) {
            name = String("BufferOverflowException");
        }
        else if (ec == como::io::E_INVALID_MARK_EXCEPTION) {
            name = String("InvalidMarkException");
        }
        else if (ec == como::io::E_READ_ONLY_BUFFER_EXCEPTION) {
            name = String("ReadOnlyBufferException");
        }
        else if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
            name = String("IllegalArgumentException");
        }
        else if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
            name = String("NullPointerException");
        }
        else {
            name = String::Format("%d", ec);
        }
        answer(String("!") + name);
    };
    auto outcome = [&answer, &refused](ECode ec) {
        if (FAILED(ec)) {
            refused(ec);
        }
        else {
            answer(String("-"));
        }
    };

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

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("ai") || op.Equals("as") || op.Equals("ac") || op.Equals("al")) {
            Integer size = atoi(rest.string());
            AutoPtr<IBuffer> fresh;
            ECode ec = NOERROR;
            if (op.Equals("ai")) {
                AutoPtr<IIntegerBuffer> one;
                ec = IntegerBuffer::Allocate(size, (IIntegerBuffer**)&one);
                fresh = IBuffer::Probe(one.Get());
                kind = (Integer)'i';
            }
            else if (op.Equals("as")) {
                AutoPtr<IShortBuffer> one;
                ec = ShortBuffer::Allocate(size, (IShortBuffer**)&one);
                fresh = IBuffer::Probe(one.Get());
                kind = (Integer)'s';
            }
            else if (op.Equals("ac")) {
                AutoPtr<ICharBuffer> one;
                ec = CharBuffer::Allocate(size, (ICharBuffer**)&one);
                fresh = IBuffer::Probe(one.Get());
                kind = (Integer)'c';
            }
            else {
                AutoPtr<ILongBuffer> one;
                ec = LongBuffer::Allocate(size, (ILongBuffer**)&one);
                fresh = IBuffer::Probe(one.Get());
                kind = (Integer)'l';
            }
            made = nullptr;
            cur = fresh;
            outcome(ec);
            continue;
        }

        if (nullptr == cur.Get()) {
            answer(String("!NullPointerException"));
            continue;
        }

        if (op.Equals("pv")) {
            Long wide = (Long)atoll(rest.string());
            Integer narrow = (Integer)wide;
            ECode ec = NOERROR;
            if (kind == (Integer)'i') {
                ec = IIntegerBuffer::Probe(cur.Get())->Put(narrow);
            }
            else if (kind == (Integer)'s') {
                ec = IShortBuffer::Probe(cur.Get())->Put((Short)narrow);
            }
            else if (kind == (Integer)'c') {
                ec = ICharBuffer::Probe(cur.Get())->Put((Char)narrow);
            }
            else {
                ec = ILongBuffer::Probe(cur.Get())->Put(wide);
            }
            outcome(ec);
        }
        else if (op.Equals("gv") || op.Equals("gt")) {
            ECode ec = NOERROR;
            String said;
            Boolean atAPlace = op.Equals("gt");
            Integer at = atAPlace ? atoi(rest.string()) : 0;
            if (kind == (Integer)'i') {
                Integer one = 0;
                IIntegerBuffer* asInts = IIntegerBuffer::Probe(cur.Get());
                ec = atAPlace ? asInts->Get(at, one) : asInts->Get(one);
                said = String::Format("%d", one);
            }
            else if (kind == (Integer)'s') {
                Short one = 0;
                IShortBuffer* asShorts = IShortBuffer::Probe(cur.Get());
                ec = atAPlace ? asShorts->Get(at, one) : asShorts->Get(one);
                said = String::Format("%d", (Integer)one);
            }
            else if (kind == (Integer)'c') {
                Char one = 0;
                ICharBuffer* asChars = ICharBuffer::Probe(cur.Get());
                ec = atAPlace ? asChars->Get(at, one) : asChars->Get(one);
                said = String::Format("%d", (Integer)one);
            }
            else {
                Long one = 0;
                ILongBuffer* asLongs = ILongBuffer::Probe(cur.Get());
                ec = atAPlace ? asLongs->Get(at, one) : asLongs->Get(one);
                said = String::Format("%lld", one);
            }
            if (FAILED(ec)) {
                refused(ec);
            }
            else {
                answer(said);
            }
        }
        else if (op.Equals("st")) {
            Integer comma = rest.IndexOf(",");
            Integer at = atoi(rest.Substring(0, comma).string());
            Long wide = (Long)atoll(rest.Substring(comma + 1, rest.GetLength()).string());
            Integer narrow = (Integer)wide;
            ECode ec = NOERROR;
            if (kind == (Integer)'i') {
                ec = IIntegerBuffer::Probe(cur.Get())->Put(at, narrow);
            }
            else if (kind == (Integer)'s') {
                ec = IShortBuffer::Probe(cur.Get())->Put(at, (Short)narrow);
            }
            else if (kind == (Integer)'c') {
                ec = ICharBuffer::Probe(cur.Get())->Put(at, (Char)narrow);
            }
            else {
                ec = ILongBuffer::Probe(cur.Get())->Put(at, wide);
            }
            outcome(ec);
        }
        else if (op.Equals("pos")) {
            if (rest.GetLength() == 0) {
                Integer at = -1;
                ECode ec = cur->GetPosition(at);
                if (FAILED(ec)) {
                    refused(ec);
                }
                else {
                    answerLong(at);
                }
            }
            else {
                outcome(cur->SetPosition(atoi(rest.string())));
            }
        }
        else if (op.Equals("lim")) {
            if (rest.GetLength() == 0) {
                Integer at = -1;
                ECode ec = cur->GetLimit(at);
                if (FAILED(ec)) {
                    refused(ec);
                }
                else {
                    answerLong(at);
                }
            }
            else {
                outcome(cur->SetLimit(atoi(rest.string())));
            }
        }
        else if (op.Equals("cap")) {
            Integer size = -1;
            ECode ec = cur->GetCapacity(size);
            if (FAILED(ec)) {
                refused(ec);
            }
            else {
                answerLong(size);
            }
        }
        else if (op.Equals("rem")) {
            Integer size = -1;
            ECode ec = cur->Remaining(size);
            if (FAILED(ec)) {
                refused(ec);
            }
            else {
                answerLong(size);
            }
        }
        else if (op.Equals("hr")) {
            Boolean more = false;
            ECode ec = cur->HasRemaining(more);
            if (FAILED(ec)) {
                refused(ec);
            }
            else {
                answer(more ? String("true") : String("false"));
            }
        }
        else if (op.Equals("fl")) {
            outcome(cur->Flip());
        }
        else if (op.Equals("rw")) {
            outcome(cur->Rewind());
        }
        else if (op.Equals("cl")) {
            outcome(cur->Clear());
        }
        else if (op.Equals("mk")) {
            outcome(cur->Mark());
        }
        else if (op.Equals("rs")) {
            outcome(cur->Reset());
        }
        else if (op.Equals("cp")) {
            ECode ec = NOERROR;
            if (kind == (Integer)'i') {
                ec = IIntegerBuffer::Probe(cur.Get())->Compact();
            }
            else if (kind == (Integer)'s') {
                ec = IShortBuffer::Probe(cur.Get())->Compact();
            }
            else if (kind == (Integer)'c') {
                ec = ICharBuffer::Probe(cur.Get())->Compact();
            }
            else {
                ec = ILongBuffer::Probe(cur.Get())->Compact();
            }
            outcome(ec);
        }
        else if (op.Equals("dp") || op.Equals("sl") || op.Equals("ro")) {
            ECode ec = NOERROR;
            AutoPtr<IBuffer> next;
            if (kind == (Integer)'i') {
                AutoPtr<IIntegerBuffer> one;
                IIntegerBuffer* asInts = IIntegerBuffer::Probe(cur.Get());
                ec = op.Equals("dp") ? asInts->Duplicate(one)
                        : op.Equals("sl") ? asInts->Slice(one)
                        : asInts->AsReadOnlyBuffer(one);
                next = IBuffer::Probe(one.Get());
            }
            else if (kind == (Integer)'s') {
                AutoPtr<IShortBuffer> one;
                IShortBuffer* asShorts = IShortBuffer::Probe(cur.Get());
                ec = op.Equals("dp") ? asShorts->Duplicate(one)
                        : op.Equals("sl") ? asShorts->Slice(one)
                        : asShorts->AsReadOnlyBuffer(one);
                next = IBuffer::Probe(one.Get());
            }
            else if (kind == (Integer)'c') {
                AutoPtr<ICharBuffer> one;
                ICharBuffer* asChars = ICharBuffer::Probe(cur.Get());
                ec = op.Equals("dp") ? asChars->Duplicate(one)
                        : op.Equals("sl") ? asChars->Slice(one)
                        : asChars->AsReadOnlyBuffer(one);
                next = IBuffer::Probe(one.Get());
            }
            else {
                AutoPtr<ILongBuffer> one;
                ILongBuffer* asLongs = ILongBuffer::Probe(cur.Get());
                ec = op.Equals("dp") ? asLongs->Duplicate(one)
                        : op.Equals("sl") ? asLongs->Slice(one)
                        : asLongs->AsReadOnlyBuffer(one);
                next = IBuffer::Probe(one.Get());
            }
            if (FAILED(ec) || (nullptr == next.Get())) {
                refused(FAILED(ec) ? ec : como::core::E_NULL_POINTER_EXCEPTION);
            }
            else {
                made = cur;
                cur = next;
                answer(String("-"));
            }
        }
        else if (op.Equals("b0")) {
            if (nullptr == made.Get()) {
                answer(String("!NullPointerException"));
            }
            else {
                cur = made;
                answer(String("-"));
            }
        }
        else {
            answer(String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfATypedBuffer {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfATypedBuffer JAVA_ANSWERED_OF_A_TYPED_BUFFER[] = {
    { "ai:3;cap;pos;lim;rem;hr", "-|3|0|3|3|true" },
    { "ai:3;pv:5;pv:6;fl;pos;lim;rem;gv;gv;gv", "-|-|-|-|0|2|2|5|6|!BufferUnderflowException" },
    { "ai:3;pv:1;pv:2;pv:3;pv:4", "-|-|-|-|!BufferOverflowException" },
    { "ai:3;pos:1;gt:0;gt:1;pos;gv", "-|-|0|0|1|0" },
    { "ai:3;pv:7;pv:8;st:0,9;gt:0;pos;gv", "-|-|-|-|9|2|0" },
    { "ai:4;mk;pos:2;rs;pos", "-|-|-|-|0" },
    { "ai:4;rs", "-|!InvalidMarkException" },
    { "ai:2;lim:1;pv:1;pv:2", "-|-|-|!BufferOverflowException" },
    { "ai:2;fl;gv", "-|-|!BufferUnderflowException" },
    { "ai:4;pv:1;pv:2;fl;gv;cp;pos;lim;rem", "-|-|-|-|1|-|1|4|3" },
    { "ai:4;pv:1;dp;pos;lim;pv:2;b0;fl;gv;gv", "-|-|-|1|4|-|-|-|1|!BufferUnderflowException" },
    { "ai:4;pv:1;pv:2;fl;ro;gv;pv:9", "-|-|-|-|-|1|!ReadOnlyBufferException" },
    { "ai:4;pv:1;pv:2;fl;sl;cap;lim;gv;b0;pos", "-|-|-|-|-|2|2|1|-|0" },
    { "ai:4;pos:5", "-|!IllegalArgumentException" },
    { "ai:4;lim:5", "-|!IllegalArgumentException" },
    { "ai:4;lim:-1", "-|!IllegalArgumentException" },
    { "al:3;pv:4294967296;fl;gv;cap;lim", "-|-|-|4294967296|3|1" },
    { "as:3;pv:1;fl;gv;cap", "-|-|-|1|3" },
    { "ac:3;pv:65;fl;gv;cap", "-|-|-|65|3" },
    { "ai:0;cap;lim;rem;hr;fl;pos", "-|0|0|0|false|-|0" },
    { "ai:3;pv:1;pv:2;pv:3;rw;pos;pv:9;fl;gv", "-|-|-|-|-|0|-|-|9" },
    { "ai:4;cl;pos;lim;rem", "-|-|0|4|4" },
    { "ai:6;pos:1;lim:5;pos;lim;rem;dp;pos;lim;b0;pos", "-|-|-|1|5|4|-|1|5|-|1" },
    { "ai:6;pos:2;sl;pos;cap;lim;pv:3;b0;pos;gt:2", "-|-|-|0|4|4|-|-|2|3" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_TYPED_BUFFER \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TYPED_BUFFER) / \
               sizeof(JAVA_ANSWERED_OF_A_TYPED_BUFFER[0])))

TEST(TypedBuffers, WhatJavaAnswersToEachOfTheseRunsOverATypedBuffer)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_TYPED_BUFFER;  i++) {
        String got = AskOfATypedBuffer(JAVA_ANSWERED_OF_A_TYPED_BUFFER[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_TYPED_BUFFER[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_TYPED_BUFFER[i].spec;
    }
}

/**
 * A caller that has nothing but the metadata makes a char buffer of its own:
 * the same two factories of java.nio.CharBuffer, reached through the coclass
 * rather than through the C++ facade.
 *
 * The answers are those of JDK 17: allocate(4) gives a buffer of four places
 * with nothing in it; wrap("abc") spans three places; wrap("abc", 1, 3) spans
 * the same three but is read from the second; and wrap(char[]{x,y,z}, 1, 2)
 * spans the whole array, read from its second place to the third (the limit is
 * the offset and the length together, which is java's answer as well).
 */
TEST(TypedBuffers, WhatTheMetadataMakesOfACharBuffer)
{
    AutoPtr<ICharBufferFactory> maker;
    ASSERT_EQ(NOERROR, CCharBufferFactory::New(IID_ICharBufferFactory,
                                               (IInterface**)&maker));
    ASSERT_TRUE(maker != nullptr) << "a caller cannot make a char buffer";

    // A buffer of four places.
    AutoPtr<ICharBuffer> buffer;
    ASSERT_EQ(NOERROR, maker->Allocate(4, buffer));
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(4, CapacityOf(asBuffer));
    EXPECT_EQ(4, LimitOf(asBuffer));
    EXPECT_EQ(0, PositionOf(asBuffer));

    // A buffer over the whole of a text.
    AutoPtr<ICharSequence> text = ICharSequence::Probe(CoreUtils::Box(String("abc")));
    ASSERT_TRUE(text != nullptr);
    buffer = nullptr;
    ASSERT_EQ(NOERROR, maker->Wrap(text, buffer));
    ASSERT_TRUE(buffer != nullptr);
    asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(3, CapacityOf(asBuffer));
    EXPECT_EQ(3, LimitOf(asBuffer));
    Char c = 0;
    ASSERT_EQ(NOERROR, buffer->Get(0, c));
    EXPECT_EQ(U'a', c);
    ASSERT_EQ(NOERROR, buffer->Get(2, c));
    EXPECT_EQ(U'c', c);

    // A buffer over a part of it: the buffer still spans the whole text, and
    // only the window it is read through is the part - java's answer as well.
    buffer = nullptr;
    ASSERT_EQ(NOERROR, maker->Wrap(text, 1, 3, buffer));
    ASSERT_TRUE(buffer != nullptr);
    asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(3, CapacityOf(asBuffer));
    EXPECT_EQ(1, PositionOf(asBuffer));
    EXPECT_EQ(3, LimitOf(asBuffer));
    ASSERT_EQ(NOERROR, buffer->Get(1, c));
    EXPECT_EQ(U'b', c);
    ASSERT_EQ(NOERROR, buffer->Get(2, c));
    EXPECT_EQ(U'c', c);

    // A buffer over a part of an array, which is the array itself.
    Array<Char> array(3);
    array[0] = U'x';
    array[1] = U'y';
    array[2] = U'z';
    buffer = nullptr;
    ASSERT_EQ(NOERROR, maker->Wrap(array, 1, 2, buffer));
    ASSERT_TRUE(buffer != nullptr);
    asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(3, CapacityOf(asBuffer));
    EXPECT_EQ(1, PositionOf(asBuffer));
    EXPECT_EQ(3, LimitOf(asBuffer));
    ASSERT_EQ(NOERROR, buffer->Get(1, c));
    EXPECT_EQ(U'y', c);
    ASSERT_EQ(NOERROR, buffer->Put(2, U'Z'));
    EXPECT_EQ(U'Z', array[2]) << "the buffer is not over the array it was given";
}

/**
 * A caller that has nothing but the metadata makes a byte buffer of its own:
 * the two factories of java.nio.ByteBuffer and the two ways of wrapping an
 * array, reached through the coclass rather than through the C++ facade.
 *
 * The answers are those of JDK 17: allocate(4) is a buffer of four places in
 * the memory giver's own heap; allocateDirect(4) is the same width outside it;
 * wrap(byte[]{1,2,3,4,5}, 1, 2) spans the array and is read from its second
 * place to the third, and what is written in it is written in the array.
 */
TEST(TypedBuffers, WhatTheMetadataMakesOfAByteBuffer)
{
    AutoPtr<IByteBufferFactory> maker;
    ASSERT_EQ(NOERROR, CByteBufferFactory::New(IID_IByteBufferFactory,
                                               (IInterface**)&maker));
    ASSERT_TRUE(maker != nullptr) << "a caller cannot make a byte buffer";

    // Four places, kept where the memory giver hands out memory.
    AutoPtr<IByteBuffer> buffer;
    ASSERT_EQ(NOERROR, maker->Allocate(4, buffer));
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(4, CapacityOf(asBuffer));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(4, LimitOf(asBuffer));
    Boolean direct = true;
    ASSERT_EQ(NOERROR, asBuffer->IsDirect(direct));
    EXPECT_FALSE(direct);

    // Four places kept outside it.
    buffer = nullptr;
    ASSERT_EQ(NOERROR, maker->AllocateDirect(4, buffer));
    ASSERT_TRUE(buffer != nullptr);
    asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(4, CapacityOf(asBuffer));
    EXPECT_EQ(4, LimitOf(asBuffer));
    direct = false;
    ASSERT_EQ(NOERROR, asBuffer->IsDirect(direct));
    EXPECT_TRUE(direct) << "a buffer asked for outside the heap is not there";

    // A buffer over a part of an array: the whole array is spanned, and the
    // window it is read through is the part.
    Array<Byte> five(5);
    five[0] = 1;
    five[1] = 2;
    five[2] = 3;
    five[3] = 4;
    five[4] = 5;
    buffer = nullptr;
    ASSERT_EQ(NOERROR, maker->Wrap(five, 1, 2, buffer));
    ASSERT_TRUE(buffer != nullptr);
    asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(5, CapacityOf(asBuffer));
    EXPECT_EQ(1, PositionOf(asBuffer));
    EXPECT_EQ(3, LimitOf(asBuffer));
    Byte read = 0;
    ASSERT_EQ(NOERROR, buffer->Get(1, read));
    EXPECT_EQ(2, read);
    ASSERT_EQ(NOERROR, buffer->Get(2, read));
    EXPECT_EQ(3, read);
    ASSERT_EQ(NOERROR, buffer->Put(2, 9));
    EXPECT_EQ(9, five[2]) << "the buffer is not over the array it was given";

    // A buffer over the whole of an array.
    Array<Byte> three(3);
    three[0] = 7;
    three[1] = 8;
    three[2] = 9;
    buffer = nullptr;
    ASSERT_EQ(NOERROR, maker->Wrap(three, buffer));
    ASSERT_TRUE(buffer != nullptr);
    asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(3, CapacityOf(asBuffer));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(3, LimitOf(asBuffer));
    ASSERT_EQ(NOERROR, buffer->Get(2, read));
    EXPECT_EQ(9, read);
}

//---- B211: what java answers of a bad wrap window --------------------------
//
// java's ByteBuffer.wrap(array, offset, length) refuses a window that is not
// inside the array with IndexOutOfBoundsException; a window that ends exactly
// at the end is fine and keeps position at the offset. Buffer's constructor
// asked limit() and position() to do that refusing, but their answers were
// dropped here, so a bad window came back as a silently broken buffer. The
// Java answers below were taken from a JVM probe of the same asks.

TEST(TypedBuffersTest, WhatJavaAnswersOfABadWrapWindow)
{
    Array<Byte> bytes(4);

    // The window that ends at the end is a legal one: java answers
    // pos=4 lim=4 cap=4.
    AutoPtr<IByteBuffer> legal;
    ASSERT_EQ(NOERROR, ByteBuffer::Wrap(bytes, 4, 0, (IByteBuffer**)&legal));
    ASSERT_TRUE(nullptr != legal.Get());
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(legal.Get());
    ASSERT_TRUE(nullptr != asBuffer.Get());
    Integer pos = -1;
    Integer lim = -1;
    Integer cap = -1;
    ASSERT_EQ(NOERROR, asBuffer->GetPosition(pos));
    ASSERT_EQ(NOERROR, asBuffer->GetLimit(lim));
    ASSERT_EQ(NOERROR, asBuffer->GetCapacity(cap));
    EXPECT_EQ(4, pos);
    EXPECT_EQ(4, lim);
    EXPECT_EQ(4, cap);

    // Windows java refuses: past the end, a negative offset, a length that
    // runs past the end, and an offset whose sum with the length overflows
    // an Integer. Each of them answers !IndexOutOfBoundsException there.
    const Integer badOffsets[] = { 5, -1, 0, 0x7fffffff };
    const Integer badLengths[] = { 3,  2, 5, 1 };
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IByteBuffer> made;
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                ByteBuffer::Wrap(bytes, badOffsets[i], badLengths[i],
                        (IByteBuffer**)&made))
                << "off=" << badOffsets[i] << " len=" << badLengths[i];
    }
}

//---- B212: the same bad window, in every kind of typed buffer ---------------
//
// java's wrap(array, offset, length) answers IndexOutOfBoundsException for a
// bad window in all six kinds, and the window that ends at the end is legal
// with position left at the offset (JVM probe TypedWrapProbe.java). The
// public constructor fix of B211 made the refusal travel, but each kind's
// Wrap still answers IllegalArgumentException instead, and each Heap*Buffer
// still works out off + len in an Integer, which can overflow.

template<typename K>
static void BadWrapWindowIsRefusedBody(
    /* [in] */ const K& kind)
{
    using Ifc = typename K::Ifc;
    using Elem = typename K::Elem;

    Array<Elem> backing(4);

    // The window that ends at the end is a legal one in every kind.
    AutoPtr<Ifc> legal;
    ASSERT_EQ(NOERROR, kind.WrapPart(backing, 4, 0, &legal))
            << kind.Name();
    ASSERT_NE(nullptr, legal.Get()) << kind.Name();
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(legal.Get());
    ASSERT_NE(nullptr, asBuffer.Get()) << kind.Name();
    Integer pos = -1;
    Integer lim = -1;
    Integer cap = -1;
    ASSERT_EQ(NOERROR, asBuffer->GetPosition(pos));
    ASSERT_EQ(NOERROR, asBuffer->GetLimit(lim));
    ASSERT_EQ(NOERROR, asBuffer->GetCapacity(cap));
    EXPECT_EQ(4, pos) << kind.Name();
    EXPECT_EQ(4, lim) << kind.Name();
    EXPECT_EQ(4, cap) << kind.Name();

    const Integer badOffsets[] = { 5, -1, 0, 0x7fffffff };
    const Integer badLengths[] = { 3,  2, 5, 1 };
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<Ifc> made;
        ECode ec = kind.WrapPart(backing, badOffsets[i], badLengths[i], &made);
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec)
                << kind.Name() << " off=" << badOffsets[i]
                << " len=" << badLengths[i];
    }
}

TEST(TypedBuffers, WhatJavaAnswersOfABadWrapWindowInEveryKind)
{
    RUN_EACH_KIND(BadWrapWindowIsRefusedBody);
}
