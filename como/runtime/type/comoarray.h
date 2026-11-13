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

#ifndef __COMO_ARRAY_H__
#define __COMO_ARRAY_H__

#include "comoshbuf.h"
#include "comolog.h"
#include <initializer_list>

namespace como {

/**
 * What an element of nothing looks like.
 *
 * An index that is not one of the array's has nothing to point at, and an array
 * that holds nothing has no first element either - pointing at its first
 * element was what this used to answer such an ask with, and the pointer it
 * then walked through is the one an empty array keeps: nothing at all. So what
 * comes back is a stand-in of its own instead, which a caller that went past
 * the end can read or write without walking into the air, and which no array
 * ever hands out as one of its own elements. One per kind of element, and one
 * per thread, so that two threads asking out of bounds are not writing into
 * each other.
 */
template<typename T>
T& Nowhere()
{
    static thread_local T nowhere = T();
    return nowhere;
}

/**
 * 1. After `arr = new Array<?>()`, object is constructed, test whether the
 * construction is successful by whether arr->IsNull() is true or false.
 *
 * 2. Array manages memory by reference counting, because its memory comes from
 * SharedBuffer
 *
 * 3. One Array - one handle - is not to be given another one by a thread
 * while another thread reads or copies it. A handle is a pointer and a
 * length, and handing one over is two writes, so a reader can see the
 * pointer of one buffer beside the length of another, and can take its
 * reference after that buffer has been let go of. Measured: it ends in a
 * spoiled heap ("malloc(): unaligned tcache chunk detected"), not merely
 * in a wrong length. What is safe: one copy per thread, each taken while
 * no other thread is writing that same handle; and two handles over one
 * buffer, each thread using its own. java does not have this question -
 * an array there is an object and a reference to one is a single word.
 *
 * What the concurrent parts of libcore do instead is keep the handle of a
 * table or of a counter-cell set behind a sequence count (see
 * ConcurrentHashMap's mTableSeq), which is a workaround at the place that
 * needs it, not a property of Array.
 */
template<typename T>
class Array : public Triple
{
public:
    Array();

    Array(
        /* [in] */ Long size);

    Array(
        /* [in] */ const Array<T>& other);

    Array(
        /* [in] */ Array<T>&& other);

    Array(
        /* [in] */ std::initializer_list<T> list);

    ~Array();

    Long GetLength() const;

    T* GetPayload() const;

    Boolean IsNull() const;

    Boolean IsEmpty() const;

    Long Copy(
        /* [in] */ T const* srcData,
        /* [in] */ Long length);

    Long Copy(
        /* [in] */ Long thisPos,
        /* [in] */ T const* srcData,
        /* [in] */ Long length);

    Long Copy(
        /* [in] */ Long thisPos,
        /* [in] */ T const* srcData,
        /* [in] */ Long srcPos,
        /* [in] */ Long length);

    Long Copy(
        /* [in] */ const Array<T>& srcArray);

    Long Copy(
        /* [in] */ const Array<T>& srcArray,
        /* [in] */ Long length);

    Long Copy(
        /* [in] */ const Array<T>& srcArray,
        /* [in] */ Long srcPos,
        /* [in] */ Long length);

    Long Copy(
        /* [in] */ Long thisPos,
        /* [in] */ const Array<T>& srcArray);

    Long Copy(
        /* [in] */ Long thisPos,
        /* [in] */ const Array<T>& srcArray,
        /* [in] */ Long length);

    Long Copy(
        /* [in] */ Long thisPos,
        /* [in] */ const Array<T>& srcArray,
        /* [in] */ Long srcPos,
        /* [in] */ Long length);

    Long CopyRaw(
        /* [in] */ Byte const* srcData,
        /* [in] */ Long byteLength);

    /**
     * The element at `index`, and whether there was one to read.
     *
     * Brackets cannot say: an index that is not one of this array's has no
     * element to point at, and operator[] answers with a stand-in -
     * Nowhere<T>() - so that a caller that went past the end reads and writes
     * into nothing that belongs to anybody instead of into the air. Reading
     * that stand-in tells nobody what happened, so whoever has to know asks
     * here: the same element, and an answer about whether it was there.
     *
     * @param[in]  index  Where to read. The first element is 0; before the
     *                    first one, or at or past the last, is refused.
     * @param[out] value  The element at `index`. Nothing is written into it
     *                    when the answer is not NOERROR, so that a caller
     *                    that does not look at the code is left looking at
     *                    whatever it had, and not at an element that is not.
     *
     * @return NOERROR when the element was read;
     *         E_ILLEGAL_ARGUMENT_EXCEPTION when `index` is not one of this
     *         array's - which is every index asked of an array that holds
     *         nothing at all, whether it was asked for room and given none or
     *         never given any.
     */
    ECode Get(
        /* [in] */ Long index,
        /* [out] */ T& value) const;

    /**
     * Put `value` into the element at `index`, and say whether there was an
     * element to put it into.
     *
     * Nothing of the array changes when the answer is not NOERROR: a refusal
     * is a refusal and not half of a write. Neither does the array grow: a Set
     * past the last element does not make room for one.
     *
     * @param[in] index  Where to write. See Get().
     * @param[in] value  What to put there.
     *
     * @return NOERROR when it was written;
     *         E_ILLEGAL_ARGUMENT_EXCEPTION when `index` is not one of this
     *         array's. See Get().
     */
    ECode Set(
        /* [in] */ Long index,
        /* [in] */ T value);

    inline Boolean Equals(
        /* [in] */ const Array<T>& other) const;

    inline Boolean operator==(
        /* [in] */ const Array<T>& other) const;

    Array& operator=(
        /* [in] */ const Array<T>& other);

    Array& operator=(
        /* [in] */ Array<T>&& other);

    Array& operator=(
        /* [in] */ std::initializer_list<T> list);

    inline T& operator[](
        /* [in] */ Long index);

    inline const T& operator[](
        /* [in] */ Long index) const;

    T* begin();

    const T* begin() const;

    T* end();

    const T* end() const;

    void Clear();

    Array Clone() const;

    static Array Allocate(
        /* [in] */ Long size);

    static Array Null();

    operator Array<IInterface*>();

    Boolean Alloc(
        /* [in] */ Long size);
};

/**
 * Request memory, regardless of whether the original mData is already pointing
 * to memory.
 *
 * What it was pointing at is let go of first, the way every assignment does:
 * the buffer is replaced here and nothing else is going to release the one
 * that is left behind, so an array asked for a second buffer kept both, and
 * an array of elements that own something - strings, for one - lost the
 * elements along with the buffer.
 */
template<typename T>
Boolean Array<T>::Alloc(
    /* [in] */ Long size)
{
    Clear();

    /**
     * Room for this many is room for this many times what one takes, and that
     * has to be a number that can be said before it can be asked for: some
     * counts take more bytes than a number can say, and those come round the
     * other side and ask for a handful - the array then says it holds more
     * than it was ever given room for, and everything that believes that count
     * is writing outside it. So a count whose room cannot be said is refused,
     * rather than handed over with room for less than it claims.
     */
    if ((size < 0) || (size > (Long)(INT64_MAX / sizeof(T)))) {
        Logger::E("Array", "Invalid array size %lld", size);
        return false;
    }

    Long byteSize = sizeof(T) * size;
    SharedBuffer* buf = SharedBuffer::Alloc(byteSize);
    if (nullptr == buf) {
        Logger::E("Array", "Malloc array which size is %lld failed.", byteSize);
        mData = nullptr;
        mSize = 0;
        return false;
    }
    void* data = buf->GetData();
    memset(data, 0, byteSize);

    mData = reinterpret_cast<T*>(data);
    mSize = size;
    return true;
}

template<typename T>
Array<T>::Array()
{
    mData = nullptr;
    mSize = 0;
    mType = Type2Kind<T>::Kind();
}

#if defined(__SANITIZE_ADDRESS__)
/**
 * A weak hook through which a build with the sanitizer can be told about
 * every reference a counted array takes and lets go of. Whoever provides a
 * strong definition of it receives (data, op) at each of those moments;
 * everybody else keeps running exactly as before, because an undefined
 * weak symbol reads as null and the call is skipped.
 */
extern "C" void ComoArrayProbe(
    /* [in] */ void* data,
    /* [in] */ const char* op) __attribute__((weak));

#define ARRAY_REF_PROBE(data, op) \
    do { \
        if ((nullptr != &ComoArrayProbe) && (nullptr != (data))) { \
            ComoArrayProbe((void*)(data), (op)); \
        } \
    } while (false)
#else
#define ARRAY_REF_PROBE(data, op) ((void)0)
#endif

template<typename T>
Array<T>::Array(
    /* [in] */ Long size)
{
    mType = Type2Kind<T>::Kind();

    // Alloc lets go of what the array holds before it takes the new buffer,
    // so there has to be something there for it to let go of.
    mData = nullptr;
    mSize = 0;

    // In case of an error, function Alloc has already printed log
    (void)Alloc(size);
    ARRAY_REF_PROBE(mData, "ctor-alloc");
}

template<typename T>
Array<T>::Array(
    /* [in] */ const Array<T>& other)
{
    /**
     * What is being brought over is read out of the right-hand side once,
     * into locals, before anything is done with it: the right-hand side can
     * be a slot that another thread is swapping at this very moment, and a
     * second read of it can take the count up on one buffer while the
     * pointer of another is kept - which is that other buffer let go of
     * while this side still points at it. AutoPtr's constructor follows the
     * same discipline for the same reason.
     */
    T* incoming = static_cast<T*>(other.mData);
    Long incomingSize = other.mSize;
    TypeKind incomingType = other.mType;
    if (nullptr != incoming) {
        SharedBuffer::GetBufferFromData(incoming)->AddRef();
    }
    mData = incoming;
    mSize = incomingSize;
    mType = incomingType;
    ARRAY_REF_PROBE(mData, "ctor-copy");
}

template<typename T>
Array<T>::Array(
    /* [in] */ Array<T>&& other)
{
    /** The same one read, for the same reason: see the copy constructor. */
    T* incoming = static_cast<T*>(other.mData);
    Long incomingSize = other.mSize;
    TypeKind incomingType = other.mType;
    other.mData = nullptr;
    other.mSize = 0;
    mData = incoming;
    mSize = incomingSize;
    mType = incomingType;
    ARRAY_REF_PROBE(mData, "ctor-move");
}

template<typename T>
Array<T>::Array(
    /* [in] */ std::initializer_list<T> list)
    : Array(list.size())
{
    mType = Type2Kind<T>::Kind();

    // Array(list.size()) above has made room for the items already
    if (nullptr != mData) {
        Long i;
        typename std::initializer_list<T>::const_iterator it;
        for (it = list.begin(), i = 0;  it != list.end();  ++it, ++i) {
            Set(i, *it);
        }
    }
}

template<typename T>
Array<T>::~Array()
{
    if (mData != nullptr) {
        SharedBuffer* sb = SharedBuffer::GetBufferFromData(mData);
        ARRAY_REF_PROBE(mData, sb->OnlyOwner() ? "dtor-free" : "dtor-rel");
        if (sb->OnlyOwner()) {
            DeleteFunc<T> deleteF;
            for (Long i = 0;  i < mSize;  i++) {
                if (nullptr != &static_cast<T*>(mData)[i]) {
                    deleteF(&static_cast<T*>(mData)[i], this);
                }
            }
        }
        sb->Release();
        mData = nullptr;
    }
    mSize = 0;
}

template<typename T>
Long Array<T>::GetLength() const
{
    return mSize;
}

template<typename T>
T* Array<T>::GetPayload() const
{
    return static_cast<T*>(mData);
}

template<typename T>
Boolean Array<T>::IsNull() const
{
    return mData == nullptr;
}

template<typename T>
Boolean Array<T>::IsEmpty() const
{
    return (nullptr == mData) || (0 == mSize);
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ T const* srcData,
    /* [in] */ Long length)
{
    if (nullptr == srcData) {
        return 0;
    }

    Long N = MIN(mSize, length);
    if (mData == srcData) {
        return N;
    }
    T* array = static_cast<T*>(mData);
    for (Long i = 0;  i < N;  i++) {
        AssignFunc<T> assignF;
        assignF(&array[i], srcData[i], mData);
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ Long thisPos,
    /* [in] */ T const* srcData,
    /* [in] */ Long length)
{
    if (nullptr == srcData) {
        return 0;
    }
    /**
     * Where the copy is to land in this array is a place in THIS array, and
     * nothing has asked whether it is one. A position before the first
     * element makes "how many are left from there" larger than how many
     * there are - the count is what the caller asked for, and the writing
     * then begins before the first element and runs for that many. (A
     * position past the last one leaves a negative count and copies
     * nothing, which is why this went unnoticed.) Set() asks the same
     * question of its index; Copy() did not.
     */
    if ((thisPos < 0) || (thisPos > mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, thisPos: %lld, size: %lld",
                  thisPos, mSize);
        return 0;
    }

    Long N = MIN(mSize - thisPos, length);
    if ((mData == srcData) && (0 == thisPos)) {
        return N;
    }
    T* array = static_cast<T*>(mData) + thisPos;
    if (mData != srcData) {
        for (Long i = 0;  i < N;  i++) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcData[i], mData);
        }
    }
    else {
        for (Long i = N - 1;  i >= 0;  i--) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcData[i], mData);
        }
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ Long thisPos,
    /* [in] */ T const* srcData,
    /* [in] */ Long srcPos,
    /* [in] */ Long length)
{
    if (nullptr == srcData) {
        return 0;
    }
    // A place in this array, and a place in what is being copied from.
    if ((thisPos < 0) || (thisPos > mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, thisPos: %lld, size: %lld",
                  thisPos, mSize);
        return 0;
    }
    if (srcPos < 0) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, srcPos: %lld", srcPos);
        return 0;
    }

    Long N = MIN(mSize - thisPos, length);
    if ((mData == srcData) && (thisPos == srcPos)) {
        return N;
    }
    /**
     * Whether what is being copied from is this array's own memory is a
     * question about the pointer that came in, before the source position is
     * added to it. Asked afterwards, of the moved pointer, the answer is
     * "somewhere else" as soon as that position is not zero - and an overlap
     * is then walked forwards. Writing forwards with the destination above the
     * source overwrites elements that are still to be read: [0 1 2 3 4] asked
     * to copy three from 1 to 2 comes back [0 1 1 1 1] instead of [0 1 1 2 3].
     * (The copy asked of an Array compares buffers, which do not move, so this
     * was the only one of the eight Copy()s that could not see its source.)
     */
    T const* srcBase = srcData;
    T* array = static_cast<T*>(mData) + thisPos;
    srcData += srcPos;
    if ((mData != srcBase) || (thisPos < srcPos)) {
        for (Long i = 0;  i < N;  i++) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcData[i], mData);
        }
    }
    else {
        for (Long i = N - 1;  i >= 0;  i--) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcData[i], mData);
        }
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ const Array<T>& srcArray)
{
    if ((nullptr == srcArray.mData) || (0 == srcArray.mSize)) {
        return 0;
    }

    Long N = MIN(mSize, srcArray.mSize);
    if (mData == srcArray.mData) {
        return N;
    }
    T* array = static_cast<T*>(mData);
    for (Long i = 0;  i < N;  i++) {
        AssignFunc<T> assignF;
        assignF(&array[i], srcArray[i], mData);
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ const Array<T>& srcArray,
    /* [in] */ Long length)
{
    if ((nullptr == srcArray.mData) || (0 == srcArray.mSize)) {
        return 0;
    }

    Long N = MIN(mSize, MIN(srcArray.mSize, length));
    if (mData == srcArray.mData) {
        return N;
    }
    T* array = static_cast<T*>(mData);
    for (Long i = 0;  i < N;  i++) {
        AssignFunc<T> assignF;
        assignF(&array[i], srcArray[i], mData);
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ const Array<T>& srcArray,
    /* [in] */ Long srcPos,
    /* [in] */ Long length)
{
    if ((nullptr == srcArray.mData) || (0 == srcArray.mSize)) {
        return 0;
    }
    // A place in the array being copied from.
    if ((srcPos < 0) || (srcPos > srcArray.mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, srcPos: %lld, size: %lld",
                  srcPos, srcArray.mSize);
        return 0;
    }

    Long N = MIN(mSize, MIN(srcArray.mSize - srcPos, length));
    if ((mData == srcArray.mData) && (0 == srcPos)) {
        return N;
    }
    T* array = static_cast<T*>(mData);
    for (Long i = 0;  i < N;  i++) {
        AssignFunc<T> assignF;
        assignF(&array[i], srcArray[srcPos + i], mData);
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ Long thisPos,
    /* [in] */ const Array<T>& srcArray)
{
    if ((nullptr == srcArray.mData) || (0 == srcArray.mSize)) {
        return 0;
    }
    if ((thisPos < 0) || (thisPos > mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, thisPos: %lld, size: %lld",
                  thisPos, mSize);
        return 0;
    }

    Long N = MIN(mSize - thisPos, srcArray.mSize);
    if ((mData == srcArray.mData) && (0 == thisPos)) {
        return N;
    }
    T* array = static_cast<T*>(mData) + thisPos;
    if (mData != srcArray.mData) {
        for (Long i = 0;  i < N;  i++) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcArray[i], mData);
        }
    }
    else {
        for (Long i = N - 1;  i >= 0;  i--) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcArray[i], mData);
        }
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ Long thisPos,
    /* [in] */ const Array<T>& srcArray,
    /* [in] */ Long length)
{
    if ((nullptr == srcArray.mData) || (0 == srcArray.mSize)) {
        return 0;
    }
    if ((thisPos < 0) || (thisPos > mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, thisPos: %lld, size: %lld",
                  thisPos, mSize);
        return 0;
    }

    Long N = MIN(mSize - thisPos, MIN(srcArray.mSize, length));
    if ((mData == srcArray.mData) && (thisPos == 0)) {
        return N;
    }
    T* array = static_cast<T*>(mData) + thisPos;
    if (mData != srcArray.mData) {
        for (Long i = 0;  i < N;  i++) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcArray[i], mData);
        }
    }
    else {
        for (Long i = N - 1;  i >= 0;  i--) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcArray[i], mData);
        }
    }
    return N;
}

template<typename T>
Long Array<T>::Copy(
    /* [in] */ Long thisPos,
    /* [in] */ const Array<T>& srcArray,
    /* [in] */ Long srcPos,
    /* [in] */ Long length)
{
    if ((nullptr == srcArray.mData) || (0 == srcArray.mSize)) {
        return 0;
    }
    // A place in this array, and a place in the array being copied from.
    if ((thisPos < 0) || (thisPos > mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, thisPos: %lld, size: %lld",
                  thisPos, mSize);
        return 0;
    }
    if ((srcPos < 0) || (srcPos > srcArray.mSize)) {
        Logger::E("Array<T>::Copy",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, srcPos: %lld, size: %lld",
                  srcPos, srcArray.mSize);
        return 0;
    }

    Long N = MIN(mSize - thisPos, MIN(srcArray.mSize - srcPos, length));
    if ((mData == srcArray.mData) && (thisPos == srcPos)) {
        return N;
    }
    T* array = static_cast<T*>(mData) + thisPos;
    if ((mData != srcArray.mData) || (thisPos < srcPos)) {
        for (Long i = 0;  i < N;  i++) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcArray[srcPos + i], mData);
        }
    }
    else {
        for (Long i = N - 1;  i >= 0;  i--) {
            AssignFunc<T> assignF;
            assignF(&array[i], srcArray[srcPos + i], mData);
        }
    }
    return N;
}

template<typename T>
Long Array<T>::CopyRaw(
    /* [in] */ Byte const* srcData,
    /* [in] */ Long byteLength)
{
    /**
     * Every other Copy asks whether there is anything to copy from; this one
     * did not, and it also did not ask whether there is anything here to
     * copy into, which an array that holds nothing is not.
     *
     * A length that is less than nothing is the one that matters: asked of
     * memcpy it is a size_t, and as a size_t it is more bytes than this
     * process has. The answer is then not "nothing was copied" - it is a
     * copy that goes on until it is stopped from outside.
     */
    if ((nullptr == srcData) || (nullptr == mData) || (byteLength <= 0)) {
        return 0;
    }

    Long byteSize = MIN(byteLength, sizeof(T) * mSize);
    memcpy(static_cast<Byte*>(mData), srcData, byteSize);
    return byteSize;
}

template<typename T>
ECode Array<T>::Get(
    /* [in] */ Long index,
    /* [out] */ T& value) const
{
    if ((nullptr == mData) || (index < 0) || (index >= mSize)) {
        Logger::E("Array<T>::Get",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, index: %ld", index);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    T* array = static_cast<T*>(mData);

    /**
     * What is read out lands in an element that is not one of this array's, so
     * it is written the way every element that crosses from one place to
     * another is: AssignFunc is what Copy() asks, and for an element that keeps
     * a count of who holds it - an interface, say, or a text - a plain
     * assignment would hand the caller one whose count is short by one and let
     * it go before its time. No third argument, because nothing owns what it
     * lands in; that is the caller's own element to answer for.
     */
    AssignFunc<T> assignF;
    assignF(&value, array[index], nullptr);

    return NOERROR;
}

template<typename T>
ECode Array<T>::Set(
    /* [in] */ Long index,
    /* [in] */ T value)
{
    if ((nullptr == mData) || (index < 0) || (index >= mSize)) {
        Logger::E("Array<T>::Set",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, index: %ld", index);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    T* array = static_cast<T*>(mData);

    /**
     * An index that is in range is a question already answered, and an array
     * whose mSize says there are elements has the elements to walk to: nobody
     * has yet been given an array that says it holds what it was not given
     * room for - Alloc() refuses a count it cannot give room for, and every
     * other road to a size goes through it.
     */
    AssignFunc<T> assignF;
    assignF(&array[index], value, mData);

    return NOERROR;
}

template<typename T>
Boolean Array<T>::Equals(
    /* [in] */ const Array<T>& other) const
{
    return (mData == other.mData) && (mSize == other.mSize) &&
                                                        (mType == other.mType);
}

template<typename T>
Boolean Array<T>::operator==(
    /* [in] */ const Array<T>& other) const
{
    return (mData == other.mData) && (mSize == other.mSize) &&
                                                        (mType == other.mType);
}

template<typename T>
Array<T>& Array<T>::operator=(
    /* [in] */ const Array<T>& other)
{
    /**
     * The same one read, and this is where it matters most: this side can
     * be a slot that another thread is swapping while the assignment runs,
     * so the buffer the count is raised on and the buffer the pointer is
     * taken from have to be settled once, here, before anything else.
     * Reading the right-hand side twice has the count go up on the buffer
     * that was there first and the pointer of the one that came after -
     * and that second buffer is then let go of while this side, and the
     * limbo, and anybody else, still point at it.
     */
    T* incoming = static_cast<T*>(other.mData);
    Long incomingSize = other.mSize;
    TypeKind incomingType = other.mType;

    if (mData == incoming) {
        mSize = incomingSize;
        mType = incomingType;
        return *this;
    }

    if (incoming != nullptr) {
        SharedBuffer::GetBufferFromData(incoming)->AddRef();
        ARRAY_REF_PROBE(incoming, "asgn-take");
    }
    if (mData != nullptr) {
        SharedBuffer* sb = SharedBuffer::GetBufferFromData(mData);
        ARRAY_REF_PROBE(mData, sb->OnlyOwner() ? "asgn-free" : "asgn-rel");
        if (sb->OnlyOwner()) {
            DeleteFunc<T> deleteF;
            for (Long i = 0;  i < mSize;  i++) {
                if (nullptr != &static_cast<T*>(mData)[i]) {
                    deleteF(&static_cast<T*>(mData)[i], this);
                }
            }
        }
        sb->Release();
    }
    mData = incoming;
    mSize = incomingSize;
    // mType is the kind of the ELEMENTS.  It has to travel with the data: the
    // element slot on the left-hand side may be raw, unconstructed memory
    // (that is what the payload of an Array<Array<...>> is), in which case it
    // holds no kind of its own and nothing but this assignment can give it
    // one.  Triple::operator= does the same.
    mType = incomingType;
    return *this;
}

template<typename T>
Array<T>& Array<T>::operator=(
    /* [in] */ Array<T>&& other)
{
    /**
     * Moving an array into itself - `a = std::move(a)`. What follows lets go of
     * what this one holds and takes what is being moved from, and those are the
     * same array: the pointer it takes is the one it just handed back, and the
     * line at the end then writes nothing where the buffer was, which writes it
     * here too. Nothing is freed twice - the release is answered before any of
     * that - but the array is left holding nothing and saying nothing about it,
     * and whatever shared its buffer shares whatever stands there now. A move
     * into itself has to leave the array it was asked of standing.
     */
    if (this == &other) {
        return *this;
    }

    if (mData != nullptr) {
        SharedBuffer* sb = SharedBuffer::GetBufferFromData(mData);
        if (sb->OnlyOwner()) {
            DeleteFunc<T> deleteF;
            for (Long i = 0;  i < mSize;  i++) {
                if (nullptr != &static_cast<T*>(mData)[i]) {
                    deleteF(&static_cast<T*>(mData)[i], this);
                }
            }
        }
        ARRAY_REF_PROBE(mData, sb->OnlyOwner() ? "mvasgn-free" : "mvasgn-rel");
        sb->Release();
    }
    /** The same one read, for the same reason: see the copy assignment. */
    T* incoming = static_cast<T*>(other.mData);
    Long incomingSize = other.mSize;
    TypeKind incomingType = other.mType;
    other.mData = nullptr;
    other.mSize = 0;
    other.mType = TypeKind::Unknown;
    mData = incoming;
    mSize = incomingSize;
    mType = incomingType;
    return *this;
}

template<typename T>
Array<T>& Array<T>::operator=(
    /* [in] */ std::initializer_list<T> list)
{
    if (mData != nullptr) {
        SharedBuffer* sb = SharedBuffer::GetBufferFromData(mData);
        if (sb->OnlyOwner()) {
            DeleteFunc<T> deleteF;
            for (Long i = 0;  i < mSize;  i++) {
                if (nullptr != &static_cast<T*>(mData)[i]) {
                    deleteF(&static_cast<T*>(mData)[i], this);
                }
            }
        }
        sb->Release();
        mData = nullptr;
        mSize = 0;
    }

    if (Alloc(list.size())) {
        Long i;
        typename std::initializer_list<T>::const_iterator it;
        for (it = list.begin(), i = 0;  it != list.end();  ++it, ++i) {
            Set(i, *it);
        }
    }
    return *this;
}

template<typename T>
T& Array<T>::operator[](
    /* [in] */ Long index)
{
    T* array = static_cast<T*>(mData);

    /**
     * An index that is not one of this array's - one too small, one too big,
     * or one asked of an array that holds nothing at all, whose first element
     * is no element and stands nowhere.
     *
     * What comes back then is neither an element nor nothing to hold: it is the
     * stand-in Nowhere<T>(), which is outside every array and which a caller
     * can read and write without reaching anywhere it may not. Reading it says
     * nothing about whether the index was one of them, so a caller that has to
     * know - whose next step depends on whether there is an element there -
     * has Get() and Set() to ask, and gets an answer about it. What brackets
     * are for stays what it was: reading and writing an element that is there.
     */
    if ((nullptr == array) || (index < 0) || (index >= mSize)) {
        Logger::E("Array<T>::operator[]",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, index: %ld", index);
        return Nowhere<T>();
    }

    return array[index];
}

template<typename T>
const T& Array<T>::operator[](
    /* [in] */ Long index) const
{
    T* array = static_cast<T*>(mData);

    if ((nullptr == array) || (index < 0) || (index >= mSize)) {
        Logger::E("Array<T>::operator[]",
                  "E_ILLEGAL_ARGUMENT_EXCEPTION, index: %ld", index);
        return Nowhere<T>();
    }

    return array[index];
}

template<typename T>
T* Array<T>::begin()
{
    return static_cast<T*>(mData);
}

template<typename T>
const T* Array<T>::begin() const
{
    return static_cast<T*>(mData);
}

template<typename T>
T* Array<T>::end()
{
    return static_cast<T*>(mData) + mSize;
}

template<typename T>
const T* Array<T>::end() const
{
    return static_cast<T*>(mData) + mSize;
}

template<typename T>
void Array<T>::Clear()
{
    if (mData != nullptr) {
        SharedBuffer* sb = SharedBuffer::GetBufferFromData(mData);
        if (sb->OnlyOwner()) {
            DeleteFunc<T> deleteF;
            for (Long i = 0;  i < mSize;  i++) {
                if (nullptr != &static_cast<T*>(mData)[i]) {
                    deleteF(&static_cast<T*>(mData)[i], this);
                }
            }
        }
        sb->Release();
        mData = nullptr;
    }
    mSize = 0;
}

template<typename T>
Array<T> Array<T>::Clone() const
{
    Array<T> newArray;

    if (! newArray.Alloc(mSize)) {
        return newArray;
    }

    T* src = static_cast<T*>(mData);
    T* des = static_cast<T*>(newArray.mData);
    for (Long i = 0;  i < mSize;  i++) {
        AssignFunc<T> assignF;
        assignF(&des[i], src[i], des);
    }

    return newArray;
}

template<typename T>
Array<T> Array<T>::Allocate(
    /* [in] */ Long size)
{
    return Array<T>(size);
}

template<typename T>
Array<T> Array<T>::Null()
{
    return Array<T>();
}

template<typename T, Boolean isIInterfaceSubclass>
struct ConvertImpl
{
    Array<IInterface*> operator()(
        /* [in] */ Array<T>* lvalue)
    {
        return Array<IInterface*>::Null();
    }
};

template<typename T>
struct ConvertImpl<T, true>
{
    Array<IInterface*> operator()(
        /* [in] */ Array<T>* lvalue)
    {
        return *reinterpret_cast<Array<IInterface*>*>(lvalue);
    }
};

template<typename T>
Array<T>::operator Array<IInterface*>()
{
    typedef typename TypeTraits<T>::BareType BareType;
    ConvertImpl<T, SUPERSUBCLASS(IInterface, BareType)> impl;
    return impl(this);
}

} // namespace como

#endif //__COMO_ARRAY_H__
