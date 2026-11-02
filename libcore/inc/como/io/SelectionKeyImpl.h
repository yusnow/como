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

#ifndef COMO_IO_SELECTIONKEYIMPL_H_
#define COMO_IO_SELECTIONKEYIMPL_H_

#include "como/core/SyncObject.h"
#include "como.io.channels.ISelectionKey.h"
#include "como.io.channels.ISelectableChannel.h"

namespace como {
namespace io {

class Selector;

using como::core::SyncObject;
using como::io::channels::ISelectableChannel;
using como::io::channels::ISelectionKey;

/**
 * One channel as a selector watches it. What a caller sees of it is the
 * questions of ISelectionKey; what only the selector says to it is what it was
 * found ready for, which is the selector's own finding and nobody else's to
 * state.
 */
class SelectionKeyImpl
    : public SyncObject
    , public ISelectionKey
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ISelectableChannel* channel,
        /* [in] */ Integer interest);

    ECode GetChannel(
        /* [out] */ AutoPtr<ISelectableChannel>& channel) override;

    ECode GetInterestOps(
        /* [out] */ Integer& ops) override;

    ECode SetInterestOps(
        /* [in] */ Integer ops) override;

    ECode GetReadyOps(
        /* [out] */ Integer& ops) override;

    ECode IsValid(
        /* [out] */ Boolean& valid) override;

    ECode Cancel() override;

    ECode GetAttachment(
        /* [out] */ AutoPtr<IInterface>& attachment) override;

    ECode SetAttachment(
        /* [in] */ IInterface* attachment) override;

    /** Says what this channel was found ready for, which is the selector's
     * finding and not one of the questions above. */
    void SetReady(
        /* [in] */ Integer ready);

    /** Whether this key is one the selector still holds and watches. */
    Boolean Watches() const;

    /** The channel this key watches, which is how a selector tells its own
     * keys apart when a channel is registered again. */
    ISelectableChannel* Channel() const;

    /** The selector this key belongs to, which is what it tells when it is
     * cancelled and the channel is free to be watched elsewhere. */
    void SetOwner(
        /* [in] */ Selector* owner);

private:
    AutoPtr<ISelectableChannel> mChannel;
    Integer mInterest = 0;
    Integer mReady = 0;
    Boolean mValid = true;
    AutoPtr<IInterface> mAttach;
    Selector* mOwner = nullptr;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_SELECTIONKEYIMPL_H_
