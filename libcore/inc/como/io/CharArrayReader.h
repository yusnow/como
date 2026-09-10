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

#ifndef __COMO_IO_CHARARRAYREADER_H__
#define __COMO_IO_CHARARRAYREADER_H__

#include "como/io/Reader.h"
#include <comosp.h>

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.CharArrayReader: a character stream whose
 * source is a char array. The array is shared, not copied, exactly as Java
 * does, and closing the reader drops the reference.
 */
class CharArrayReader
    : public Reader
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const Array<Char>& buffer);

    ECode Constructor(
        /* [in] */ const Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer length);

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override;

    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

    ECode Mark(
        /* [in] */ Integer readAheadLimit) override;

    ECode Reset() override;

    ECode Close() override;

    using Reader::Read;

private:
    ECode EnsureOpen();

private:
    Array<Char> mBuf;
    Integer mPos = 0;
    Integer mMarkedPos = 0;
    Integer mCount = 0;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_CHARARRAYREADER_H__
