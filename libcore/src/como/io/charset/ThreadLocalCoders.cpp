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

#include "como/core/CoreUtils.h"
#include "como/io/charset/Charset.h"
#include "como/io/charset/ThreadLocalCoders.h"
#include "como.core.ICharSequence.h"

using como::core::CoreUtils;
using como::core::ICharSequence;

namespace como {
namespace io {
namespace charset {

// The last coder each thread was answered, and the charset it belongs to.
// They are kept together: a coder whose charset is not the one asked for is
// not the answer, and a coder without a charset beside it is never used.
static thread_local AutoPtr<ICharsetDecoder> sDecoder;
static thread_local AutoPtr<ICharset> sDecoderOf;
static thread_local AutoPtr<ICharsetEncoder> sEncoder;
static thread_local AutoPtr<ICharset> sEncoderOf;

static AutoPtr<ICharset> CharsetOf(
    /* [in] */ IInterface* name)
{
    AutoPtr<ICharset> cs = ICharset::Probe(name);
    if (nullptr != cs) {
        return cs;
    }
    ICharSequence* seq = ICharSequence::Probe(name);
    if (nullptr == seq) {
        return nullptr;
    }
    AutoPtr<ICharset> found;
    Charset::ForName(CoreUtils::Unbox(seq), found);
    return found;
}

static Boolean IsTheSame(
    /* [in] */ ICharset* one,
    /* [in] */ ICharset* other)
{
    if (nullptr == one || nullptr == other) {
        return false;
    }
    String oneName, otherName;
    one->GetName(oneName);
    other->GetName(otherName);
    return oneName.Equals(otherName);
}

AutoPtr<ICharsetDecoder> ThreadLocalCoders::DecoderFor(
    /* [in] */ IInterface* name)
{
    AutoPtr<ICharset> cs = CharsetOf(name);
    if (nullptr == cs) {
        return nullptr;
    }
    if (nullptr != sDecoder && IsTheSame(sDecoderOf, cs)) {
        return sDecoder;
    }
    AutoPtr<ICharsetDecoder> decoder;
    if (FAILED(cs->NewDecoder(decoder)) || nullptr == decoder) {
        return nullptr;
    }
    sDecoder = decoder;
    sDecoderOf = cs;
    return decoder;
}

AutoPtr<ICharsetEncoder> ThreadLocalCoders::EncoderFor(
    /* [in] */ IInterface* name)
{
    AutoPtr<ICharset> cs = CharsetOf(name);
    if (nullptr == cs) {
        return nullptr;
    }
    if (nullptr != sEncoder && IsTheSame(sEncoderOf, cs)) {
        return sEncoder;
    }
    AutoPtr<ICharsetEncoder> encoder;
    if (FAILED(cs->NewEncoder(encoder)) || nullptr == encoder) {
        return nullptr;
    }
    sEncoder = encoder;
    sEncoderOf = cs;
    return encoder;
}

}  // namespace charset
}  // namespace io
}  // namespace como
