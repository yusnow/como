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

#ifndef COMO_IO_BUFFEREDREADER_H_
#define COMO_IO_BUFFEREDREADER_H_

#include "como/io/Reader.h"
#include "como.io.IBufferedReader.h"
#include <comosp.h>

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.BufferedReader: reads text from another
 * reader, buffering characters so that read(), read(char[], int, int) and
 * readLine() are cheap. It also supports mark/reset, growing the buffer when
 * the read-ahead limit demands it, the same way the Android implementation
 * does.
 */
class COM_PUBLIC BufferedReader
    : public Reader
    , public IBufferedReader
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IReader* in);

    ECode Constructor(
        /* [in] */ IReader* in,
        /* [in] */ Integer size);

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode ReadLine(
        /* [out] */ String& line) override;

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override;

    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

    ECode Mark(
        /* [in] */ Integer readAheadLimit) override;

    ECode Reset() override;

    ECode Close() override;

    using Reader::Read;

private:
    ECode EnsureOpen();

    ECode Fill();

    ECode Read1(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number);

    ECode ReadLine(
        /* [in] */ Boolean ignoreLF,
        /* [out] */ String& line);

private:
    AutoPtr<IReader> mIn;
    Array<Char> mCb;
    Integer mNChars = 0;
    Integer mNextChar = 0;

    static constexpr Integer INVALIDATED = -2;
    static constexpr Integer UNMARKED = -1;

    Integer mMarkedChar = UNMARKED;
    Integer mReadAheadLimit = 0;

    /** If the next character is a line feed, skip it */
    Boolean mSkipLF = false;

    /** The skipLF flag when the mark was set */
    Boolean mMarkedSkipLF = false;

    static constexpr Integer DEFAULT_CHAR_BUFFER_SIZE = 8192;
    static constexpr Integer DEFAULT_EXPECTED_LINE_LENGTH = 80;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_BUFFEREDREADER_H_
