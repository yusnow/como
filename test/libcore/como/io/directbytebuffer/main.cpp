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
