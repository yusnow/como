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

#ifndef COMO_IO_CHARSET_CHARSETENCODER_H_
#define COMO_IO_CHARSET_CHARSETENCODER_H_

#include "como/core/SyncObject.h"
#include "como/io/charset/CodingErrorAction.h"
#include "como.core.ICharSequence.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetEncoder.h"
#include "como.io.charset.ICoderResult.h"

using como::core::ICharSequence;
using como::core::SyncObject;

namespace como {
namespace io {
namespace charset {

class COM_PUBLIC CharsetEncoder
    : public SyncObject
    , public ICharsetEncoder
{
public:
    COMO_INTERFACE_DECL();

    ECode GetCharset(
        /* [out] */ AutoPtr<ICharset>& cs) override;

    ECode GetReplacement(
        /* [out, callee] */ Array<Byte>** replacement) override;

    ECode ReplaceWith(
        /* [in] */ const Array<Byte>& newReplacement) override;

    ECode IsLegalReplacement(
        /* [in] */ const Array<Byte>& repl,
        /* [out] */ Boolean& isLegal) override;

    ECode GetMalformedInputAction(
        /* [out] */ AutoPtr<ICodingErrorAction>& action) override;

    ECode OnMalformedInput(
        /* [in] */ ICodingErrorAction* newAction) override;

    ECode GetUnmappableCharacterAction(
        /* [out] */ AutoPtr<ICodingErrorAction>& action) override;

    ECode OnUnmappableCharacter(
        /* [in] */ ICodingErrorAction* newAction) override;

    ECode GetAverageBytesPerChar(
        /* [out] */ Float& averageBytesPerChar) override;

    ECode GetMaxBytesPerChar(
        /* [out] */ Float& maxBytesPerChar) override;

    ECode Encode(
        /* [in] */ ICharBuffer* cb,
        /* [out] */ IByteBuffer* bb,
        /* [in] */ Boolean endOfInput,
        /* [out] */ AutoPtr<ICoderResult>& result) override;

    ECode Flush(
        /* [out] */ IByteBuffer* bb,
        /* [out] */ AutoPtr<ICoderResult>& result) override;

    ECode Reset() override;

    ECode Encode(
        /* [in] */ ICharBuffer* cb,
        /* [out] */ AutoPtr<IByteBuffer>& bb) override;

    ECode CanEncode(
        /* [in] */ Char c,
        /* [out] */ Boolean& result) override;

    ECode CanEncode(
        /* [in] */ ICharSequence* cs,
        /* [out] */ Boolean& result) override;

protected:
    ECode Constructor(
        /* [in] */ ICharset* cs,
        /* [in] */ Float averageBytesPerChar,
        /* [in] */ Float maxBytesPerChar,
        /* [in] */ const Array<Byte>& replacement);

    ECode Constructor(
        /* [in] */ ICharset* cs,
        /* [in] */ Float averageBytesPerChar,
        /* [in] */ Float maxBytesPerChar,
        /* [in] */ const Array<Byte>& replacement,
        /* [in] */ Boolean trusted);

    ECode Constructor(
        /* [in] */ ICharset* cs,
        /* [in] */ Float averageBytesPerChar,
        /* [in] */ Float maxBytesPerChar);

    virtual void ImplReplaceWith(
        /* [in] */ const Array<Byte>& newReplacement) {}

    virtual void ImplOnMalformedInput(
        /* [in] */ ICodingErrorAction* newAction) {}

    virtual void ImplOnUnmappableCharacter(
        /* [in] */ ICodingErrorAction* newAction) {}

    virtual ECode ImplFlush(
        /* [out] */ IByteBuffer* bb,
        /* [out] */ AutoPtr<ICoderResult>& cr);

    virtual void ImplReset() {}

    /**
     * One step of the encoding. endOfInput says that no more chars are coming,
     * which is what a converter that is holding the rest of a sequence it
     * could not finish needs to know: at the end of the input the rest is
     * handed over, and in the middle of it the answer is to wait.
     */
    virtual ECode EncodeLoop(
        /* [in] */ ICharBuffer* cb,
        /* [out] */ IByteBuffer* bb,
        /* [in] */ Boolean endOfInput,
        /* [out] */ AutoPtr<ICoderResult>& result) = 0;

private:
    /**
     * The question both public entries ask. It answers through result rather
     * than as a return value, because "cannot encode this" (false) and "an
     * encoding operation is already in progress" (an ECode) are two different
     * answers and java keeps them apart by throwing for the second one.
     */
    ECode CanEncode(
        /* [in] */ ICharBuffer* cb,
        /* [out] */ Boolean& result);

private:
    AutoPtr<ICharset> mCharset;
    Float mAverageBytesPerChar = 0;
    Float mMaxBytesPerChar = 0;

    Array<Byte> mReplacement;
    AutoPtr<ICodingErrorAction> mMalformedInputAction = CodingErrorAction::GetREPORT();
    AutoPtr<ICodingErrorAction> mUnmappableCharacterAction = CodingErrorAction::GetREPORT();

    static constexpr Integer ST_RESET = 0;
    static constexpr Integer ST_CODING = 1;
    static constexpr Integer ST_END = 2;
    static constexpr Integer ST_FLUSHED = 3;

    Integer mState = ST_RESET;

    AutoPtr<IWeakReference> mCachedDecoder;
};

}  // namespace charset
}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARSET_CHARSETENCODER_H_
