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

#ifndef __COMO_IO_DATAOUTPUTSTREAM_H__
#define __COMO_IO_DATAOUTPUTSTREAM_H__

#include "como/io/FilterOutputStream.h"
#include "como/io/OutputStream.h"
#include "como.io.IDataOutput.h"
#include "como.io.IDataOutputStream.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.DataOutputStream: it writes the primitive
 * types as a portable byte sequence, most significant byte first, so that
 * DataInputStream can read back exactly what was written.
 *
 * The byte oriented Write() pair is overridden purely to keep the written
 * counter in step; the bytes themselves take the same path through the
 * underlying stream as FilterOutputStream would have used.
 */
class DataOutputStream
    : public FilterOutputStream
    , public IDataOutputStream
    , public IDataOutput
{
public:
    COMO_INTERFACE_DECL();

    /**
     * FilterOutputStream has no default constructor, but the COMO object
     * factory needs one to instantiate a coclass before Constructor() runs.
     */
    inline DataOutputStream()
        : FilterOutputStream(nullptr)
    {}

    // `out` is a CDL keyword, so the parameter is named outputStream to keep
    // the C++ declaration and the coclass definition in step.
    ECode Constructor(
        /* [in] */ IOutputStream* outputStream);

    ECode Write(
        /* [in] */ Integer byte) override;

    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode WriteBoolean(
        /* [in] */ Boolean value) override;

    ECode WriteByte(
        /* [in] */ Integer value) override;

    ECode WriteShort(
        /* [in] */ Integer value) override;

    ECode WriteChar(
        /* [in] */ Integer value) override;

    ECode WriteInt(
        /* [in] */ Integer value) override;

    ECode WriteLong(
        /* [in] */ Long value) override;

    ECode WriteFloat(
        /* [in] */ Float value) override;

    ECode WriteDouble(
        /* [in] */ Double value) override;

    ECode WriteBytes(
        /* [in] */ const String& s) override;

    ECode WriteChars(
        /* [in] */ const String& s) override;

    ECode WriteUTF(
        /* [in] */ const String& s) override;

    ECode Size(
        /* [out] */ Integer& size) override;

    // Write(Array<Byte>) is inherited; the declarations above would otherwise
    // hide it.
    using FilterOutputStream::Write;

private:
    /**
     * Raises the written counter, saturating at the largest positive Integer
     * instead of wrapping negative, which is what the original does.
     */
    void IncCount(
        /* [in] */ Integer value);

    /**
     * Encodes s as modified UTF-8 into a freshly allocated array whose first
     * two bytes already hold the length of the encoded form.
     */
    ECode EncodeUTF(
        /* [in] */ const String& s,
        /* [out] */ Array<Byte>& encoded);

protected:
    /**
     * The number of bytes written so far.
     */
    Integer mWritten = 0;

private:
    /**
     * Scratch space for WriteLong, kept across calls like the original.
     */
    Array<Byte> mWriteBuffer;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_DATAOUTPUTSTREAM_H__
