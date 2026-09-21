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

#ifndef COMO_IO_INPUTSTREAMREADER_H_
#define COMO_IO_INPUTSTREAMREADER_H_

#include "como/io/Reader.h"
#include "como.io.IInputStreamReader.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.IStreamDecoder.h"

using como::io::charset::ICharset;
using como::io::charset::ICharsetDecoder;
using como::io::charset::IStreamDecoder;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.InputStreamReader: it decodes the bytes of
 * an IInputStream into characters. All the real work is delegated to
 * charset::StreamDecoder, which drives an ICharsetDecoder.
 */
class COM_PUBLIC InputStreamReader
    : public Reader
    , public IInputStreamReader
{
protected:
    virtual ~InputStreamReader();

public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IInputStream* in);

    ECode Constructor(
        /* [in] */ IInputStream* in,
        /* [in] */ const String& charsetName);

    ECode Constructor(
        /* [in] */ IInputStream* in,
        /* [in] */ ICharset* cs);

    ECode Constructor(
        /* [in] */ IInputStream* in,
        /* [in] */ ICharsetDecoder* dec);

    ECode GetEncoding(
        /* [out] */ String& name) override;

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode Close() override;

    using Reader::Read;

private:
    AutoPtr<IStreamDecoder> mSd;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_INPUTSTREAMREADER_H_
