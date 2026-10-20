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

#include "comotypes.h"

namespace como {

Triple::Triple(
    /* [in] */ const Triple& other)
    : mData(other.mData)
    , mSize(other.mSize)
    , mType(other.mType)
{
    if (other.mData != nullptr) {
        SharedBuffer::GetBufferFromData(other.mData)->AddRef();
    }
}

Triple::Triple(
    /* [in] */ Triple&& other)
    : mData(other.mData)
    , mSize(other.mSize)
    , mType(other.mType)
{
    other.mData = nullptr;
    other.mSize = 0;
    other.mType = TypeKind::Unknown;
}

void Triple::AllocData(
    /* [in] */ Long dataSize)
{
    /**
     * What is there already is let go of first. A buffer read out of a parcel
     * lands in a Triple that is often holding one of its own - an [out] array
     * the caller prepared, for one - and this overwrites ->mData, so the
     * buffer that was there is nobody's to release afterwards.
     *
     * ->mSize is left alone: the number of elements is what the caller has
     * already written into it, and this is told only how much memory to get.
     */
    if (nullptr != mData) {
        SharedBuffer::GetBufferFromData(mData)->Release();
        mData = nullptr;
    }

    SharedBuffer* buf = SharedBuffer::Alloc(dataSize);
    if (nullptr == buf) {
        Logger::E("Triple", "Malloc data which size is %lld failed.", dataSize);
        mData = nullptr;
    }
    else {
        mData = buf->GetData();
        memset(mData, 0, dataSize);
    }

    /**
     * There is no record of dataSize, because the class inherited from Triple
     * will have information about the size of the element, at which point the
     * dataSize will be rewritten so that it represents the number of elements,
     * not the amount of memory used.
     *
     * This function does not return a value. Success is determined by
     * whether `->mData` is nullptr.
     */
}

void Triple::FreeData()
{
    if (mData != nullptr) {
        SharedBuffer::GetBufferFromData(mData)->Release();
        mData = nullptr;
    }
    mSize = 0;
}

Triple& Triple::operator=(
    /* [in] */ const Triple& other)
{
    /**
     * Sharing the buffer already means the two hold the same elements; it
     * does not mean they say how many there are. A Triple is three things -
     * where the elements are, how many of them, and what they are - and an
     * assignment has to bring all three across, whichever of the two ways
     * round it takes. Taking the short way out and carrying only the kind
     * leaves the count of the left-hand side where it was, which is how an
     * array handed over with nothing in it (and every other Triple that
     * shares the buffer that is not there) stays at its old count however
     * often it is assigned to.
     */
    /**
     * The right-hand side is read once, into locals, before anything is done
     * with it: it can be a slot that another thread is swapping at this very
     * moment, and a second read of it can take the count up on one buffer
     * while the pointer of another is kept - which is that other buffer let
     * go of while this side still points at it. Array, AutoPtr and String
     * follow the same discipline for the same reason.
     */
    void* incoming = other.mData;
    Long incomingSize = other.mSize;
    TypeKind incomingType = other.mType;
    void* mine = mData;

    if (mine == incoming) {
        mSize = incomingSize;
        mType = incomingType;
        return *this;
    }

    if (incoming != nullptr) {
        SharedBuffer::GetBufferFromData(incoming)->AddRef();
    }
    if (mine != nullptr) {
        SharedBuffer::GetBufferFromData(mine)->Release();
    }
    mData = incoming;
    mSize = incomingSize;
    mType = incomingType;
    return *this;
}

Triple& Triple::operator=(
    /* [in] */ Triple&& other)
{
    if (mData != nullptr) {
        SharedBuffer::GetBufferFromData(mData)->Release();
    }
    mData = other.mData;
    mSize = other.mSize;
    mType = other.mType;
    other.mData = nullptr;
    other.mSize = 0;
    other.mType = TypeKind::Unknown;
    return *this;
}

} // namespace como
