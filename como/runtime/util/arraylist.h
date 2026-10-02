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

#ifndef __COMO_ARRAYLIST_H__
#define __COMO_ARRAYLIST_H__

#include "comotypes.h"
#include "comolog.h"
#include <cstdlib>

namespace como {

template<typename T>
class ArrayList
{
public:
    ArrayList(
        /* [in] */ Long initCap = 10);

    ~ArrayList();

    /**
     * Two lists holding the same entries is two lists freeing the same
     * entries: the array is what this one owns, it is freed when this one
     * is gone, and there is nothing in it that says who else is holding it.
     * So it is not given to be copied - which is the only answer there is
     * to that, short of counting who holds it.
     */
    ArrayList(const ArrayList<T>& other) = delete;
    ArrayList<T>& operator = (const ArrayList<T>& other) = delete;

    Boolean Add(
        /* [in] */ const T& data);

    T Get(
        /* [in] */ Long index);

    void Remove(
        /* [in] */ Long index);

    inline Long GetSize();

private:
    Boolean EnsureCapacity();

private:
    Long mCapacity;
    Long mIndex;
    T* mData;
};

template<typename T>
ArrayList<T>::ArrayList(
    /* [in] */ Long initCap)
    : mCapacity(initCap)
    , mIndex(0)
    , mData(nullptr)
{
    if (mCapacity <= 0) {
        mCapacity = 10;
    }
    /**
     * calloc that answered for none is left for Add to see: room is asked
     * for again there, and nothing is written into what was not had.
     */
    mData = (T*)calloc(sizeof(T), mCapacity);
}

template<typename T>
ArrayList<T>::~ArrayList()
{
    DeleteFunc<T> deleteF;
    for (Long i = 0; i < mIndex; i++) {
        deleteF(&mData[i], this);
    }
    free(mData);
}

template<typename T>
Boolean ArrayList<T>::Add(
    /* [in] */ const T& data)
{
    if (!EnsureCapacity()) {
        return false;
    }

    AssignFunc<T> assignF;
    assignF(&mData[mIndex], data, this);
    mIndex++;
    return true;
}

template<typename T>
T ArrayList<T>::Get(
    /* [in] */ Long index)
{
    if (index < 0 || index >= mIndex) {
        return nullptr;
    }
    return mData[index];
}

template<typename T>
void ArrayList<T>::Remove(
    /* [in] */ Long index)
{
    if (index < 0 || index >= mIndex) {
        return;
    }
    DeleteFunc<T> deleteF;
    deleteF(&mData[index], this);
    for (Long i = index; i < mIndex - 1; i++) {
        mData[i] = mData[i + 1];
    }
    mData[mIndex - 1] = nullptr;
    mIndex--;
}

template<typename T>
Long ArrayList<T>::GetSize()
{
    return mIndex;
}

template<typename T>
Boolean ArrayList<T>::EnsureCapacity()
{
    /**
     * Room there is, which is none at all when the array was asked for and
     * not had: a capacity that was never given is not room to write in. It
     * is asked for again below, at the size that was wanted in the first
     * place.
     */
    Long room = (nullptr == mData) ? 0 : mCapacity;
    if (mIndex < room) {
        return true;
    }

    Long newCap = (0 == room) ? mCapacity : mCapacity * 2;
    T* newData = (T*)calloc(sizeof(T), newCap);
    if (newData == nullptr) {
        Logger::E("ArrayList", "Enlarge to size %lld failed.", newCap);
        return false;
    }

    if (nullptr != mData) {
        memcpy(newData, mData, sizeof(T) * mCapacity);
        free(mData);
    }
    mData = newData;
    mCapacity = newCap;
    return true;
}

} // namespace como

#endif // __COMO_ARRAYLIST_H__
