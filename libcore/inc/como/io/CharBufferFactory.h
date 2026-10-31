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

#ifndef COMO_IO_CHARBUFFERFACTORY_H_
#define COMO_IO_CHARBUFFERFACTORY_H_

#include "como.io.ICharBuffer.h"
#include "como.io.ICharBufferFactory.h"
#include "como/core/SyncObject.h"
#include "como.core.ICharSequence.h"
#include <comosp.h>

using como::core::ICharSequence;

namespace como {
namespace io {

/**
 * What a caller outside this library makes a char buffer with. It is the
 * counterpart of ByteBufferFactory, and of the two static factories of
 * java.nio.CharBuffer (allocate and wrap), which a caller needs before it can
 * drive a decoder or an encoder step by step: those take the buffer they write
 * into from the caller.
 */
class COM_PUBLIC CharBufferFactory
    : public Object
    , public ICharBufferFactory
{
public:
    COMO_INTERFACE_DECL();

    static ECode Allocate(
        /* [in] */ Integer capacity,
        /* [out] */ ICharBuffer** buffer);

    static ECode Wrap(
        /* [in] */ const Array<Char>& array,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ ICharBuffer** buffer);

    static ECode Wrap(
        /* [in] */ const Array<Char>& array,
        /* [out] */ ICharBuffer** buffer);

    static ECode Wrap(
        /* [in] */ ICharSequence* csq,
        /* [in] */ Integer start,
        /* [in] */ Integer end,
        /* [out] */ ICharBuffer** buffer);

    static ECode Wrap(
        /* [in] */ ICharSequence* csq,
        /* [out] */ ICharBuffer** buffer);

    /*
     * The same two factories of java.nio.CharBuffer, as the interface a caller
     * with nothing but the metadata holds: what the statics above answer with a
     * raw handle, these answer into a held one.
     */
    ECode Allocate(
        /* [in] */ Integer capacity,
        /* [out] */ AutoPtr<ICharBuffer>& buffer) override;

    ECode Wrap(
        /* [in] */ const Array<Char>& array,
        /* [out] */ AutoPtr<ICharBuffer>& buffer) override;

    ECode Wrap(
        /* [in] */ const Array<Char>& array,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ AutoPtr<ICharBuffer>& buffer) override;

    ECode Wrap(
        /* [in] */ ICharSequence* text,
        /* [out] */ AutoPtr<ICharBuffer>& buffer) override;

    ECode Wrap(
        /* [in] */ ICharSequence* text,
        /* [in] */ Integer start,
        /* [in] */ Integer end,
        /* [out] */ AutoPtr<ICharBuffer>& buffer) override;

    CharBufferFactory() = default;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARBUFFERFACTORY_H_
