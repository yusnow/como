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

#ifndef __COMO_IO_DATAINPUTSTREAM_H__
#define __COMO_IO_DATAINPUTSTREAM_H__

#include "como/io/FilterInputStream.h"
#include "como/io/InputStream.h"
#include "como.io.IDataInput.h"
#include "como.io.IDataInputStream.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.DataInputStream: it reads back the portable
 * byte sequence produced by DataOutputStream, most significant byte first.
 *
 * Every value is assembled from the underlying stream a byte at a time, so
 * anything that reaches end of stream part way through a value fails with
 * E_EOF_EXCEPTION rather than handing back a half read result.
 *
 * The deprecated readLine() of the original is deliberately left out; it is
 * not part of IDataInput either.
 */
class DataInputStream
    : public FilterInputStream
    , public IDataInputStream
    , public IDataInput
{
public:
    COMO_INTERFACE_DECL();

    /**
     * FilterInputStream has no default constructor, but the COMO object
     * factory needs one to instantiate a coclass before Constructor() runs.
     */
    inline DataInputStream()
        : FilterInputStream(nullptr)
    {}

    // `in` is a CDL keyword, so the parameter is named inputStream to keep
    // the C++ declaration and the coclass definition in step.
    ECode Constructor(
        /* [in] */ IInputStream* inputStream);

    ECode ReadFully(
        /* [out] */ Array<Byte>& buffer) override;

    ECode ReadFully(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode SkipBytes(
        /* [in] */ Integer count,
        /* [out] */ Integer& number) override;

    ECode ReadBoolean(
        /* [out] */ Boolean& value) override;

    ECode ReadByte(
        /* [out] */ Byte& value) override;

    ECode ReadUnsignedByte(
        /* [out] */ Integer& value) override;

    ECode ReadShort(
        /* [out] */ Short& value) override;

    ECode ReadUnsignedShort(
        /* [out] */ Integer& value) override;

    ECode ReadChar(
        /* [out] */ Char& value) override;

    ECode ReadInt(
        /* [out] */ Integer& value) override;

    ECode ReadLong(
        /* [out] */ Long& value) override;

    ECode ReadFloat(
        /* [out] */ Float& value) override;

    ECode ReadDouble(
        /* [out] */ Double& value) override;

    ECode ReadUTF(
        /* [out] */ String& value) override;

private:
    /**
     * Scratch space for ReadLong, kept across calls like the original.
     */
    Array<Byte> mReadBuffer;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_DATAINPUTSTREAM_H__
