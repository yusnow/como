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

#ifndef COMO_IO_BYTEBUFFERFACTORY_H_
#define COMO_IO_BYTEBUFFERFACTORY_H_

#include "como.io.IByteBuffer.h"
#include "como.io.IByteBufferFactory.h"
#include "como/core/SyncObject.h"
#include <comosp.h>

namespace como {
namespace io {

class COM_PUBLIC ByteBufferFactory
    : public Object
    , public IByteBufferFactory
{
public:
    COMO_INTERFACE_DECL();

    static ECode AllocateDirect(
        /* [in] */ Integer capacity,
        /* [out] */ IByteBuffer** buffer);

    static ECode Allocate(
        /* [in] */ Integer capacity,
        /* [out] */ IByteBuffer** buffer);

    static ECode Wrap(
        /* [in] */ const Array<Byte>& array,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ IByteBuffer** buffer);

    static ECode Wrap(
        /* [in] */ const Array<Byte>& array,
        /* [out] */ IByteBuffer** buffer);

    /*
     * The same factories as the interface a caller with nothing but the
     * metadata holds: what the statics above answer with a raw handle, these
     * answer into a held one.
     */
    ECode Allocate(
        /* [in] */ Integer capacity,
        /* [out] */ AutoPtr<IByteBuffer>& buffer) override;

    ECode AllocateDirect(
        /* [in] */ Integer capacity,
        /* [out] */ AutoPtr<IByteBuffer>& buffer) override;

    ECode Wrap(
        /* [in] */ const Array<Byte>& array,
        /* [out] */ AutoPtr<IByteBuffer>& buffer) override;

    ECode Wrap(
        /* [in] */ const Array<Byte>& array,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ AutoPtr<IByteBuffer>& buffer) override;

    ByteBufferFactory() = default;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_BYTEBUFFERFACTORY_H_
