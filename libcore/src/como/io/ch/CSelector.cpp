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

#include "como/io/CSelector.h"
#include "como/util/CHashSet.h"
#include "como.util.IIterator.h"
#include "jing/system/CStructPollfd.h"
#include "como/io/CFileDescriptor.h"
#include "como.io.IFileDescriptor.h"
#include "como.io.channels.ISelectableChannel.h"
#include "libcore/io/Libcore.h"
#include <fcntl.h>
#include <map>
#include <mutex>
#include <poll.h>
#include <unistd.h>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CFileDescriptor;
using como::util::CHashSet;
using como::util::ICollection;
using como::util::IIterator;
using como::util::IID_IIterator;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ISet;
using como::util::IID_ISet;
using como::io::channels::IID_ISelectionKey;
using jing::system::CStructPollfd;
using jing::system::IID_IStructPollfd;
using jing::system::IStructPollfd;
using libcore::io::Libcore;

namespace como {
namespace io {

/** Which selector watches which channel. A channel may be watched by one
 * selector at a time, which is what java's IllegalSelectorException says. */
static std::map<ISelectableChannel*, Selector*>* TheRegistrations()
{
    static std::map<ISelectableChannel*, Selector*>* sWhere =
            new std::map<ISelectableChannel*, Selector*>();
    return sWhere;
}

static std::mutex& TheRegistrationsLock()
{
    static std::mutex sLock;
    return sLock;
}

ECode SelectionKeyImpl::Constructor(
    /* [in] */ ISelectableChannel* channel,
    /* [in] */ Integer interest)
{
    mChannel = channel;
    mInterest = interest;
    return NOERROR;
}

ECode SelectionKeyImpl::GetChannel(
    /* [out] */ AutoPtr<ISelectableChannel>& channel)
{
    channel = mChannel;
    return NOERROR;
}

ECode SelectionKeyImpl::GetInterestOps(
    /* [out] */ Integer& ops)
{
    ops = mInterest;
    return NOERROR;
}

ECode SelectionKeyImpl::SetInterestOps(
    /* [in] */ Integer ops)
{
    if (!mValid) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (0 == ops) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (nullptr == mChannel) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    Integer valid = 0;
    FAIL_RETURN(mChannel->ValidOps(valid));
    if (0 != (ops & ~valid)) {
        // A channel watched for what it cannot do is a mistake, not a wish.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mInterest = ops;
    return NOERROR;
}

ECode SelectionKeyImpl::GetReadyOps(
    /* [out] */ Integer& ops)
{
    ops = mReady;
    return NOERROR;
}

ECode SelectionKeyImpl::IsValid(
    /* [out] */ Boolean& valid)
{
    valid = mValid;
    return NOERROR;
}

ECode SelectionKeyImpl::Cancel()
{
    // What a cancelled key stood for is no longer watched, which is all that
    // is taken from it: java's cancel answers a key that no longer stands,
    // while what it was watched for and what was found stay readable from it
    // (FileLock and SelectionKey both keep their last answer).
    mValid = false;
    if (nullptr != mChannel) {
        std::lock_guard<std::mutex> held(TheRegistrationsLock());
        std::map<ISelectableChannel*, Selector*>& where = *TheRegistrations();
        auto it = where.find(mChannel.Get());
        if (it != where.end() && it->second == mOwner) {
            where.erase(it);
        }
    }
    return NOERROR;
}

ECode SelectionKeyImpl::GetAttachment(
    /* [out] */ AutoPtr<IInterface>& attachment)
{
    attachment = mAttach;
    return NOERROR;
}

ECode SelectionKeyImpl::SetAttachment(
    /* [in] */ IInterface* attachment)
{
    // What a caller hangs on its key is its own business; nothing is asked of
    // it, and giving nothing takes it off again.
    mAttach = attachment;
    return NOERROR;
}

ISelectableChannel* SelectionKeyImpl::Channel() const
{
    return mChannel.Get();
}

void SelectionKeyImpl::SetOwner(
    /* [in] */ Selector* owner)
{
    mOwner = owner;
}

void SelectionKeyImpl::SetReady(
    /* [in] */ Integer ready)
{
    mReady = mValid ? ready : 0;
}

Boolean SelectionKeyImpl::Watches() const
{
    return mValid && mInterest != 0 && mChannel != nullptr;
}

COMO_INTERFACE_IMPL_1(SelectionKeyImpl, SyncObject, ISelectionKey);

Integer Selector::CountOf(
    /* [in] */ Boolean onlyReady)
{
    Integer count = 0;
    for (size_t i = 0; i < mKeys.size(); i++) {
        if (!mKeys[i]->Watches()) {
            continue;
        }
        if (onlyReady) {
            Integer found = 0;
            mKeys[i]->GetReadyOps(found);
            if (0 == found) {
                continue;
            }
        }
        count++;
    }
    return count;
}

AutoPtr<ISelectionKey> Selector::KeyAt(
    /* [in] */ Integer index,
    /* [in] */ Boolean onlyReady)
{
    if (index < 0) {
        return nullptr;
    }
    Integer seen = 0;
    for (size_t i = 0; i < mKeys.size(); i++) {
        if (!mKeys[i]->Watches()) {
            continue;
        }
        if (onlyReady) {
            Integer found = 0;
            mKeys[i]->GetReadyOps(found);
            if (0 == found) {
                continue;
            }
        }
        if (seen == index) {
            return (ISelectionKey*)mKeys[i].Get();
        }
        seen++;
    }
    return nullptr;
}

Boolean Selector::Holds(
    /* [in] */ ISelectionKey* key,
    /* [in] */ Boolean onlyReady)
{
    if (nullptr == key) {
        return false;
    }
    for (size_t i = 0; i < mKeys.size(); i++) {
        if ((ISelectionKey*)mKeys[i].Get() != key || !mKeys[i]->Watches()) {
            continue;
        }
        if (!onlyReady) {
            return true;
        }
        Integer found = 0;
        mKeys[i]->GetReadyOps(found);
        return 0 != found;
    }
    return false;
}

void Selector::Deselect(
    /* [in] */ ISelectionKey* key)
{
    for (size_t i = 0; i < mKeys.size(); i++) {
        if ((ISelectionKey*)mKeys[i].Get() == key) {
            // What is taken out of the set of what was found ready is no
            // longer found ready; the key itself stands as it was.
            mKeys[i]->SetReady(0);
            return;
        }
    }
}


/**
 * The keys a selector holds, as a view and not a copy: what it answers is the
 * selector as it stands when it is asked. java's keys() and selectedKeys() are
 * views in the same way.
 */
class AKeySet
    : public SyncObject
    , public ISet
{
public:
    COMO_INTERFACE_DECL();

    AKeySet(
        /* [in] */ Selector* owner,
        /* [in] */ Boolean onlyReady)
        : mOwner(owner), mOnlyReady(onlyReady) {}

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = mOwner->CountOf(mOnlyReady);
        return NOERROR;
    }

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override
    {
        empty = (0 == mOwner->CountOf(mOnlyReady));
        return NOERROR;
    }

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = mOwner->Holds(ISelectionKey::Probe(obj), mOnlyReady);
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override
    {
        VALIDATE_NOT_NULL(objs);
        Integer size = mOwner->CountOf(mOnlyReady);
        Array<IInterface*> all(size);

        if (all.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (Integer i = 0; i < size; i++) {
            all.Set(i, (IInterface*)mOwner->KeyAt(i, mOnlyReady).Get());
        }
        *objs = new Array<IInterface*>(all);
        return NOERROR;
    }

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override
    {
        return ToArray(objs);
    }

    ECode Add(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* modified = nullptr) override
    {
        // What a selector holds is not for a caller to add to, which is what
        // java answers for its key sets as well.
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* modified = nullptr) override
    {
        if (!mOnlyReady) {
            // The set of what a selector holds cannot be taken from; the set
            // of what it found ready can, and taking a key out dereferences it.
            return E_UNSUPPORTED_OPERATION_EXCEPTION;
        }
        AutoPtr<ISelectionKey> key = ISelectionKey::Probe(obj);
        if (!mOwner->Holds(key.Get(), true)) {
            if (modified != nullptr) {
                *modified = false;
            }
            return NOERROR;
        }
        mOwner->Deselect(key.Get());
        if (modified != nullptr) {
            *modified = true;
        }
        return NOERROR;
    }

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Clear() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& result) override
    {
        result = false;
        if (nullptr == c) {
            return E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IIterator> it;
        FAIL_RETURN(c->GetIterator(it));
        Boolean hasNext = false;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> one;
            FAIL_RETURN(it->Next(one));
            if (!mOwner->Holds(ISelectionKey::Probe(one.Get()), mOnlyReady)) {
                return NOERROR;
            }
        }
        result = true;
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        // Two views of the same selector hold the same keys; nothing more is
        // claimed about equality here.
        result = (obj == (IInterface*)(ISet*)this);
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = (Long)mOwner->CountOf(mOnlyReady);
        return NOERROR;
    }

private:
    Selector* mOwner;
    Boolean mOnlyReady;
};

COMO_INTERFACE_IMPL_1(AKeySet, SyncObject, ISet);

/** A walk over the keys that stand when the walk begins. */
class AKeyIterator
    : public SyncObject
    , public IIterator
{
public:
    COMO_INTERFACE_DECL();

    AKeyIterator(
        /* [in] */ Selector* owner,
        /* [in] */ Boolean onlyReady)
        : mOwner(owner), mOnlyReady(onlyReady)
    {
        Integer size = owner->CountOf(onlyReady);
        for (Integer i = 0; i < size; i++) {
            AutoPtr<ISelectionKey> key = owner->KeyAt(i, onlyReady);
            if (key != nullptr) {
                mKeys.push_back(key);
            }
        }
    }

    ECode HasNext(
        /* [out] */ Boolean& result) override
    {
        result = (mWhere < (Integer)mKeys.size());
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        if (mWhere >= (Integer)mKeys.size()) {
            return E_NO_SUCH_ELEMENT_EXCEPTION;
        }
        object = (IInterface*)mKeys[mWhere].Get();
        mWhere++;
        return NOERROR;
    }

    ECode Remove() override
    {
        // A walk of a set that cannot be changed cannot change it either.
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

private:
    Selector* mOwner;
    Boolean mOnlyReady;
    std::vector<AutoPtr<ISelectionKey>> mKeys;
    Integer mWhere = 0;
};

COMO_INTERFACE_IMPL_1(AKeyIterator, SyncObject, IIterator);

ECode AKeySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new AKeyIterator(mOwner, mOnlyReady);
    return NOERROR;
}

COMO_OBJECT_IMPL(CSelector);

COMO_INTERFACE_IMPL_1(Selector, SyncObject, ISelector);

ECode Selector::Constructor()
{
    // The door a waiting look is woken through is a pair of descriptors of its
    // own: what is written at one end is what the look finds at the other. Both
    // ends are made not to wait, so that neither the waking nor the draining
    // can ever wait for the other.
    int ends[2] = {-1, -1};
    if (pipe(ends) < 0) {
        return E_IO_EXCEPTION;
    }
    for (int i = 0; i < 2; i++) {
        Integer flags = fcntl(ends[i], F_GETFL);
        if (flags < 0 || fcntl(ends[i], F_SETFL, flags | O_NONBLOCK) < 0) {
            close(ends[0]);
            close(ends[1]);
            return E_IO_EXCEPTION;
        }
    }
    mWakeRead = ends[0];
    mWakeWrite = ends[1];
    // The reading end is wrapped once, since that is what the wait is told to
    // watch; the descriptor goes when the selector does.
    ECode ec = CFileDescriptor::New(mWakeRead, IID_IFileDescriptor, (IInterface**)&mDoor);
    if (FAILED(ec)) {
        close(ends[0]);
        close(ends[1]);
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

Selector::~Selector()
{
    // What stands is let go of with the keys themselves, and the door is let
    // go of here: a selector that is dropped without being closed must not
    // take its descriptors with it into nothing.
    if (mWakeRead >= 0) {
        close(mWakeRead);
        mWakeRead = -1;
    }
    if (mWakeWrite >= 0) {
        close(mWakeWrite);
        mWakeWrite = -1;
    }
}

ECode Selector::CheckOpen()
{
    if (!mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode Selector::Register(
    /* [in] */ ISelectableChannel* channel,
    /* [in] */ Integer ops,
    /* [out] */ AutoPtr<ISelectionKey>& key)
{
    key = nullptr;
    FAIL_RETURN(CheckOpen());
    if (nullptr == channel) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (0 == ops) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer valid = 0;
    FAIL_RETURN(channel->ValidOps(valid));
    if (0 != (ops & ~valid)) {
        // java's IllegalSelectorException / IllegalArgumentException: what a
        // channel cannot do is not something a selector watches it for.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Boolean blocking = true;
    FAIL_RETURN(channel->IsBlocking(blocking));
    if (blocking) {
        // java's IllegalBlockingModeException: a channel that waits decides
        // for itself when asked, and a multiplexer decides that for it.
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    // One selector watches a channel at a time (java's IllegalSelectorException);
    // the same selector asked again is the same key, watched for what is asked
    // now rather than a second key over the same channel.
    {
        std::lock_guard<std::mutex> held(TheRegistrationsLock());
        std::map<ISelectableChannel*, Selector*>& where = *TheRegistrations();
        auto it = where.find(channel);
        if (it != where.end()) {
            if (it->second != this) {
                return E_ILLEGAL_STATE_EXCEPTION;
            }
            for (size_t i = 0; i < mKeys.size(); i++) {
                if (mKeys[i]->Channel() == channel && mKeys[i]->Watches()) {
                    FAIL_RETURN(mKeys[i]->SetInterestOps(ops));
                    key = (ISelectionKey*)mKeys[i].Get();
                    return NOERROR;
                }
            }
        }
        where[channel] = this;
    }

    AutoPtr<SelectionKeyImpl> made = new SelectionKeyImpl();
    FAIL_RETURN(made->Constructor(channel, ops));
    made->SetOwner(this);
    mKeys.push_back(made);
    key = (ISelectionKey*)made.Get();
    return NOERROR;
}

ECode Selector::Select(
    /* [in] */ Long timeoutMillis,
    /* [out] */ Integer& ready)
{
    ready = 0;
    FAIL_RETURN(CheckOpen());

    // What stands is asked first, and what was found ready last time is let go
    // of: a look answers what is ready now, not what was ready before.
    std::vector<AutoPtr<SelectionKeyImpl>> watched;
    for (size_t i = 0; i < mKeys.size(); i++) {
        AutoPtr<SelectionKeyImpl>& one = mKeys[i];
        if (one->Watches()) {
            one->SetReady(0);
            watched.push_back(one);
        }
    }
    if (watched.empty()) {
        // Nothing is watched: there is nothing to wait for, so a look that was
        // asked to wait answers at once - java answers 0 as well.
        return NOERROR;
    }

    Integer count = (Integer)watched.size();
    // One more place than keys: the door is watched with them, so that a look
    // that was asked to wait can be ended from another thread.
    Array<IStructPollfd*> fds(count + 1);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<ISelectableChannel> channel;
        FAIL_RETURN(watched[i]->GetChannel(channel));
        AutoPtr<IFileDescriptor> fd;
        FAIL_RETURN(channel->GetFileDescriptor(fd));
        Integer interest = 0;
        FAIL_RETURN(watched[i]->GetInterestOps(interest));
        Short events = 0;
        if (0 != (interest & (ISelectableChannel::OP_READ | ISelectableChannel::OP_ACCEPT))) {
            events = (Short)(events | POLLIN);
        }
        if (0 != (interest & ISelectableChannel::OP_WRITE)) {
            events = (Short)(events | POLLOUT);
        }
        if (0 != (interest & ISelectableChannel::OP_CONNECT)) {
            // A connection being made is finished when the socket may be
            // written to, which is how the system says it.
            events = (Short)(events | POLLOUT);
        }
        AutoPtr<IStructPollfd> pollFd;
        ECode ec = CStructPollfd::New(fd, events, 0, IID_IStructPollfd, (IInterface**)&pollFd);
        if (FAILED(ec)) {
            return E_IO_EXCEPTION;
        }
        FAIL_RETURN(fds.Set(i, pollFd));
    }
    {
        AutoPtr<IStructPollfd> door;
        ECode ec = CStructPollfd::New(mDoor, (Short)POLLIN, 0, IID_IStructPollfd,
                                      (IInterface**)&door);
        if (FAILED(ec)) {
            return E_IO_EXCEPTION;
        }
        FAIL_RETURN(fds.Set(count, door));
    }

    Long asking = timeoutMillis;
    if (asking > 0x7FFFFFFF) {
        asking = 0x7FFFFFFF;
    }
    Integer polled = 0;
    ECode ec = Libcore::GetOs()->Poll(fds, (Integer)asking, &polled);
    if (FAILED(ec)) {
        // What the system answers when it was woken by a signal is no news
        // about any channel: the look is answered as one that found nothing.
        return NOERROR;
    }

    // What was written at the door is taken out of it here, so that the next
    // look waits again rather than finding the waking still there.
    {
        Short door = 0;
        FAIL_RETURN(fds[count]->GetRevents(&door));
        if (0 != (door & POLLIN)) {
            char spilled[64];
            while (read(mWakeRead, spilled, sizeof(spilled)) > 0) {
                // What was written at the door is nothing a caller reads: it
                // is the waking itself that was wanted.
            }
        }
    }

    for (Integer i = 0; i < count; i++) {
        Short revents = 0;
        FAIL_RETURN(fds[i]->GetRevents(&revents));
        Integer interest = 0;
        FAIL_RETURN(watched[i]->GetInterestOps(interest));
        Integer found = 0;
        // A channel watched for taking a connection is found ready for that;
        // one watched for reading is found ready for reading. What the system
        // says stands either way (a hang-up is news for a reading channel).
        Boolean waiting = (0 != (interest & ISelectableChannel::OP_ACCEPT));
        if (0 != (revents & POLLIN)) {
            found |= waiting ? ISelectableChannel::OP_ACCEPT : ISelectableChannel::OP_READ;
        }
        if (0 != (revents & POLLOUT)) {
            if (0 != (interest & ISelectableChannel::OP_WRITE)) {
                found |= ISelectableChannel::OP_WRITE;
            }
            if (0 != (interest & ISelectableChannel::OP_CONNECT)) {
                found |= ISelectableChannel::OP_CONNECT;
            }
        }
        if (0 != (revents & (POLLERR | POLLHUP | POLLNVAL))) {
            if (0 != (interest & (ISelectableChannel::OP_READ | ISelectableChannel::OP_ACCEPT))) {
                found |= waiting ? ISelectableChannel::OP_ACCEPT : ISelectableChannel::OP_READ;
            }
            else if (0 != (interest & ISelectableChannel::OP_WRITE)) {
                found |= ISelectableChannel::OP_WRITE;
            }
        }
        watched[i]->SetReady(found);
        if (0 != found) {
            ready++;
        }
    }
    return NOERROR;
}

ECode Selector::GetKeys(
    /* [out] */ AutoPtr<ISet>& keys)
{
    keys = nullptr;
    FAIL_RETURN(CheckOpen());
    // A view and not a copy: what it answers is this selector as it stands
    // when it is asked, which is what java's keys() is.
    keys = new AKeySet(this, false);
    return NOERROR;
}

ECode Selector::GetSelectedKeys(
    /* [out] */ AutoPtr<ISet>& keys)
{
    keys = nullptr;
    FAIL_RETURN(CheckOpen());
    keys = new AKeySet(this, true);
    return NOERROR;
}

ECode Selector::GetKeyCount(
    /* [out] */ Integer& count)
{
    count = 0;
    for (size_t i = 0; i < mKeys.size(); i++) {
        if (mKeys[i]->Watches()) {
            count++;
        }
    }
    return NOERROR;
}

ECode Selector::GetKey(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<ISelectionKey>& key)
{
    key = nullptr;
    if (index < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer seen = 0;
    for (size_t i = 0; i < mKeys.size(); i++) {
        if (!mKeys[i]->Watches()) {
            continue;
        }
        if (seen == index) {
            key = (ISelectionKey*)mKeys[i].Get();
            return NOERROR;
        }
        seen++;
    }
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode Selector::GetSelectedKeyCount(
    /* [out] */ Integer& count)
{
    count = 0;
    for (size_t i = 0; i < mKeys.size(); i++) {
        Integer found = 0;
        if (mKeys[i]->Watches()) {
            mKeys[i]->GetReadyOps(found);
        }
        if (0 != found) {
            count++;
        }
    }
    return NOERROR;
}

ECode Selector::GetSelectedKey(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<ISelectionKey>& key)
{
    key = nullptr;
    if (index < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer seen = 0;
    for (size_t i = 0; i < mKeys.size(); i++) {
        Integer found = 0;
        if (mKeys[i]->Watches()) {
            mKeys[i]->GetReadyOps(found);
        }
        if (0 == found) {
            continue;
        }
        if (seen == index) {
            key = (ISelectionKey*)mKeys[i].Get();
            return NOERROR;
        }
        seen++;
    }
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode Selector::Wakeup()
{
    if (mWakeWrite < 0) {
        return NOERROR;
    }
    // One byte at the door: what the waiting look finds, and what it takes out
    // again before it answers. A door that is already full is a look that has
    // already been woken, which is what it was asked for.
    char one = 'w';
    ssize_t wrote = write(mWakeWrite, &one, 1);
    (void)wrote;
    return NOERROR;
}

ECode Selector::Close()
{
    if (!mOpen) {
        return NOERROR;
    }
    mOpen = false;
    // Every key stops standing, the way java's selector lets go of what it
    // holds when it is closed, and every channel it watched is free again.
    {
        std::lock_guard<std::mutex> held(TheRegistrationsLock());
        std::map<ISelectableChannel*, Selector*>& where = *TheRegistrations();
        for (auto it = where.begin(); it != where.end(); ) {
            if (it->second == this) {
                it = where.erase(it);
            }
            else {
                ++it;
            }
        }
    }
    for (size_t i = 0; i < mKeys.size(); i++) {
        mKeys[i]->Cancel();
    }
    mKeys.clear();
    // The door goes with the selector: a look that is waiting on it finds the
    // descriptor standing no more and answers.
    if (mWakeRead >= 0) {
        close(mWakeRead);
        mWakeRead = -1;
    }
    if (mWakeWrite >= 0) {
        close(mWakeWrite);
        mWakeWrite = -1;
    }
    return NOERROR;
}

ECode Selector::IsOpen(
    /* [out] */ Boolean& open)
{
    open = mOpen;
    return NOERROR;
}

}  // namespace io
}  // namespace como
