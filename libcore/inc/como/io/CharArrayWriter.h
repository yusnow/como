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

#ifndef COMO_IO_CHARARRAYWRITER_H_
#define COMO_IO_CHARARRAYWRITER_H_

#include "como/io/Writer.h"
#include "como.io.ICharArrayWriter.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.CharArrayWriter: a writer that collects the
 * chars written into an array that grows as needed, and hands them out without
 * taking them.
 *
 * What is handed out is a copy: ToCharArray answers chars of its own, so what
 * is written afterwards does not change them. Reset goes back to the beginning
 * and keeps the room the array took, which is what java does with it.
 *
 * Closing it does nothing and a flush does nothing, as in java: there is
 * nothing behind it to close or to push what is written to.
 */
class COM_PUBLIC CharArrayWriter
    : public Writer
    , public ICharArrayWriter
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ Integer initialSize);

    ECode Write(
        /* [in] */ Integer c) override;

    ECode Write(
        /* [in] */ const Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer count) override;

    ECode Write(
        /* [in] */ const String& str,
        /* [in] */ Integer offset,
        /* [in] */ Integer count) override;

    ECode ToCharArray(
        /* [out, callee] */ Array<Char>** chars) override;

    ECode Size(
        /* [out] */ Integer& size) override;

    ECode Reset() override;

    ECode ToString(
        /* [out] */ String& str) override;

    ECode Flush() override;

    ECode Close() override;

private:
    /** Makes room for the chars that are about to be written. */
    ECode EnsureRoom(
        /* [in] */ Integer count);

    /** The chars written so far, of which mCount stand. */
    Array<Char> mBuf;

    /** How many chars stand. */
    Integer mCount = 0;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARARRAYWRITER_H_
