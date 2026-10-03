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

#ifndef __COMO_CARGUMENTLIST_H__
#define __COMO_CARGUMENTLIST_H__

#include "metadata/Component.h"
#include "reflection/reflection.h"
#include "util/comoref.h"
#include <atomic>
#include <new>
#include <stdlib.h>
#include <util/mutex.h>

namespace como {

/**
 * What every list of one method knows about the method's parameters, and
 * knows alike: how many there are, where each stands in the buffer, what it
 * is, and which way it goes.
 *
 * It is answered for once, by the metadata, when the first list of the
 * method is made, and everything after that points back at the same answer
 * - copying it into each of them is copying what has not moved and cannot be
 * written to. It counts how many are pointing at it and goes away when the
 * last of them does, which need not be when the component does: a component
 * can be unloaded while a caller is still holding a list it made.
 */
struct SharedParameterInfos
{
    std::atomic<Integer> mNumberOfHolders;
    Integer              mNumber;

    /**
     * How many of the parameters go to an integer register and how many to a
     * floating-point one. Both are counted where the parameters are read -
     * they are one more question about the same answer, and the one asking it
     * is the call itself: every call of the method went over its parameters
     * once more, counting, to learn how much stack its arguments need, which
     * is a number every call of the method gets alike. The object itself,
     * which is one more integer argument the callee is given, is not counted
     * here: it belongs to no method's parameters, it is added by whoever
     * lays the call out (see CMetaMethod::InvokeImpl).
     */
    Integer              mIntegerParameterNumber;
    Integer              mFloatingPointParameterNumber;

    ParameterInfo        mInfos[0];
};

class CArgumentList
    : public LightRefBase
    , public IArgumentList
{
    friend class CMetaConstructor;
    friend class CMetaMethod;

public:
    CArgumentList(
        /* [in] */ const Array<IMetaParameter*>& parameters);

    CArgumentList(
        /* [in] */ const Array<IMetaParameter*>& parameters,
        /* [in] */ Integer hasOutArguments);

    /**
     * A list made from the one the method keeps.
     *
     * What every list of a method has in common is what every one of them
     * reads and none of them writes: how many parameters there are, where
     * each one stands in the buffer, what kind it is, and which way it goes.
     * That is asked of the metadata when the first list is made, and never
     * again - giving every list made afterwards its own copy of it asks the
     * allocator for a block, copies into it the same bytes everybody else
     * already has, and frees it when the call is over, all for an answer
     * that has not moved since the method was built. So a list made here
     * points at the one answer there is, and keeps of its own only what is
     * really its own: the buffer this caller's arguments are written into.
     *
     * A list made for a call belongs to that call and to nobody else - it is
     * made by it, filled by it, asked by it, and let go of by it - so no two
     * threads are ever in the same list at once and nothing here is held
     * against another list. It used to be: this constructor read the list it
     * was given through that list's own lock, and one model shared by every
     * caller of the method made every one of them wait behind the others.
     */
    CArgumentList(
        /* [in] */ IArgumentList* argList);

    ~CArgumentList();

    COMO_INTERFACE_DECL();

    ECode GetInputArgumentOfByte(
        /* [in] */ Integer index,
        /* [out] */ Byte& value) override;

    ECode SetInputArgumentOfByte(
        /* [in] */ Integer index,
        /* [in] */ Byte value) override;

    ECode GetInputArgumentOfShort(
        /* [in] */ Integer index,
        /* [out] */ Short& value) override;

    ECode SetInputArgumentOfShort(
        /* [in] */ Integer index,
        /* [in] */ Short value) override;

    ECode GetInputArgumentOfInteger(
        /* [in] */ Integer index,
        /* [out] */ Integer& value) override;

    ECode SetInputArgumentOfInteger(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override;

    ECode GetInputArgumentOfLong(
        /* [in] */ Integer index,
        /* [out] */ Long& value) override;

    ECode SetInputArgumentOfLong(
        /* [in] */ Integer index,
        /* [in] */ Long value) override;

    ECode GetInputArgumentOfFloat(
        /* [in] */ Integer index,
        /* [out] */ Float& value) override;

    ECode SetInputArgumentOfFloat(
        /* [in] */ Integer index,
        /* [out] */ Float value) override;

    ECode GetInputArgumentOfDouble(
        /* [in] */ Integer index,
        /* [out] */ Double& value) override;

    ECode SetInputArgumentOfDouble(
        /* [in] */ Integer index,
        /* [in] */ Double value) override;

    ECode GetInputArgumentOfChar(
        /* [in] */ Integer index,
        /* [out] */ Char& value) override;

    ECode SetInputArgumentOfChar(
        /* [in] */ Integer index,
        /* [in] */ Char value) override;

    ECode GetInputArgumentOfBoolean(
        /* [in] */ Integer index,
        /* [out] */ Boolean& value) override;

    ECode SetInputArgumentOfBoolean(
        /* [in] */ Integer index,
        /* [in] */ Boolean value) override;

    ECode GetInputArgumentOfString(
        /* [in] */ Integer index,
        /* [out] */ String& value) override;

    ECode SetInputArgumentOfString(
        /* [in] */ Integer index,
        /* [in] */ const String& value) override;

    ECode GetInputArgumentOfHANDLE(
        /* [in] */ Integer index,
        /* [out] */ HANDLE& value) override;

    ECode SetInputArgumentOfHANDLE(
        /* [in] */ Integer index,
        /* [in] */ HANDLE value) override;

    ECode GetInputArgumentOfECode(
        /* [in] */ Integer index,
        /* [out] */ ECode& value) override;

    ECode SetInputArgumentOfECode(
        /* [in] */ Integer index,
        /* [in] */ ECode value) override;

    ECode GetInputArgumentOfCoclassID(
        /* [in] */ Integer index,
        /* [out] */ CoclassID& value) override;

    ECode SetInputArgumentOfCoclassID(
        /* [in] */ Integer index,
        /* [in] */ const CoclassID& value) override;

    ECode GetInputArgumentOfComponentID(
        /* [in] */ Integer index,
        /* [out] */ ComponentID& value) override;

    ECode SetInputArgumentOfComponentID(
        /* [in] */ Integer index,
        /* [in] */ const ComponentID& value) override;

    ECode GetInputArgumentOfInterfaceID(
        /* [in] */ Integer index,
        /* [out] */ InterfaceID& value) override;

    ECode SetInputArgumentOfInterfaceID(
        /* [in] */ Integer index,
        /* [in] */ const InterfaceID& value) override;

    ECode GetInputArgumentOfArray(
        /* [in] */ Integer index,
        /* [out] */ Triple& value) override;

    ECode SetInputArgumentOfArray(
        /* [in] */ Integer index,
        /* [in] */ const Triple& value) override;

    ECode GetInputArgumentOfEnumeration(
        /* [in] */ Integer index,
        /* [out] */ Integer& value) override;

    ECode SetInputArgumentOfEnumeration(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override;

    ECode GetInputArgumentOfInterface(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode SetInputArgumentOfInterface(
        /* [in] */ Integer index,
        /* [in] */ IInterface* value) override;

    ECode AssignOutputArgumentOfByte(
        /* [in] */ Integer index,
        /* [in] */ Byte value) override;

    ECode SetOutputArgumentOfByte(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfShort(
        /* [in] */ Integer index,
        /* [in] */ Short value) override;

    ECode SetOutputArgumentOfShort(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfInteger(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override;

    ECode SetOutputArgumentOfInteger(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfLong(
        /* [in] */ Integer index,
        /* [in] */ Long value) override;

    ECode SetOutputArgumentOfLong(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfFloat(
        /* [in] */ Integer index,
        /* [in] */ Float value) override;

    ECode SetOutputArgumentOfFloat(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfDouble(
        /* [in] */ Integer index,
        /* [in] */ Double value) override;

    ECode SetOutputArgumentOfDouble(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfChar(
        /* [in] */ Integer index,
        /* [in] */ Char value) override;

    ECode SetOutputArgumentOfChar(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfBoolean(
        /* [in] */ Integer index,
        /* [in] */ Boolean value) override;

    ECode SetOutputArgumentOfBoolean(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfString(
        /* [in] */ Integer index,
        /* [in] */ const String& value) override;

    ECode SetOutputArgumentOfString(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfHANDLE(
        /* [in] */ Integer index,
        /* [in] */ HANDLE value) override;

    ECode SetOutputArgumentOfHANDLE(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfECode(
        /* [in] */ Integer index,
        /* [in] */ ECode value) override;

    ECode SetOutputArgumentOfECode(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfCoclassID(
        /* [in] */ Integer index,
        /* [in] */ const CoclassID& value) override;

    ECode SetOutputArgumentOfCoclassID(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfComponentID(
        /* [in] */ Integer index,
        /* [in] */ const ComponentID& value) override;

    ECode SetOutputArgumentOfComponentID(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfInterfaceID(
        /* [in] */ Integer index,
        /* [in] */ const InterfaceID& value) override;

    ECode SetOutputArgumentOfInterfaceID(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfArray(
        /* [in] */ Integer index,
        /* [in] */ const Triple& value) override;

    ECode SetOutputArgumentOfArray(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfEnumeration(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override;

    ECode SetOutputArgumentOfEnumeration(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode AssignOutputArgumentOfInterface(
        /* [in] */ Integer index,
        /* [in] */ IInterface* value) override;

    ECode SetOutputArgumentOfInterface(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr) override;

    ECode GetArgumentAddress(
        /* [in] */ Integer index,
        /* [out] */ HANDLE& addr) override;

    /**
     * The one setter for an argument that comes out, asked under no kind.
     *
     * A slot for an argument that comes out is one address wide whatever
     * the parameter is of - the answer is written through the address that
     * stands in it - and what the per-kind setters put in it is an address
     * every time. The kind they ask about is the caller's own bookkeeping;
     * what is being put in here is not a value of that kind at all.
     *
     * So this is the setter for two cases: for a kind the list carries no
     * setter of its own for (Triple), and for an argument the callee looks
     * after, whose value is the address of where the answer goes and not
     * an answer.
     */
    ECode SetOutputArgumentAddress(
        /* [in] */ Integer index,
        /* [in] */ HANDLE addr);

    inline static CArgumentList* From(IArgumentList* argList);

    inline Long* GetOutParamBuffer(int iOutParam);

    Integer mHotCode;
    Mutex   mArgumentListLock;

private:
    int Init(
        /* [in] */ const Array<IMetaParameter*>& parameters);

    int Init_FromMemory(
        /* [in] */ CArgumentList* argsMemory);

    /**
     * Whether what this list points at for the parameters is this list's own
     * to let go of. It is not: what it points at is the answer the metadata
     * gave once for this method, shared by every list of the method and
     * counted for itself, so that it outlives whoever is still pointing at
     * it - a component can be unloaded while a caller is still holding the
     * list it made, and this is what stands between that list and a read of
     * what went away.
     */
    struct SharedParameterInfos* mParameterInfos = nullptr;

    void InitParameterInfo(
        /* [in, out] */ Integer& bufferPos,
        /* [in] */ IMetaParameter* parameter,
        /* [out] */ ParameterInfo& paramInfo);

    inline Integer GetParameterNumber();

    inline ParameterInfo* GetParameterInfos();

    /**
     * How many of this method's parameters go to an integer register, and how
     * many to a floating-point one: the two numbers a call needs to know how
     * much room its arguments take on the stack. Counted once, with the
     * parameters, by whoever asked the metadata for them; zero for a method
     * that has no parameters at all, which is what counting none of them
     * comes to. The object the method is called on is not among them - it
     * is added by the call that lays itself out.
     */
    inline Integer GetIntegerParameterNumber();

    inline Integer GetFloatingPointParameterNumber();

    inline Byte* GetParameterBuffer();

private:
    Integer mParameterNumber;
    Byte*   mParameterBuffer = nullptr;
    Integer mParameterBufferSize;

    Integer mHasOutArguments;

    // `SMALL_PARAM_BUFFER`
    // The [out] parameter whose size is less than Long is directly stored in
    // this area.
    Long    mOutParameterBuffer[0];
};

Integer CArgumentList::GetParameterNumber()
{
    return mParameterNumber;
}

ParameterInfo* CArgumentList::GetParameterInfos()
{
    return (nullptr == mParameterInfos) ? nullptr : mParameterInfos->mInfos;
}

Integer CArgumentList::GetIntegerParameterNumber()
{
    return (nullptr == mParameterInfos) ? 0 : mParameterInfos->mIntegerParameterNumber;
}

Integer CArgumentList::GetFloatingPointParameterNumber()
{
    return (nullptr == mParameterInfos) ? 0
                                        : mParameterInfos->mFloatingPointParameterNumber;
}

Byte* CArgumentList::GetParameterBuffer()
{
    return mParameterBuffer;
}

Long *CArgumentList::GetOutParamBuffer(int iOutParam)
{
    if ((iOutParam >= 0) && (iOutParam < mHasOutArguments)) {
        return &mOutParameterBuffer[iOutParam];
    }
    return nullptr;
}

CArgumentList* CArgumentList::From(IArgumentList* argList)
{
    return static_cast<CArgumentList*>(argList);
}

/**
 * The models a method or a constructor makes its lists out of, and who is
 * holding one.
 *
 * A model is a CArgumentList like any other one: it has a buffer, and it can
 * be written to - it is not made to be in two hands at once. What a list is
 * made out of it is what every list of the method has alike: where every
 * parameter stands and how much room the arguments need. None of that is
 * written by anybody, but asking a list that can be written to to promise not
 * to be written to is asking it to be something it is not, and every caller
 * of the method is asking it of the same list at the same time.
 *
 * So a model is taken out of here and given back: while one caller holds it,
 * no other is given that one. What is asked of it is nothing it cannot do
 * alone, and nothing is held against anybody - a caller that finds every
 * model out makes one of its own and leaves it here on the way out, so the
 * pool ends up with as many as there have been callers at once and stops
 * growing there. Nobody waits for a model.
 */
class ArgumentListModelPool
{
public:
    /**
     * One model, and whether somebody is holding it.
     *
     * The two are kept off each other's cache line: this flag is written by
     * whoever takes the model out and by whoever gives it back, so two slots
     * sharing a line would have two callers taking the line from each other
     * every time either of them borrows - which is what borrowing is for
     * getting away from.
     */
    struct Slot
    {
        AutoPtr<IArgumentList> mModel;
        std::atomic<Boolean>   mTaken;
        Slot*                  mNext;

        Slot()
            : mModel(nullptr)
            , mTaken(false)
            , mNext(nullptr)
        {}
    };

    ~ArgumentListModelPool();

    /**
     * Take a model out: nobody else will be given this one until it is given
     * back. Null when every model there is is already out in somebody's hands
     * - the caller then makes one of its own and puts it here with Add().
     */
    Slot* TakeOut();

    /**
     * Put a model of this caller's own in here and hold it, taken out, for as
     * long as this caller needs it. Null if there is no room for one more.
     */
    Slot* Add(
        /* [in] */ IArgumentList* model);

    void GiveBack(
        /* [in] */ Slot* slot);

    inline IArgumentList* GetModel(
        /* [in] */ Slot* slot);

    /**
     * A model that is given back when this goes out of scope, which is when
     * the list has been made out of it. Whoever takes a model out takes it
     * for one thing, and one thing only happens between the two.
     */
    class Holder
    {
    public:
        inline Holder(
            /* [in] */ ArgumentListModelPool* pool,
            /* [in] */ Slot* slot)
            : mPool(pool)
            , mSlot(slot)
        {}

        inline ~Holder()
        {
            if (nullptr != mSlot) {
                mPool->GiveBack(mSlot);
            }
        }

        inline IArgumentList* Get()
        {
            return mPool->GetModel(mSlot);
        }

    private:
        ArgumentListModelPool* mPool;
        Slot*                  mSlot;
    };

private:
    inline static Slot* MakeSlot(
        /* [in] */ IArgumentList* model);

    /**
     * What this thread was given the last time it asked, and by whom, kept as
     * one thing because asking where a thread keeps its own things is not
     * free and this is asked on every call. A model that was given back is
     * free again, and the callers of a method are the same handful of threads
     * for as long as they run, so the first slot looked at is the one taken
     * nearly every time. Whom it was asked of is remembered with it because a
     * pool can go away while a thread that asked something of it is still
     * here - a component is unloaded, another one comes, and the answer that
     * thread is holding points into what went.
     */
    struct LastAsked
    {
        ArgumentListModelPool* mPool;
        Slot*                  mSlot;
    };
    static thread_local LastAsked sLastAsked;

    std::atomic<Slot*> mSlots{nullptr};
};

inline ArgumentListModelPool::Slot* ArgumentListModelPool::TakeOut()
{
    LastAsked& last = sLastAsked;

    if ((last.mPool == this) && (nullptr != last.mSlot)) {
        if (!last.mSlot->mTaken.exchange(true, std::memory_order_acquire)) {
            return last.mSlot;
        }
    }

    Slot* slot = mSlots.load(std::memory_order_acquire);
    while (nullptr != slot) {
        if (!slot->mTaken.exchange(true, std::memory_order_acquire)) {
            last.mPool = this;
            last.mSlot = slot;
            return slot;
        }
        slot = slot->mNext;
    }

    return nullptr;
}

inline ArgumentListModelPool::Slot* ArgumentListModelPool::Add(
    /* [in] */ IArgumentList* model)
{
    Slot* slot = MakeSlot(model);
    if (nullptr == slot) {
        return nullptr;
    }

    /**
     * Taken out as it is put in: this caller is the one that made it and it
     * is holding it.
     */
    slot->mTaken.store(true, std::memory_order_relaxed);

    Slot* head = mSlots.load(std::memory_order_relaxed);
    do {
        slot->mNext = head;
    } while (!mSlots.compare_exchange_weak(head, slot,
                                           std::memory_order_release,
                                           std::memory_order_relaxed));

    sLastAsked.mPool = this;
    sLastAsked.mSlot = slot;

    return slot;
}

inline void ArgumentListModelPool::GiveBack(
    /* [in] */ Slot* slot)
{
    slot->mTaken.store(false, std::memory_order_release);
}

inline IArgumentList* ArgumentListModelPool::GetModel(
    /* [in] */ Slot* slot)
{
    return (nullptr == slot) ? nullptr : slot->mModel;
}

inline ArgumentListModelPool::Slot* ArgumentListModelPool::MakeSlot(
    /* [in] */ IArgumentList* model)
{
    const size_t alignment = 64;

    void* addr = nullptr;
    if (0 != posix_memalign(&addr, alignment, sizeof(Slot))) {
        return nullptr;
    }

    Slot* slot = new(addr) Slot();
    slot->mModel = model;

    return slot;
}

inline ArgumentListModelPool::~ArgumentListModelPool()
{
    Slot* slot = mSlots.load(std::memory_order_relaxed);
    while (nullptr != slot) {
        Slot* next = slot->mNext;
        slot->~Slot();
        free(slot);
        slot = next;
    }
}

} // namespace como

#endif // __COMO_CARGUMENTLIST_H__
