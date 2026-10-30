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

#include "como/io/CharBuffer.h"
#include "como/io/CharBufferFactory.h"

namespace como {
namespace io {

ECode CharBufferFactory::Allocate(
    /* [in] */ Integer capacity,
    /* [out] */ ICharBuffer** buffer)
{
    return CharBuffer::Allocate(capacity, buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ const Array<Char>& array,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ ICharBuffer** buffer)
{
    return CharBuffer::Wrap(array, offset, length, buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ const Array<Char>& array,
    /* [out] */ ICharBuffer** buffer)
{
    return CharBuffer::Wrap(array, buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ ICharSequence* csq,
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [out] */ ICharBuffer** buffer)
{
    return CharBuffer::Wrap(csq, start, end, buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ ICharSequence* csq,
    /* [out] */ ICharBuffer** buffer)
{
    return CharBuffer::Wrap(csq, buffer);
}

}  // namespace io
}  // namespace como
