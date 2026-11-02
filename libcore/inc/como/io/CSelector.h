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

#ifndef COMO_IO_CSELECTOR_H_
#define COMO_IO_CSELECTOR_H_

#include <vector>
#include "como/core/SyncObject.h"
#include "como.io.channels.ISelector.h"
#include "como.util.ISet.h"
#include "como.io.channels.ISelectionKey.h"
#include "como.io.IFileDescriptor.h"
#include "como/io/SelectionKeyImpl.h"
#include "_como_io_CSelector.h"

namespace como {
namespace io {

using como::core::SyncObject;
using como::io::channels::ISelectableChannel;
using como::io::channels::ISelectionKey;
using como::io::channels::ISelector;
using como::io::channels::IID_ISelector;
using como::util::ISet;

/**
 * What watches many channels and answers which are ready, the counterpart of
 * java's Selector: it stands on the system's own waiting for many descriptors
 * at once (poll), asked with the interests of the keys it holds.
 *
 * What a key was found ready for is stated by this selector alone
 * (SelectionKeyImpl::SetReady); what a caller may change is the interest, and
 * that through the key's own question.
 */
class COM_PUBLIC Selector
    : public SyncObject
    , public ISelector
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Register(
        /* [in] */ ISelectableChannel* channel,
        /* [in] */ Integer ops,
        /* [out] */ AutoPtr<ISelectionKey>& key) override;

    ECode Select(
        /* [in] */ Long timeoutMillis,
        /* [out] */ Integer& ready) override;

    ECode GetKeys(
        /* [out] */ AutoPtr<ISet>& keys) override;

    ECode GetSelectedKeys(
        /* [out] */ AutoPtr<ISet>& keys) override;

    ECode GetKeyCount(
        /* [out] */ Integer& count) override;

    ECode GetKey(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<ISelectionKey>& key) override;

    ECode GetSelectedKeyCount(
        /* [out] */ Integer& count) override;

    ECode GetSelectedKey(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<ISelectionKey>& key) override;

    ECode Wakeup() override;

    ECode Close() override;

    ECode IsOpen(
        /* [out] */ Boolean& open) override;

    ~Selector();

    /** How many keys stand (the ones found ready, when only those are
     * asked), which is what the set of them answers as its size. */
    Integer CountOf(
        /* [in] */ Boolean onlyReady);

    /** The key at the place given among the ones that stand. */
    AutoPtr<ISelectionKey> KeyAt(
        /* [in] */ Integer index,
        /* [in] */ Boolean onlyReady);

    /** Whether the key given is one that stands (and one found ready, when
     * only those are asked). */
    Boolean Holds(
        /* [in] */ ISelectionKey* key,
        /* [in] */ Boolean onlyReady);

    /** Takes the key given out of what was found ready. */
    void Deselect(
        /* [in] */ ISelectionKey* key);

private:
    ECode CheckOpen();

    /** The keys that still stand, in the order they were registered. */
    std::vector<AutoPtr<SelectionKeyImpl>> mKeys;

    /** The two ends of the door a waiting look is woken through: what is
     * written at one end is what the look finds at the other. */
    Integer mWakeRead = -1;
    Integer mWakeWrite = -1;

    /** The reading end of the door, as the system is told about it. */
    AutoPtr<IFileDescriptor> mDoor;

    Boolean mOpen = true;
};

Coclass(CSelector), public Selector {
public:
    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CSELECTOR_H_
