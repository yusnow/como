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

#include "como/io/charset/CharsetDecoderICU.h"
#include "como/io/charset/CoderResult.h"
#include "como/util/EmptyArray.h"
#include "como.core.IArrayHolder.h"
#include "como.io.IBuffer.h"
#include "libcore/icu/ICU.h"
#include "libcore/icu/NativeConverter.h"

using como::core::E_ASSERTION_ERROR;
using como::core::IArrayHolder;
using como::util::EmptyArray;
using libcore::icu::ICU;
using libcore::icu::NativeConverter;

namespace como {
namespace io {
namespace charset {

namespace {

/*
 * How many bytes (or chars) a malformed or unmappable result says it covers.
 * It is what ICU counted, and ICU always counts at least one of them when it
 * reports one - but a count of none would make the result itself none, and the
 * caller reads the result straight away instead of asking whether it is there.
 */
Integer InvalidLength(
    /* [in] */ Integer counted)
{
    return (counted > 0) ? counted : 1;
}

} // anonymous namespace

CharsetDecoderICU::~CharsetDecoderICU()
{
    NativeConverter::CloseConverter(mConverterHandle);
}

ECode CharsetDecoderICU::NewInstance(
    /* [in] */ ICharset* cs,
    /* [in] */ const String& icuCanonicalName,
    /* [out] */ ICharsetDecoder** decoder)
{
    VALIDATE_NOT_NULL(decoder);

    HANDLE address;
    FAIL_RETURN(NativeConverter::OpenConverter(icuCanonicalName, &address));
    Float averageCharsPerByte = NativeConverter::GetAveCharsPerByte(address);
    AutoPtr<CharsetDecoderICU> result = new CharsetDecoderICU();
    result->Constructor(cs, averageCharsPerByte, address);
    result->UpdateCallback();
    *decoder = (ICharsetDecoder*)result.Get();
    REFCOUNT_ADD(*decoder);
    return NOERROR;
}

ECode CharsetDecoderICU::Constructor(
    /* [in] */ ICharset* cs,
    /* [in] */ Float averageCharsPerByte,
    /* [in] */ HANDLE address)
{
    FAIL_RETURN(CharsetDecoder::Constructor(cs, averageCharsPerByte, MAX_CHARS_PER_BYTE));
    mConverterHandle = address;
    return NOERROR;
}

void CharsetDecoderICU::ImplReplaceWith(
    /* [in] */ const String& newReplacement)
{
    UpdateCallback();
}

void CharsetDecoderICU::ImplOnMalformedInput(
    /* [in] */ ICodingErrorAction* newAction)
{
    UpdateCallback();
}

void CharsetDecoderICU::ImplOnUnmappableCharacter(
    /* [in] */ ICodingErrorAction* newAction)
{
    UpdateCallback();
}

void CharsetDecoderICU::UpdateCallback()
{
    NativeConverter::SetCallbackDecode(mConverterHandle, this);
}

void CharsetDecoderICU::ImplReset()
{
    NativeConverter::ResetByteToChar(mConverterHandle);
    mData[INPUT_OFFSET] = 0;
    mData[OUTPUT_OFFSET] = 0;
    mData[INVALID_BYTE_COUNT] = 0;
    mOutput.Clear();
    mInput.Clear();
    mAllocatedInput.Clear();
    mAllocatedOutput.Clear();
    mPendingNumber = 0;
    mPending.Clear();
    mInEnd = 0;
    mOutEnd = 0;
}

ECode CharsetDecoderICU::ImplFlush(
    /* [out] */ ICharBuffer* cb,
    /* [out] */ AutoPtr<ICoderResult>& result)
{
    mInput = EmptyArray::BYTE;
    mInEnd = 0;
    mData[INPUT_OFFSET] = 0;

    mData[OUTPUT_OFFSET] = GetArray(cb);
    mData[INVALID_BYTE_COUNT] = 0;

    Integer error;
    ECode ec = NativeConverter::Decode(mConverterHandle, mInput, mInEnd, mOutput, mOutEnd, mData,
                                       true, mPending, mPendingNumber, &error);
    if (FAILED(ec)) {
        SetPosition(cb);
        ImplReset();
        return ec;
    }

    // The Java version computes the result inside the try block and updates
    // the output buffer position in a finally block, so it happens on every
    // exit path. Keep the same ordering here.
    if (mPendingNumber > 0) {
        result = CoderResult::GetOVERFLOW();
    } else if (ICU::U_FAILURE(error)) {
        if (error == ICU::U_BUFFER_OVERFLOW_ERROR_) {
            result = CoderResult::GetOVERFLOW();
        } else if (error == ICU::U_TRUNCATED_CHAR_FOUND_) {
            if (mData[INVALID_BYTE_COUNT] > 0) {
                result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
            } else {
                result = CoderResult::GetUNDERFLOW();
            }
        } else {
            result = CoderResult::GetUNDERFLOW();
        }
    } else {
        result = CoderResult::GetUNDERFLOW();
    }

    SetPosition(cb);
    ImplReset();
    return NOERROR;
}

ECode CharsetDecoderICU::DecodeLoop(
    /* [in] */ IByteBuffer* bb,
    /* [out] */ ICharBuffer* cb,
    /* [in] */ Boolean endOfInput,
    /* [out] */ AutoPtr<ICoderResult>& result)
{
    // What was decoded last time but did not fit in the caller's buffer is
    // delivered first: the input it came from has already been read.
    if (mPendingNumber > 0) {
        Integer room = 0;
        IBuffer::Probe(cb)->Remaining(room);
        Integer take = (room < mPendingNumber) ? room : mPendingNumber;
        if (take > 0) {
            ECode put = cb->Put(mPending, 0, take);
            if (FAILED(put)) {
                return put;
            }
            for (Integer i = take;  i < mPendingNumber;  i++) {
                mPending[i - take] = mPending[i];
            }
            mPendingNumber -= take;
        }
        if (mPendingNumber > 0) {
            // The buffer is full, and no input was read this time.
            result = CoderResult::GetOVERFLOW();
            return NOERROR;
        }
    }

    Boolean hasRemaining = false;
    if (IBuffer::Probe(bb)->HasRemaining(hasRemaining), !hasRemaining) {
        // Nothing left to read and no end of input declared: there is nothing
        // to ask. At the end of the input there may still be a sequence the
        // converter kept from an earlier call, and that one has to be flushed
        // out of it here - otherwise a half char at the end of a stream would
        // be dropped instead of reported (and replaced, in replace mode).
        if (!endOfInput) {
            result = CoderResult::GetUNDERFLOW();
            return NOERROR;
        }
    }

    mData[INPUT_OFFSET] = GetArray(bb);
    mData[OUTPUT_OFFSET] = GetArray(cb);

    // Room for what could not be delivered: at most one char per char of the
    // caller's buffer (each char is at most two code units).
    Integer pendingRoom = mOutEnd - mData[OUTPUT_OFFSET];
    if (pendingRoom < 0) {
        pendingRoom = 0;
    }
    if (mPending.IsNull() || mPending.GetLength() < pendingRoom) {
        mPending = Array<Char>(pendingRoom > 0 ? pendingRoom : 1);
    }

    Integer error;
    // ICU is told that this is the last of the input, so that a sequence it
    // could not finish is reported as truncated here instead of being kept for
    // a next call that is never coming.
    ECode ec = NativeConverter::Decode(mConverterHandle, mInput, mInEnd, mOutput, mOutEnd, mData,
                                       endOfInput, mPending, mPendingNumber, &error);
    if (FAILED(ec)) {
        SetPosition(bb);
        SetPosition(cb);
        return ec;
    }

    // Both buffer positions must be updated on *every* exit path. The Java
    // implementation does this in a finally block; missing it here makes the
    // decoder report OVERFLOW while the output buffer looks untouched.
    if (ICU::U_FAILURE(error)) {
        if (error == ICU::U_BUFFER_OVERFLOW_ERROR_) {
            result = CoderResult::GetOVERFLOW();
        } else if (error == ICU::U_INVALID_CHAR_FOUND_) {
            result = CoderResult::UnmappableForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
        } else if (error == ICU::U_ILLEGAL_CHAR_FOUND_) {
            result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
        } else if (error == ICU::U_TRUNCATED_CHAR_FOUND_) {
            // What is left is the beginning of a sequence that the end of the
            // input says will never be finished.
            result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
        } else {
            SetPosition(bb);
            SetPosition(cb);
            return E_ASSERTION_ERROR;
        }
    } else {
        result = CoderResult::GetUNDERFLOW();
    }

    SetPosition(bb);
    SetPosition(cb);
    return NOERROR;
}

Integer CharsetDecoderICU::GetArray(
    /* [in] */ ICharBuffer* cb)
{
    IBuffer* b = IBuffer::Probe(cb);
    Boolean hasArray;
    if (cb->HasArray(hasArray), hasArray) {
        AutoPtr<IArrayHolder> holder;
        b->GetArray(holder);
        holder->GetArray(&mOutput);
        Integer offset, lim, pos;
        b->GetArrayOffset(offset);
        b->GetLimit(lim);
        b->GetPosition(pos);
        mOutEnd = offset + lim;
        return offset + pos;
    } else {
        b->Remaining(mOutEnd);
        if (mAllocatedOutput.IsNull() || mOutEnd > mAllocatedOutput.GetLength()) {
            mAllocatedOutput = Array<Char>(mOutEnd);
        }
        mOutput = mAllocatedOutput;
        return 0;
    }
}

Integer CharsetDecoderICU::GetArray(
    /* [in] */ IByteBuffer* bb)
{
    IBuffer* b = IBuffer::Probe(bb);
    Boolean hasArray;
    if (bb->HasArray(hasArray), hasArray) {
        AutoPtr<IArrayHolder> holder;
        b->GetArray(holder);
        holder->GetArray(&mInput);
        Integer offset, lim, pos;
        b->GetArrayOffset(offset);
        b->GetLimit(lim);
        b->GetPosition(pos);
        mInEnd = offset + lim;
        return offset + pos;
    } else {
        b->Remaining(mInEnd);
        if (mAllocatedInput.IsNull() || mInEnd > mAllocatedInput.GetLength()) {
            mAllocatedInput = Array<Byte>(mInEnd);
        }
        Integer pos;
        b->GetPosition(pos);
        bb->Get(mAllocatedInput, 0, mInEnd);
        b->SetPosition(pos);
        mInput = mAllocatedInput;
        return 0;
    }
}

void CharsetDecoderICU::SetPosition(
    /* [in] */ ICharBuffer* cb)
{
    IBuffer* b = IBuffer::Probe(cb);
    Boolean hasArray;
    if (cb->HasArray(hasArray), hasArray) {
        Integer pos;
        b->GetPosition(pos);
        b->SetPosition(pos + mData[OUTPUT_OFFSET]);
    } else {
        cb->Put(mOutput, 0, mData[OUTPUT_OFFSET]);
    }
    mOutput.Clear();
}

void CharsetDecoderICU::SetPosition(
    /* [in] */ IByteBuffer* bb)
{
    IBuffer* b = IBuffer::Probe(bb);
    Integer pos;
    b->GetPosition(pos);
    b->SetPosition(pos + mData[INPUT_OFFSET]);
    mInput.Clear();
}

}  // namespace charset
}  // namespace io
}  // namespace como
