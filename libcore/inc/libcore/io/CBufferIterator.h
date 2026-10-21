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

#ifndef LIBCORE_IO_CBUFFERITERATOR_H_
#define LIBCORE_IO_CBUFFERITERATOR_H_

#include "libcore/io/NioBufferIterator.h"
#include "_libcore_io_CBufferIterator.h"

namespace libcore {
namespace io {

/**
 * The coclass face of the reading that goes over a body of bytes, the
 * counterpart of libcore.io.BufferIterator, see libcore/luni
 * libcore/io/BufferIterator.java.
 *
 * The reading itself is the one NioBufferIterator makes - it walks the bytes
 * from the address it was given and takes the places of a number either as
 * they lie in memory or the other way round - and this class is what lets a
 * caller make it through metadata rather than through a friend.
 */
Coclass(CBufferIterator), public NioBufferIterator
{
public:
    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace libcore

#endif  // LIBCORE_IO_CBUFFERITERATOR_H_
