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

COMO_INTERFACE_IMPL_1(CharBufferFactory, Object, ICharBufferFactory);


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


ECode CharBufferFactory::Allocate(
    /* [in] */ Integer capacity,
    /* [out] */ AutoPtr<ICharBuffer>& buffer)
{
    return Allocate(capacity, (ICharBuffer**)&buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ const Array<Char>& array,
    /* [out] */ AutoPtr<ICharBuffer>& buffer)
{
    return Wrap(array, (ICharBuffer**)&buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ const Array<Char>& array,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ AutoPtr<ICharBuffer>& buffer)
{
    return Wrap(array, offset, length, (ICharBuffer**)&buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ ICharSequence* text,
    /* [out] */ AutoPtr<ICharBuffer>& buffer)
{
    return Wrap(text, (ICharBuffer**)&buffer);
}

ECode CharBufferFactory::Wrap(
    /* [in] */ ICharSequence* text,
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [out] */ AutoPtr<ICharBuffer>& buffer)
{
    return Wrap(text, start, end, (ICharBuffer**)&buffer);
}

}  // namespace io
}  // namespace como
