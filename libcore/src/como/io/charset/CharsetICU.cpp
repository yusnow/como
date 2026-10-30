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

#include "como/io/charset/CharsetICU.h"
#include "como/io/charset/CharsetDecoderICU.h"
#include "como/io/charset/CharsetEncoderICU.h"
#include "libcore/icu/NativeConverter.h"

using libcore::icu::NativeConverter;

namespace como {
namespace io {
namespace charset {

ECode CharsetICU::Constructor(
    /* [in] */ const String& canonicalName,
    /* [in] */ const String& icuCanonName,
    /* [in] */ const Array<String>& aliases)
{
    FAIL_RETURN(Charset::Constructor(canonicalName, aliases));
    // java's "UTF-16" writes a big endian BOM and reads what the BOM says,
    // and reads big endian when there is none; ICU's plain "UTF-16" is the
    // same thing in the byte order of the machine, which on a little endian
    // machine writes the other BOM. ICU's name for what java means is
    // "UTF-16,version=2", which is what the coders are built on.
    if (icuCanonName.Equals(String("UTF-16"))) {
        mIcuCanonicalName = String("UTF-16,version=2");
    } else {
        mIcuCanonicalName = icuCanonName;
    }
    return NOERROR;
}

ECode CharsetICU::NewDecoder(
    /* [out] */ AutoPtr<ICharsetDecoder>& decoder)
{
    return CharsetDecoderICU::NewInstance(this, mIcuCanonicalName, &decoder);
}

ECode CharsetICU::NewEncoder(
    /* [out] */ AutoPtr<ICharsetEncoder>& encoder)
{
    return CharsetEncoderICU::NewInstance(this, mIcuCanonicalName, &encoder);
}

ECode CharsetICU::Contains(
    /* [in] */ ICharset* cs,
    /* [out] */ Boolean& contains)
{
    if (nullptr == cs) {
        contains = false;
        return NOERROR;
    }
    Boolean equal;
    Equals(cs, equal);
    if (equal) {
        contains = true;
        return NOERROR;
    }
    String thName, csName;
    GetName(thName);
    cs->GetName(csName);
    contains = NativeConverter::Contains(thName, csName);
    return NOERROR;
}

}  // namespace charset
}  // namespace io
}  // namespace como
