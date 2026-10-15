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

#include "coredef.h"
#include "como/util/AbstractQueue.h"
#include "como.util.IIterator.h"
#include <comolog.h>

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(AbstractQueue, AbstractCollection, IQueue);

/**
 * What these four answer is what the queue itself answered: Add stands on
 * Offer, Remove on Poll, Element on Peek and Clear on Poll, and an error that
 * one of those raised is answered back rather than made into something of
 * this class' own. java's AbstractQueue does the same - its add throws the
 * NullPointerException that offer threw, it does not make it an
 * IllegalStateException of its own.
 *
 * So the answer that Offer wrote has to be read, and what it answered has to
 * be asked: reading a flag that was never written - which is what this used to
 * do, throwing away the ECode - answers whatever stood in memory, and "it went
 * in" most often, for a null handle that the queue refused outright.
 */
ECode AbstractQueue::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    Boolean result = false;
    FAIL_RETURN(Offer(e, &result));
    if (result) {
        if (nullptr != changed)
            *changed = result;
        return NOERROR;
    }
    Logger::E("AbstractQueue", "Queue full");
    return como::core::E_ILLEGAL_STATE_EXCEPTION;
}

ECode AbstractQueue::Remove(
    /* [out] */ IInterface** head)
{
    AutoPtr<IInterface> x;
    FAIL_RETURN(Poll(x));
    if (nullptr != x) {
        if (nullptr != head) {
            x.MoveTo(head);
        }
        return NOERROR;
    }
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode AbstractQueue::Element(
    /* [out] */ AutoPtr<IInterface>& head)
{
    FAIL_RETURN(Peek(head));
    if (nullptr != head) {
        return NOERROR;
    }
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode AbstractQueue::Clear()
{
    AutoPtr<IInterface> x;
    while (true) {
        // The same as the two above: what Poll answered is answered back, and
        // taking out stops when there is nothing more to take out.
        FAIL_RETURN(Poll(x));
        if (nullptr == x) {
            return NOERROR;
        }
        x = nullptr;
    }
}

ECode AbstractQueue::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if (c == (ICollection*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Boolean modified = false;
    FOR_EACH(IInterface*, e, , c)
    {
        Boolean result;
        FAIL_RETURN(Add(e, &result));
        if (result) {
            modified = true;
        }
    }
    END_FOR_EACH()
    if (nullptr != changed) {
        *changed = modified;
    }
    return NOERROR;
}

}  // namespace util
}  // namespace como
