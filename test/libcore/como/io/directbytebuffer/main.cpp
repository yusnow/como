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

#include "como.core.IArrayHolder.h"
#include "como.io.CDirectByteBuffer.h"
#include "como.io.CByteBufferFactory.h"
#include "como.io.IByteBufferFactory.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IByteOrder.h"
#include "como.io.channels.IDirectBuffer.h"
#include <comosp.h>
#include <gtest/gtest.h>

#include <stdlib.h>
#include <string.h>

using namespace como;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::io::CDirectByteBuffer;
using como::io::E_BUFFER_OVERFLOW_EXCEPTION;
using como::io::E_BUFFER_UNDERFLOW_EXCEPTION;
using como::io::E_INVALID_MARK_EXCEPTION;
using como::io::E_READ_ONLY_BUFFER_EXCEPTION;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::CByteBufferFactory;
using como::io::IByteBufferFactory;
using como::io::IID_IByteBufferFactory;
using como::io::IByteOrder;
using como::io::IID_IByteBuffer;
using como::io::channels::IDirectBuffer;

/**
 * The memory the buffer is made over: the buffer copies nothing and frees
 * nothing, so the block has to outlive it and is given back here.
 */
class MemoryBlock
{
public:
    explicit MemoryBlock(
        Integer size)
        : mMemory(::malloc(size < 1 ? 1 : size))
        , mSize(size)
    {
        if (mMemory != nullptr) {
            ::memset(mMemory, 0, size < 1 ? 1 : size);
        }
    }

    ~MemoryBlock()
    {
        ::free(mMemory);
    }

    HANDLE Address() const
    {
        return reinterpret_cast<HANDLE>(mMemory);
    }

    Boolean IsNull() const
    {
        return mMemory == nullptr;
    }

    Byte At(
        Integer index) const
    {
        return ((Byte*)mMemory)[index];
    }

    void Set(
        Integer index,
        Byte b)
    {
        ((Byte*)mMemory)[index] = b;
    }

    Integer GetSize() const
    {
        return mSize;
    }

private:
    void* mMemory;
    Integer mSize;
};

static AutoPtr<IByteBuffer> MakeBuffer(
    MemoryBlock& block, Boolean readOnly = false)
{
    AutoPtr<IByteBuffer> buffer;
    if (FAILED(CDirectByteBuffer::New(
            block.GetSize(), block.Address(), nullptr, readOnly,
            IID_IByteBuffer, (IInterface**)&buffer))) {
        return nullptr;
    }
    return buffer;
}

static AutoPtr<IBuffer> AsBuffer(
    IByteBuffer* buffer)
{
    return IBuffer::Probe(buffer);
}

static Integer CapacityOf(IBuffer* buffer)
{
    Integer capacity = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetCapacity(capacity)));
    return capacity;
}

static Integer PositionOf(IBuffer* buffer)
{
    Integer position = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetPosition(position)));
    return position;
}

static Integer LimitOf(IBuffer* buffer)
{
    Integer limit = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetLimit(limit)));
    return limit;
}

static Integer RemainingOf(IBuffer* buffer)
{
    Integer remaining = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->Remaining(remaining)));
    return remaining;
}

TEST(DirectByteBufferTest, AFreshBufferStartsAtZeroWithTheLimitAtTheCapacity)
{
    MemoryBlock block(16);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    EXPECT_EQ(16, CapacityOf(asBuffer));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(16, LimitOf(asBuffer));
    EXPECT_EQ(16, RemainingOf(asBuffer));

    Boolean direct = false;
    ASSERT_TRUE(SUCCEEDED(asBuffer->IsDirect(direct)));
    EXPECT_TRUE(direct);

    Boolean readOnly = false;
    ASSERT_TRUE(SUCCEEDED(asBuffer->IsReadOnly(readOnly)));
    EXPECT_FALSE(readOnly);

    Boolean hasArray = true;
    ASSERT_TRUE(SUCCEEDED(buffer->HasArray(hasArray)));
    EXPECT_FALSE(hasArray);

    Boolean hasRemaining = false;
    ASSERT_TRUE(SUCCEEDED(asBuffer->HasRemaining(hasRemaining)));
    EXPECT_TRUE(hasRemaining);
}

TEST(DirectByteBufferTest, TheBufferAddressesTheMemoryItWasGiven)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);

    IDirectBuffer* direct = IDirectBuffer::Probe(buffer);
    ASSERT_TRUE(direct != nullptr);

    HANDLE address = 0;
    ASSERT_TRUE(SUCCEEDED(direct->GetAddress(address)));
    EXPECT_EQ(block.Address(), address);

    // A byte written through the buffer lands in the memory of the caller.
    ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)0xAB)));
    EXPECT_EQ(0xAB, (Integer)(block.At(0) & 0xff));
}

TEST(DirectByteBufferTest, PutAndGetRoundTrip)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    const Integer values[] = { 0x00, 0x41, 0x7F, 0x80, 0xFE, 0xFF };
    const Integer length = (Integer)(sizeof(values) / sizeof(values[0]));
    for (Integer i = 0;  i < length;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)values[i])));
    }
    EXPECT_EQ(length, PositionOf(asBuffer));

    ASSERT_TRUE(SUCCEEDED(asBuffer->Flip()));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(length, LimitOf(asBuffer));

    for (Integer i = 0;  i < length;  i++) {
        Byte b = 0;
        ASSERT_TRUE(SUCCEEDED(buffer->Get(b)));
        EXPECT_EQ(values[i], (Integer)(b & 0xff)) << "byte at index " << i;
    }
}

TEST(DirectByteBufferTest, TheAbsoluteAccessorsLeaveThePositionAlone)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffer->Put(i, (Byte)(0x10 + i))));
    }
    EXPECT_EQ(0, PositionOf(asBuffer));

    for (Integer i = 0;  i < 4;  i++) {
        Byte b = 0;
        ASSERT_TRUE(SUCCEEDED(buffer->Get(i, b)));
        EXPECT_EQ(0x10 + i, (Integer)(b & 0xff)) << "byte at index " << i;
    }
    EXPECT_EQ(0, PositionOf(asBuffer));
}

TEST(DirectByteBufferTest, ReadingAndWritingStopAtTheLimit)
{
    MemoryBlock block(4);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)i)));
    }

    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put((Byte)0xFF));

    ASSERT_TRUE(SUCCEEDED(asBuffer->Flip()));
    Byte b = 0;
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffer->Get(b)));
    }
    EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->Get(b));
}

TEST(DirectByteBufferTest, AnIndexOutsideTheBufferIsRefused)
{
    MemoryBlock block(4);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    Byte b = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(-1, b));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Get(4, b));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Put(-1, (Byte)0x41));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, buffer->Put(4, (Byte)0x41));
    EXPECT_EQ(0, PositionOf(asBuffer));
}

TEST(DirectByteBufferTest, AReadOnlyBufferRefusesEveryWrite)
{
    MemoryBlock block(4);
    ASSERT_FALSE(block.IsNull());
    // The memory is filled by the caller, which is how a read only buffer
    // over a mapping gets its content.
    for (Integer i = 0;  i < 4;  i++) {
        block.Set(i, (Byte)(0x30 + i));
    }

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block, true);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    Boolean readOnly = false;
    ASSERT_TRUE(SUCCEEDED(asBuffer->IsReadOnly(readOnly)));
    EXPECT_TRUE(readOnly);

    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, buffer->Put((Byte)0x41));
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, buffer->Put(0, (Byte)0x41));

    Byte b = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->Get(b)));
    EXPECT_EQ(0x30, (Integer)(b & 0xff));

    // The read only view of a read only buffer refuses writes as well.
    AutoPtr<IByteBuffer> view;
    ASSERT_TRUE(SUCCEEDED(buffer->AsReadOnlyBuffer(view)));
    ASSERT_TRUE(view != nullptr);
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, view->Put((Byte)0x41));
    // The view starts where the buffer stands, which is behind the byte the
    // relative Get above handed out.
    Byte first = 0;
    ASSERT_TRUE(SUCCEEDED(view->Get(first)));
    EXPECT_EQ(0x31, (Integer)(first & 0xff));
}

TEST(DirectByteBufferTest, AnInaccessibleBufferAnswersWithAnError)
{
    MemoryBlock block(4);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    Boolean accessible = false;
    ASSERT_TRUE(SUCCEEDED(buffer->IsAccessible(accessible)));
    EXPECT_TRUE(accessible);

    ASSERT_TRUE(SUCCEEDED(buffer->SetAccessible(false)));
    ASSERT_TRUE(SUCCEEDED(buffer->IsAccessible(accessible)));
    EXPECT_FALSE(accessible);

    Byte b = 0;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, buffer->Get(b));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, buffer->Put((Byte)0x41));

    ASSERT_TRUE(SUCCEEDED(buffer->SetAccessible(true)));
    ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)0x41)));
    ASSERT_TRUE(SUCCEEDED(asBuffer->Flip()));
    ASSERT_TRUE(SUCCEEDED(buffer->Get(b)));
    EXPECT_EQ(0x41, (Integer)(b & 0xff));
}

TEST(DirectByteBufferTest, ADuplicateSharesTheMemoryButNotThePosition)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)0x11)));
    ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)0x22)));

    AutoPtr<IByteBuffer> duplicate;
    ASSERT_TRUE(SUCCEEDED(buffer->Duplicate(duplicate)));
    ASSERT_TRUE(duplicate != nullptr);
    AutoPtr<IBuffer> duplicateAsBuffer = AsBuffer(duplicate);
    ASSERT_TRUE(duplicateAsBuffer != nullptr);

    // A duplicate starts where the buffer it was made from stands.
    EXPECT_EQ(2, PositionOf(duplicateAsBuffer));
    EXPECT_EQ(8, CapacityOf(duplicateAsBuffer));

    // A write through one is seen through the other.
    ASSERT_TRUE(SUCCEEDED(duplicate->Put(2, (Byte)0x33)));
    Byte b = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->Get(2, b)));
    EXPECT_EQ(0x33, (Integer)(b & 0xff));

    // The positions move on their own, though: the duplicate starts at zero.
    ASSERT_TRUE(SUCCEEDED(duplicateAsBuffer->SetPosition(0)));
    ASSERT_TRUE(SUCCEEDED(duplicate->Get(b)));
    EXPECT_EQ(0x11, (Integer)(b & 0xff));
    EXPECT_EQ(2, PositionOf(asBuffer));
}

TEST(DirectByteBufferTest, ASliceStartsWhereThePositionIs)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    for (Integer i = 0;  i < 6;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)(0x40 + i))));
    }

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(2)));
    AutoPtr<IByteBuffer> slice;
    ASSERT_TRUE(SUCCEEDED(buffer->Slice(slice)));
    ASSERT_TRUE(slice != nullptr);
    AutoPtr<IBuffer> sliceAsBuffer = AsBuffer(slice);
    ASSERT_TRUE(sliceAsBuffer != nullptr);

    // The slice covers what is left between the position and the limit, and
    // the limit is still the capacity here.
    EXPECT_EQ(6, CapacityOf(sliceAsBuffer));
    EXPECT_EQ(0, PositionOf(sliceAsBuffer));
    EXPECT_EQ(6, LimitOf(sliceAsBuffer));

    const Integer expected[] = { 0x42, 0x43, 0x44, 0x45, 0x00, 0x00 };
    for (Integer i = 0;  i < 6;  i++) {
        Byte b = 0;
        ASSERT_TRUE(SUCCEEDED(slice->Get(b)));
        EXPECT_EQ(expected[i], (Integer)(b & 0xff)) << "byte at index " << i;
    }
}

TEST(DirectByteBufferTest, MultiByteValuesFollowTheOrderOfTheBuffer)
{
    MemoryBlock block(16);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    AutoPtr<IByteOrder> order;
    ASSERT_TRUE(SUCCEEDED(buffer->GetOrder(order)));
    ASSERT_TRUE(order != nullptr);

    // A new buffer is big endian, so the most significant byte comes first.
    ASSERT_TRUE(SUCCEEDED(buffer->PutInteger(0x01020304)));
    EXPECT_EQ(0x01, (Integer)(block.At(0) & 0xff));
    EXPECT_EQ(0x02, (Integer)(block.At(1) & 0xff));
    EXPECT_EQ(0x03, (Integer)(block.At(2) & 0xff));
    EXPECT_EQ(0x04, (Integer)(block.At(3) & 0xff));

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->GetInteger(value)));
    EXPECT_EQ(0x01020304, value);

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    ASSERT_TRUE(SUCCEEDED(buffer->PutShort((Short)0x0102)));
    EXPECT_EQ(0x01, (Integer)(block.At(0) & 0xff));
    EXPECT_EQ(0x02, (Integer)(block.At(1) & 0xff));

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    Short s = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->GetShort(s)));
    EXPECT_EQ(0x0102, (Integer)s);

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    ASSERT_TRUE(SUCCEEDED(buffer->PutChar((Char)0x0102)));
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    Char c = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->GetChar(c)));
    EXPECT_EQ(0x0102, (Integer)c);

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    ASSERT_TRUE(SUCCEEDED(buffer->PutLong(0x0102030405060708LL)));
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    Long l = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->GetLong(l)));
    EXPECT_EQ(0x0102030405060708LL, l);

    // The order the buffer answers is the one its multi-byte accessors use,
    // so handing it back changes nothing about them.
    ASSERT_TRUE(SUCCEEDED(buffer->SetOrder(order)));
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(0)));
    ASSERT_TRUE(SUCCEEDED(buffer->PutInteger(0x01020304)));
    EXPECT_EQ(0x01, (Integer)(block.At(0) & 0xff));
    EXPECT_EQ(0x04, (Integer)(block.At(3) & 0xff));
}

TEST(DirectByteBufferTest, TheTypedAccessorsStopAtTheLimit)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    ASSERT_TRUE(SUCCEEDED(asBuffer->SetLimit(3)));
    Integer value = 0;
    EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->GetInteger(value));
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->PutInteger(1));
}

TEST(DirectByteBufferTest, MarkResetRewindAndClear)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    // Reset without a mark is refused.
    EXPECT_EQ(E_INVALID_MARK_EXCEPTION, asBuffer->Reset());

    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffer->Put((Byte)(0x50 + i))));
    }
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(1)));
    ASSERT_TRUE(SUCCEEDED(asBuffer->Mark()));
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(3)));

    ASSERT_TRUE(SUCCEEDED(asBuffer->Reset()));
    EXPECT_EQ(1, PositionOf(asBuffer));

    ASSERT_TRUE(SUCCEEDED(asBuffer->Rewind()));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(8, LimitOf(asBuffer));

    // A limit below the position takes the position down with it.
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(4)));
    ASSERT_TRUE(SUCCEEDED(asBuffer->SetLimit(2)));
    EXPECT_EQ(2, PositionOf(asBuffer));

    ASSERT_TRUE(SUCCEEDED(asBuffer->Clear()));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(8, LimitOf(asBuffer));
}

TEST(DirectByteBufferTest, ThePositionAndTheLimitAreChecked)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, asBuffer->SetPosition(-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, asBuffer->SetPosition(9));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, asBuffer->SetLimit(-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, asBuffer->SetLimit(9));
    EXPECT_EQ(0, PositionOf(asBuffer));
    EXPECT_EQ(8, LimitOf(asBuffer));
}

TEST(DirectByteBufferTest, ThereIsNoArrayToGiveAway)
{
    MemoryBlock block(8);
    ASSERT_FALSE(block.IsNull());

    AutoPtr<IByteBuffer> buffer = MakeBuffer(block);
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
    ASSERT_TRUE(asBuffer != nullptr);

    AutoPtr<como::core::IArrayHolder> holder;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, asBuffer->GetArray(holder));

    Integer offset = -1;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, asBuffer->GetArrayOffset(offset));
}


TEST(DirectByteBufferTest, NothingHandedOverInsteadOfABufferIsRefusedAndNotCopied)
{
    MemoryBlock here(16);
    ASSERT_FALSE(here.IsNull());
    AutoPtr<IByteBuffer> buffer = MakeBuffer(here);
    ASSERT_NE(nullptr, buffer.Get());

    /**
     * What is copied in is asked how much of it is left and where it begins,
     * and both are asked of the object itself: there is no way of saying
     * "nothing was left in it" other than not asking. Refused instead, before
     * it is asked anything, with what this buffer held left as it was.
     */
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffer->Put((IByteBuffer*)nullptr));

    EXPECT_EQ(0, PositionOf(AsBuffer(buffer)));

    /**
     * A buffer that is handed over is copied from as before: the refusal is
     * not a refusal of this call, only of a call with nothing in it.
     */
    MemoryBlock there(4);
    ASSERT_FALSE(there.IsNull());
    AutoPtr<IByteBuffer> other = MakeBuffer(there);
    ASSERT_NE(nullptr, other.Get());
    EXPECT_TRUE(SUCCEEDED(other->Put(7)));
    EXPECT_TRUE(SUCCEEDED(AsBuffer(other)->Flip()));
    EXPECT_TRUE(SUCCEEDED(buffer->Put(other)));
    EXPECT_EQ(1, PositionOf(AsBuffer(buffer)));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of asks over one direct byte buffer: the room it
// has, then the putting, getting, marking and moving of the four numbers that
// say where a buffer stands, in the order the row says.
//
// The four numbers are asked together, as "position/limit/capacity/remaining",
// because they only mean anything together: a flip moves two of them, a
// compact moves two others and copies what was left unread to the front.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfABufferRun {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep120(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return (Integer)strtol(text.string(), nullptr, radix);
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal120(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_INVALID_MARK_EXCEPTION) {
        return String("!InvalidMarkException");
    }
    if (ec == como::io::E_BUFFER_UNDERFLOW_EXCEPTION) {
        return String("!BufferUnderflowException");
    }
    if (ec == como::io::E_BUFFER_OVERFLOW_EXCEPTION) {
        return String("!BufferOverflowException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** Where the buffer stands, written the way java writes it. */
static String WhereItStands120(
    /* [in] */ IBuffer* face)
{
    Integer position = 0;
    Integer limit = 0;
    Integer capacity = 0;
    Integer remaining = 0;
    if (FAILED(face->GetPosition(position)) || FAILED(face->GetLimit(limit))
            || FAILED(face->GetCapacity(capacity))) {
        return String("!NoSuchElementException");
    }
    remaining = limit - position;
    return String::Format("%d/%d/%d/%d", position, limit, capacity, remaining);
}

/** One step of the run. */
static String StepOfABufferRun120(
    /* [in] */ IByteBuffer* buffer,
    /* [in] */ IBuffer* face,
    /* [in] */ const String& step)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    ECode ec = NOERROR;
    Byte value = 0;
    Integer number = 0;

    if (op.Equals("p")) {
        ec = buffer->Put((Byte)NumberInTheStep120(rest, 16));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("g")) {
        ec = buffer->Get(value);
        return SUCCEEDED(ec) ? String::Format("%d", (Integer)(value & 0xff))
                : NameOfTheRefusal120(ec);
    }
    if (op.Equals("P")) {
        ec = face->SetPosition(NumberInTheStep120(rest, 10));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("L")) {
        ec = face->SetLimit(NumberInTheStep120(rest, 10));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("f")) {
        ec = face->Flip();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("rw")) {
        ec = face->Rewind();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("cl")) {
        ec = face->Clear();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("cm")) {
        ec = buffer->Compact();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("m")) {
        ec = face->Mark();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("r")) {
        ec = face->Reset();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("I")) {
        ec = buffer->PutInteger(NumberInTheStep120(rest, 10));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal120(ec);
    }
    if (op.Equals("i")) {
        ec = buffer->GetInteger(number);
        return SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal120(ec);
    }
    if (op.Equals("h")) {
        Integer capacity = 0;
        face->GetCapacity(capacity);
        String said = String("");
        for (Integer i = 0;  i < capacity;  i++) {
            Byte one = 0;
            ECode read = buffer->Get(i, one);
            if (FAILED(read)) {
                return NameOfTheRefusal120(read);
            }
            said += String::Format("%02x", (unsigned int)(one & 0xff));
        }
        return said;
    }
    if (op.Equals("s")) {
        return WhereItStands120(face);
    }

    return String("!RuntimeException");
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfABufferRun120(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    Integer bar = all.IndexOf("|");
    Integer room = NumberInTheStep120(all.Substring(0, bar), 10);
    String steps = all.Substring(bar + 1, all.GetLength());

    // the memory the buffer is made over; it is given back at the end
    void* memory = ::malloc(room < 1 ? 1 : room);
    if (memory == nullptr) {
        return String("!NoSuchElementException");
    }
    ::memset(memory, 0, room < 1 ? 1 : room);

    AutoPtr<IByteBuffer> buffer;
    ECode ec = CDirectByteBuffer::New(room, (HANDLE)(uintptr_t)memory, nullptr, false,
            IID_IByteBuffer, (IInterface**)&buffer);
    if (FAILED(ec)) {
        ::free(memory);
        return NameOfTheRefusal120(ec);
    }
    out += String("-");
    AutoPtr<IBuffer> face = IBuffer::Probe(buffer.Get());
    AutoPtr<IByteBuffer> reached = buffer;

    Boolean firstAnswer = false;
    Integer from = 0;
    while (from <= steps.GetLength()) {
        Integer semi = steps.IndexOf(";", from);
        if (semi < 0) {
            semi = steps.GetLength();
        }
        String step = steps.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String answer = StepOfABufferRun120(reached.Get(), face.Get(), step);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }

    ::free(memory);
    return out;
}

static const AnsweredOfABufferRun JAVA_ANSWERED_OF_A_BUFFER_RUN[] = {
    { "8|s;g", "-|0/8/8/8|0" },
    { "8|p:61;p:62;s;g;g;g", "-|-|-|2/8/8/6|0|0|0" },
    { "8|p:61;p:62;f;s;g;g", "-|-|-|-|0/2/8/2|97|98" },
    { "8|p:61;p:62;rw;s;g", "-|-|-|-|0/8/8/8|97" },
    { "8|p:61;p:62;cl;s", "-|-|-|-|0/8/8/8" },
    { "8|p:61;p:62;p:63;f;g;cm;s", "-|-|-|-|-|97|-|2/8/8/6" },
    { "8|p:61;p:62;P:1;s", "-|-|-|-|1/8/8/7" },
    { "8|P:4;s;L:2;s", "-|-|4/8/8/4|-|2/2/8/0" },
    { "8|L:0;p:61", "-|-|!BufferOverflowException" },
    { "8|P:9", "-|!IllegalArgumentException" },
    { "8|L:9", "-|!IllegalArgumentException" },
    { "8|P:-1", "-|!IllegalArgumentException" },
    { "8|m;p:61;p:62;r;s;g", "-|-|-|-|-|0/8/8/8|97" },
    { "8|p:61;f;r", "-|-|-|!InvalidMarkException" },
    { "16|I:16909060;s;f;i", "-|-|4/16/16/12|-|16909060" },
    { "16|I:16909060;f;i;i", "-|-|-|16909060|!BufferUnderflowException" },
    { "16|p:61;p:62;p:63;p:64;f;i", "-|-|-|-|-|-|1633837924" },
    { "8|p:61;p:62;p:63;p:64;p:65;p:66;p:67;p:68;p:69", "-|-|-|-|-|-|-|-|-|!BufferOverflowException" },
    { "8|s;h;s;f;h", "-|0/8/8/8|0000000000000000|0/8/8/8|-|!IndexOutOfBoundsException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_BUFFER_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_BUFFER_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_BUFFER_RUN[0])))

TEST(DirectByteBufferTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_BUFFER_RUN;  i++) {
        const AnsweredOfABufferRun& row = JAVA_ANSWERED_OF_A_BUFFER_RUN[i];
        String got = AskOfABufferRun120(row.spec);
        EXPECT_STREQ(row.answers, got.string()) << "the run: " << row.spec;
    }
}


/**
 * A capacity an Integer can name but no array can hold is refused as running
 * out of memory, which is what java answers of ByteBuffer.allocateDirect with
 * such a capacity. What makes this one worth asking is the arithmetic: the
 * seven byte slack a direct buffer keeps for the alignment was added to the
 * capacity in 32 bits, so a capacity near the top of an Integer wrapped into a
 * small negative number - undefined behaviour, and on a compiler that takes
 * the wrap to be impossible, room for the whole capacity out of a much smaller
 * array (B315).
 */
TEST(DirectByteBufferTest, ACapacityTooLargeToHoldIsOutOfMemory)
{
    AutoPtr<IByteBufferFactory> maker;
    ASSERT_EQ(NOERROR, CByteBufferFactory::New(IID_IByteBufferFactory,
                                               (IInterface**)&maker));
    ASSERT_TRUE(maker != nullptr);

    AutoPtr<IByteBuffer> buffer;
    EXPECT_EQ(E_OUT_OF_MEMORY_ERROR, maker->AllocateDirect(0x7FFFFFFF, buffer));
    EXPECT_TRUE(buffer == nullptr) << "no buffer is built over nothing";

    // What fits is still made: the refusal is about the size, not about the
    // way the memory reference is built.
    ASSERT_EQ(NOERROR, maker->AllocateDirect(4, buffer));
    ASSERT_TRUE(buffer != nullptr);
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    ASSERT_TRUE(asBuffer != nullptr);
    EXPECT_EQ(4, CapacityOf(asBuffer));
}
