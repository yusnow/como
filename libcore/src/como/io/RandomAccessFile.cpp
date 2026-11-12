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

#include "como/io/RandomAccessFile.h"
#include "como/io/CByteArrayInputStream.h"
#include "como/io/CByteArrayOutputStream.h"
#include "como/io/CDataInputStream.h"
#include "como/io/CDataOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IDataInputStream.h"
#include "como.io.IDataOutputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como/core/AutoLock.h"
#include <errno.h>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_OUT_OF_MEMORY_ERROR;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_EOF_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(RandomAccessFile, SyncObject, IRandomAccessFile, ICloseable);

ECode RandomAccessFile::Constructor(
    /* [in] */ const String& path,
    /* [in] */ const String& mode)
{
    if (path.IsNull() || mode.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer flags = 0;
    if (mode.Equals(String("r"))) {
        flags = O_RDONLY;
        mWritable = false;
    }
    else if (mode.Equals(String("rw"))) {
        // What is opened to be written is made when it does not stand there,
        // which is what java does with this mode as well.
        flags = O_RDWR | O_CREAT;
        mWritable = true;
    }
    else {
        // What is neither of the two modes is not a mode.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer fd = ::open(path.string(), flags | O_CLOEXEC, 0666);
    if (fd < 0) {
        return E_IO_EXCEPTION;
    }
    mFd = fd;
    mPointer = 0;
    return NOERROR;
}

ECode RandomAccessFile::EnsureOpen()
{
    if (mFd < 0) {
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode RandomAccessFile::EnsureWritable()
{
    if (!mWritable) {
        // What stands open to be read only does not take what is written to
        // it, which is what java answers with its "read only" mode as well.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode RandomAccessFile::Read(
    /* [out] */ Integer& value)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    value = -1;
    FAIL_RETURN(EnsureOpen());
    Byte one = 0;
    // What is read is read where the place says: the cursor of the process is
    // not moved, so another file on the same one is not disturbed.
    ssize_t got = ::pread(mFd, &one, 1, (off_t)mPointer);
    if (got < 0) {
        return E_IO_EXCEPTION;
    }
    if (got == 0) {
        return NOERROR;
    }
    mPointer++;
    value = (Integer)(one & 0xFF);
    return NOERROR;
}

ECode RandomAccessFile::Read(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    number = -1;
    FAIL_RETURN(EnsureOpen());
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    ssize_t got = ::pread(mFd, buffer.GetPayload() + offset, (size_t)size, (off_t)mPointer);
    if (got < 0) {
        return E_IO_EXCEPTION;
    }
    if (got == 0) {
        // The end stands where the place stands, and nothing is taken.
        return NOERROR;
    }
    mPointer += got;
    number = (Integer)got;
    return NOERROR;
}

ECode RandomAccessFile::ReadFully(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer got = 0;
    while (got < size) {
        Integer one = 0;
        // What is asked for whole is read whole or not answered at all: the
        // end coming first is its own answer, not a short read.
        ECode ec = Read(buffer, offset + got, size - got, one);
        if (FAILED(ec)) {
            return ec;
        }
        if (one < 0) {
            return E_EOF_EXCEPTION;
        }
        got += one;
    }
    return NOERROR;
}

ECode RandomAccessFile::Write(
    /* [in] */ Integer value)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(EnsureWritable());
    Byte one = (Byte)(value & 0xFF);
    ssize_t put = ::pwrite(mFd, &one, 1, (off_t)mPointer);
    if (put < 0) {
        return E_IO_EXCEPTION;
    }
    mPointer += put;
    return NOERROR;
}

ECode RandomAccessFile::Write(
    /* [in] */ const Array<Byte>& buffer)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Write(buffer, 0, (Integer)buffer.GetLength());
}

ECode RandomAccessFile::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(EnsureWritable());
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        return NOERROR;
    }
    ssize_t put = ::pwrite(mFd, buffer.GetPayload() + offset, (size_t)size, (off_t)mPointer);
    if (put < 0) {
        return E_IO_EXCEPTION;
    }
    mPointer += put;
    return NOERROR;
}

ECode RandomAccessFile::GetFilePointer(
    /* [out] */ Long& pointer)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    pointer = 0;
    FAIL_RETURN(EnsureOpen());
    pointer = mPointer;
    return NOERROR;
}

ECode RandomAccessFile::Seek(
    /* [in] */ Long pointer)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    if (pointer < 0) {
        // What stands before the start of the file is not a place in it.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // A place past the end is a place: what is read there is the end until
    // something is written there.
    mPointer = pointer;
    return NOERROR;
}

ECode RandomAccessFile::Length(
    /* [out] */ Long& length)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    length = 0;
    FAIL_RETURN(EnsureOpen());
    struct stat one;
    if (::fstat(mFd, &one) != 0) {
        return E_IO_EXCEPTION;
    }
    length = (Long)one.st_size;
    return NOERROR;
}

ECode RandomAccessFile::SetLength(
    /* [in] */ Long length)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(EnsureWritable());
    if (length < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // What is past the length given is cut away, and what is short of it is
    // filled with nothing, which is what truncating does.
    if (::ftruncate(mFd, (off_t)length) != 0) {
        return E_IO_EXCEPTION;
    }
    if (mPointer > length) {
        mPointer = length;
    }
    return NOERROR;
}

ECode RandomAccessFile::SkipBytes(
    /* [in] */ Integer count,
    /* [out] */ Integer& skipped)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    skipped = 0;
    FAIL_RETURN(EnsureOpen());
    if (count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Long length = 0;
    FAIL_RETURN(Length(length));
    // What is passed over stops at the end of the file: there is no place
    // past it that anything stands at.
    Long room = length - mPointer;
    if (room < 0) {
        room = 0;
    }
    Long moved = (count < room) ? (Long)count : room;
    mPointer += moved;
    skipped = (Integer)moved;
    return NOERROR;
}

ECode RandomAccessFile::ReadWhole(
    /* [in] */ Byte* out,
    /* [in] */ Integer count)
{
    if (count <= 0) {
        return NOERROR;
    }
    // The room is made once and filled as the run comes in: making it inside
    // the loop would ask the allocator for the rest of the run at every turn,
    // and each of those asks may itself come back with nothing.
    Array<Byte> room(count);
    if (room.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer got = 0;
    while (got < count) {
        Integer one = 0;
        ECode ec = Read(room, got, count - got, one);
        if (FAILED(ec)) {
            return ec;
        }
        if (one <= 0) {
            // What was asked for whole is not answered short: the end coming
            // first is its own answer.
            return E_EOF_EXCEPTION;
        }
        got += one;
    }
    for (Integer i = 0; i < count; i++) {
        out[i] = room[i];
    }
    return NOERROR;
}

ECode RandomAccessFile::WriteWhole(
    /* [in] */ const Byte* buffer,
    /* [in] */ Integer count)
{
    Array<Byte> room(count);
    if (room.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < count; i++) {
        room[i] = buffer[i];
    }
    return Write(room, 0, count);
}

ECode RandomAccessFile::ReadBoolean(
    /* [out] */ Boolean& value)
{
    Byte one = 0;
    FAIL_RETURN(ReadWhole(&one, 1));
    value = (one != 0);
    return NOERROR;
}

ECode RandomAccessFile::ReadByte(
    /* [out] */ Byte& value)
{
    return ReadWhole(&value, 1);
}

ECode RandomAccessFile::ReadUnsignedByte(
    /* [out] */ Integer& value)
{
    Byte one = 0;
    FAIL_RETURN(ReadWhole(&one, 1));
    value = (Integer)(one & 0xFF);
    return NOERROR;
}

ECode RandomAccessFile::ReadShort(
    /* [out] */ Short& value)
{
    Byte two[2] = {0, 0};
    FAIL_RETURN(ReadWhole(two, 2));
    value = (Short)(((Integer)(two[0] & 0xFF) << 8) | (two[1] & 0xFF));
    return NOERROR;
}

ECode RandomAccessFile::ReadUnsignedShort(
    /* [out] */ Integer& value)
{
    Byte two[2] = {0, 0};
    FAIL_RETURN(ReadWhole(two, 2));
    value = ((Integer)(two[0] & 0xFF) << 8) | (two[1] & 0xFF);
    return NOERROR;
}

ECode RandomAccessFile::ReadChar(
    /* [out] */ Char& value)
{
    Integer one = 0;
    FAIL_RETURN(ReadUnsignedShort(one));
    value = (Char)one;
    return NOERROR;
}

ECode RandomAccessFile::ReadInt(
    /* [out] */ Integer& value)
{
    Byte four[4] = {0, 0, 0, 0};
    FAIL_RETURN(ReadWhole(four, 4));
    value = ((Integer)(four[0] & 0xFF) << 24)
            | ((Integer)(four[1] & 0xFF) << 16)
            | ((Integer)(four[2] & 0xFF) << 8)
            | (Integer)(four[3] & 0xFF);
    return NOERROR;
}

ECode RandomAccessFile::ReadLong(
    /* [out] */ Long& value)
{
    Byte eight[8];
    FAIL_RETURN(ReadWhole(eight, 8));
    Long made = 0;
    for (Integer i = 0; i < 8; i++) {
        made = (made << 8) | (Long)(eight[i] & 0xFF);
    }
    value = made;
    return NOERROR;
}

ECode RandomAccessFile::ReadFloat(
    /* [out] */ Float& value)
{
    Integer bits = 0;
    FAIL_RETURN(ReadInt(bits));
    Float made = 0;
    // What stands in the file is the value's bytes and not its number: it is
    // taken back the way the same bytes are put into a float.
    memcpy(&made, &bits, sizeof(Float));
    value = made;
    return NOERROR;
}

ECode RandomAccessFile::ReadDouble(
    /* [out] */ Double& value)
{
    Long bits = 0;
    FAIL_RETURN(ReadLong(bits));
    Double made = 0;
    memcpy(&made, &bits, sizeof(Double));
    value = made;
    return NOERROR;
}

ECode RandomAccessFile::ReadUTF(
    /* [out] */ String& value)
{
    value = String();
    // What stands in the file is what a data input stream writes, so what is
    // read is handed to one: the modified UTF-8 of java is read by the stream
    // that already reads it.
    Integer taken = 0;
    FAIL_RETURN(ReadUnsignedShort(taken));
    Array<Byte> rest(taken);
    if (rest.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(ReadWhole(rest.GetPayload(), taken));
    Array<Byte> whole(taken + 2);
    if (whole.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    whole[0] = (Byte)((taken >> 8) & 0xFF);
    whole[1] = (Byte)(taken & 0xFF);
    for (Integer i = 0; i < taken; i++) {
        whole[i + 2] = rest[i];
    }
    AutoPtr<IInputStream> bytes;
    FAIL_RETURN(CByteArrayInputStream::New(whole, IID_IInputStream, (IInterface**)&bytes));
    AutoPtr<IDataInputStream> reading;
    FAIL_RETURN(CDataInputStream::New(bytes.Get(), IID_IDataInputStream, (IInterface**)&reading));
    return reading->ReadUTF(value);
}

ECode RandomAccessFile::WriteBoolean(
    /* [in] */ Boolean value)
{
    Byte one = value ? 1 : 0;
    return WriteWhole(&one, 1);
}

ECode RandomAccessFile::WriteByte(
    /* [in] */ Integer value)
{
    Byte one = (Byte)(value & 0xFF);
    return WriteWhole(&one, 1);
}

ECode RandomAccessFile::WriteShort(
    /* [in] */ Integer value)
{
    Byte two[2];
    two[0] = (Byte)((value >> 8) & 0xFF);
    two[1] = (Byte)(value & 0xFF);
    return WriteWhole(two, 2);
}

ECode RandomAccessFile::WriteChar(
    /* [in] */ Integer value)
{
    // What stands above the two bytes of a char is not written, which is what
    // java writes for one as well.
    return WriteShort(value);
}

ECode RandomAccessFile::WriteInt(
    /* [in] */ Integer value)
{
    Byte four[4];
    four[0] = (Byte)((value >> 24) & 0xFF);
    four[1] = (Byte)((value >> 16) & 0xFF);
    four[2] = (Byte)((value >> 8) & 0xFF);
    four[3] = (Byte)(value & 0xFF);
    return WriteWhole(four, 4);
}

ECode RandomAccessFile::WriteLong(
    /* [in] */ Long value)
{
    Byte eight[8];
    for (Integer i = 7; i >= 0; i--) {
        eight[i] = (Byte)(value & 0xFF);
        value = value >> 8;
    }
    return WriteWhole(eight, 8);
}

ECode RandomAccessFile::WriteFloat(
    /* [in] */ Float value)
{
    Integer bits = 0;
    memcpy(&bits, &value, sizeof(Float));
    return WriteInt(bits);
}

ECode RandomAccessFile::WriteDouble(
    /* [in] */ Double value)
{
    Long bits = 0;
    memcpy(&bits, &value, sizeof(Double));
    return WriteLong(bits);
}

ECode RandomAccessFile::WriteBytes(
    /* [in] */ const Array<Byte>& buffer)
{
    return Write(buffer, 0, (Integer)buffer.GetLength());
}

ECode RandomAccessFile::WriteChars(
    /* [in] */ const Array<Char>& buffer)
{
    Integer count = (Integer)buffer.GetLength();
    for (Integer i = 0; i < count; i++) {
        FAIL_RETURN(WriteChar((Integer)buffer[i]));
    }
    return NOERROR;
}

ECode RandomAccessFile::WriteUTF(
    /* [in] */ const String& value)
{
    if (value.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // What is written is the modified UTF-8 of java: a char of one, two or
    // three bytes, and a char of nothing of two; what stands above the two
    // bytes of a char is written as the pair of surrogates it is made of.
    // The IDataOutputStream of this tree does not answer WriteUTF, so it is
    // written here and read back by the IDataInputStream that does.
    Integer count = 0;
    Integer length = value.GetLength();
    for (Integer i = 0; i < length; i++) {
        Integer c = (Integer)value.GetChar(i);
        if (c > 0xFFFF) {
            count += 6;
        }
        else if (c == 0 || c > 0x7F) {
            count += (c > 0x7FF) ? 3 : 2;
        }
        else {
            count += 1;
        }
    }
    /**
     * The run of bytes goes in front of the text as two bytes of length, so a
     * run longer than 65535 of them cannot be written at all: java answers
     * UTFDataFormatException, and DataOutputStream::EncodeUTF in this tree
     * refuses it the same way. Writing it anyway hides the length behind the
     * low two bytes of it, and what is read back is not what was written.
     */
    if (count > 65535) {
        return E_UTF_DATA_FORMAT_EXCEPTION;
    }

    Array<Byte> made(count + 2);
    if (made.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    made[0] = (Byte)((count >> 8) & 0xFF);
    made[1] = (Byte)(count & 0xFF);
    Integer at = 2;
    for (Integer i = 0; i < length; i++) {
        Integer c = (Integer)value.GetChar(i);
        if (c > 0xFFFF) {
            Integer rest = c - 0x10000;
            Integer high = 0xD800 + (rest >> 10);
            Integer low = 0xDC00 + (rest & 0x3FF);
            made[at++] = (Byte)(0xE0 | (high >> 12));
            made[at++] = (Byte)(0x80 | ((high >> 6) & 0x3F));
            made[at++] = (Byte)(0x80 | (high & 0x3F));
            made[at++] = (Byte)(0xE0 | (low >> 12));
            made[at++] = (Byte)(0x80 | ((low >> 6) & 0x3F));
            made[at++] = (Byte)(0x80 | (low & 0x3F));
        }
        else if (c == 0 || c > 0x7F) {
            if (c > 0x7FF) {
                made[at++] = (Byte)(0xE0 | (c >> 12));
                made[at++] = (Byte)(0x80 | ((c >> 6) & 0x3F));
                made[at++] = (Byte)(0x80 | (c & 0x3F));
            }
            else {
                made[at++] = (Byte)(0xC0 | (c >> 6));
                made[at++] = (Byte)(0x80 | (c & 0x3F));
            }
        }
        else {
            made[at++] = (Byte)c;
        }
    }
    return WriteWhole(made.GetPayload(), (Integer)made.GetLength());
}

ECode RandomAccessFile::Close()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    if (mFd < 0) {
        return NOERROR;
    }
    ::close(mFd);
    mFd = -1;
    return NOERROR;
}

}  // namespace io
}  // namespace como
