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

#ifndef COMO_IO_RANDOMACCESSFILE_H_
#define COMO_IO_RANDOMACCESSFILE_H_

#include <mutex>
#include "como/core/SyncObject.h"
#include "como.io.ICloseable.h"
#include "como.io.IRandomAccessFile.h"

using como::core::SyncObject;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.RandomAccessFile: the bytes of a file read
 * and written where the caller says, with a place of its own that moves as
 * they are read and written.
 *
 * What is not here yet, told straight: the members that read and write whole
 * values of the primitive kinds (readInt, readUTF, writeDouble and the rest)
 * are the IDataInput/IDataOutput ones and are the next batch. What is here is
 * the byte-level floor they are written on.
 *
 * Reading and writing are done where the place says and not by moving a shared
 * cursor of the process, so a file read and written through one of these is not
 * disturbed by another that stands open on the same file.
 */
class COM_PUBLIC RandomAccessFile
    : public SyncObject
    , public IRandomAccessFile
    , public ICloseable
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Opens the file at the path given, to be read only when the mode is "r"
     * and to be read and written when it is "rw"; one opened to be written is
     * made when it does not stand there.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when the mode is not one of the
     * two, E_NULL_POINTER_EXCEPTION when the path is not there, and
     * E_IO_EXCEPTION when the file cannot be opened.
     */
    ECode Constructor(
        /* [in] */ const String& path,
        /* [in] */ const String& mode);

    ECode Read(
        /* [out] */ Integer& value) override;

    ECode Read(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode ReadFully(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode Write(
        /* [in] */ Integer value) override;

    ECode Write(
        /* [in] */ const Array<Byte>& buffer) override;

    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode GetFilePointer(
        /* [out] */ Long& pointer) override;

    ECode Seek(
        /* [in] */ Long pointer) override;

    ECode Length(
        /* [out] */ Long& length) override;

    ECode SetLength(
        /* [in] */ Long length) override;

    ECode SkipBytes(
        /* [in] */ Integer count,
        /* [out] */ Integer& skipped) override;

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
        /* [in] */ const Array<Byte>& buffer) override;

    ECode WriteChars(
        /* [in] */ const Array<Char>& buffer) override;

    ECode WriteUTF(
        /* [in] */ const String& value) override;

    ECode Close() override;

private:
    /** Whether the file is still open. */
    ECode EnsureOpen();

    /** Whether what goes through may change the file. */
    ECode EnsureWritable();

    /** Reads the number of bytes given or answers that the end came first. */
    ECode ReadWhole(
        /* [in] */ Byte* out,
        /* [in] */ Integer count);

    /** Writes the number of bytes given, all of them. */
    ECode WriteWhole(
        /* [in] */ const Byte* buffer,
        /* [in] */ Integer count);

    /** The descriptor of the file, or -1 when it is closed. */
    Integer mFd = -1;

    /** Where the reading and writing stand. */
    Long mPointer = 0;

    /** Whether the file was opened to be written as well as read. */
    Boolean mWritable = false;

    /** What the questions of one caller are asked under, so that a place and
     * what stands at it are read as one thing. It is taken again by the
     * questions that are written on top of others - reading a whole run is
     * reading, and passing bytes over is asking how long the file is. */
    mutable std::recursive_mutex mMutex;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_RANDOMACCESSFILE_H_
