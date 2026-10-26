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

#include "libcore.h"
#include "libcore/util/CharsetUtils.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace libcore {
namespace util {

namespace {
/**
 * Both decoders are over a window of `bytes` and write that many chars at the
 * front of `chars`, so the window has to be over both arrays before a single
 * byte is looked at. The two Java natives throw when it is not (the JVM checks
 * the array bounds of each argument), so a window that is off the end is
 * refused here rather than read past and still answered with NOERROR.
 */
ECode WindowIsRefused(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ const Array<Char>& chars,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    if (bytes.IsNull() || chars.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // `offset > length` is asked before `length > bytes.GetLength() - offset`
    // on purpose: the subtraction would wrap around for a huge offset.
    if (offset < 0 || length < 0 || offset > bytes.GetLength() ||
            length > bytes.GetLength() - offset ||
            length > chars.GetLength()) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    return NOERROR;
}
} // namespace

ECode CharsetUtils::AsciiBytesToChars(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ Array<Char>& chars)
{
    ECode ec = WindowIsRefused(bytes, chars, offset, length);
    if (FAILED(ec)) {
        return ec;
    }

    static constexpr Char REPLACEMENT_CHAR = 0xfffd;
    for (Integer i = 0; i < length; i++) {
        Byte b = bytes[i + offset];
        // `Byte` is signed, so the whole value range is <= 0x7f; testing the
        // sign is what actually rejects non-ASCII input.
        chars[i] = (b >= 0) ? static_cast<Char>(b) : REPLACEMENT_CHAR;
    }
    return NOERROR;
}

ECode CharsetUtils::IsoLatin1BytesToChars(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ Array<Char>& chars)
{
    ECode ec = WindowIsRefused(bytes, chars, offset, length);
    if (FAILED(ec)) {
        return ec;
    }

    for (Integer i = 0; i < length; i++) {
        // ISO-8859-1 is the identity over 0x00..0xff, so the code point is the
        // byte's low eight bits. `Byte` is signed, so handing it over as it
        // stands would turn every byte from 0x80 up into 0xffffff80..0xffffffff
        // instead of U+0080..U+00FF.
        chars[i] = static_cast<Char>(bytes[i + offset] & 0xff);
    }
    return NOERROR;
}

}  // namespace util
}  // namespace libcore
