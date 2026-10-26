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

#ifndef LIBCORE_UTIL_CHARSETUTILS_H_
#define LIBCORE_UTIL_CHARSETUTILS_H_

#include <comotypes.h>

using namespace como;

namespace libcore {
namespace util {

class COM_PUBLIC CharsetUtils {
public:
    /**
     * Decodes the given window of US-ASCII bytes: every byte whose low seven
     * bits are 0x7f or less becomes that code point, every other byte becomes
     * U+FFFD. Writes `length` chars at the front of `chars`.
     *
     * Returns E_NULL_POINTER_EXCEPTION when either array is not there, and
     * E_INDEX_OUT_OF_BOUNDS_EXCEPTION when the window is not over both of them.
     * The Java natives throw in those cases, so nothing is read or written.
     */
    static ECode AsciiBytesToChars(
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ Array<Char>& chars);

    /**
     * Decodes the given window of ISO-8859-1 bytes: each byte's low eight bits
     * are the code point. Writes `length` chars at the front of `chars`.
     *
     * The two refusals are the same as the one above.
     */
    static ECode IsoLatin1BytesToChars(
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ Array<Char>& chars);

private:
    CharsetUtils();
};

}  // namespace util
}  // namespace libcore

#endif  // LIBCORE_UTIL_CHARSETUTILS_H_
