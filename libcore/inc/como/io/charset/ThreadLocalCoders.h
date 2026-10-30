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

#ifndef COMO_IO_CHARSET_THREADLOCALCODERS_H_
#define COMO_IO_CHARSET_THREADLOCALCODERS_H_

#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.ICharsetEncoder.h"

namespace como {
namespace io {
namespace charset {

/**
 * The decoders and encoders the convenience calls of ICharset work through,
 * kept one to a thread and to a charset.
 *
 * A decoder and an encoder carry the state of the call in flight, so one
 * shared by every thread would not do; and building one costs a native
 * converter, so building one per call would not do either. What is kept is
 * therefore the last coder this thread asked for and the charset it was
 * built for, which is what java.nio.charset.ThreadLocalCoders keeps as well.
 *
 * A coder that is answered here has had none of its actions set: a caller
 * that wants to replace what it cannot read sets that on every call, which
 * is what the convenience calls of ICharset do.
 */
class COM_PUBLIC ThreadLocalCoders {
public:
    /**
     * Answers the decoder of this thread for the given charset, building one
     * when the last one this thread was answered belongs to another charset.
     *
     * The name is either an ICharset or the text of one; a name that is
     * neither, and a charset whose decoder cannot be built, are answered with
     * nothing rather than with a failure.
     */
    static AutoPtr<ICharsetDecoder> DecoderFor(
        /* [in] */ IInterface* name);

    /**
     * The same for the encoder of this thread. A charset that only decodes
     * answers nothing here, which is what a caller that hands it to an
     * encode is told about.
     */
    static AutoPtr<ICharsetEncoder> EncoderFor(
        /* [in] */ IInterface* name);
};

}  // namespace charset
}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARSET_THREADLOCALCODERS_H_
