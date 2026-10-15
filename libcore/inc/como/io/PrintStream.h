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

#ifndef COMO_IO_PRINTSTREAM_H_
#define COMO_IO_PRINTSTREAM_H_

#include "como/io/FilterOutputStream.h"
#include "como.core.IAppendable.h"
#include "como.core.ICharSequence.h"
#include "como.io.IFile.h"
#include "como.io.IPrintStream.h"
#include "como.io.IWriter.h"
#include "como.io.charset.ICharset.h"
#include "como.util.IFormatter.h"
#include "como.util.ILocale.h"
#include <comosp.h>

using como::core::IAppendable;
using como::core::ICharSequence;
using como::io::charset::ICharset;
using como::util::IFormatter;
using como::util::ILocale;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.PrintStream: a byte oriented output stream
 * that also knows how to turn values into text.
 *
 * It keeps the two halves of the original apart exactly as Java does. Bytes
 * reach the stream the caller handed over (mOut, inherited from
 * FilterOutputStream) either directly through Write or after being encoded by
 * the lazily built text writer chain (mTextOut, an OutputStreamWriter over
 * mOut). Text goes through that chain, so every print spends some time
 * encoding before the bytes travel the same road as a plain Write.
 *
 * Unlike the other streams, none of the printing methods report an error:
 * a failure is remembered and only surfaces through CheckError, which is what
 * makes a PrintStream usable for System.out.
 */
class COM_PUBLIC PrintStream
    : public FilterOutputStream
    , public IPrintStream
    , public IAppendable
{
public:
    COMO_INTERFACE_DECL();

    inline PrintStream() : FilterOutputStream(nullptr), mAutoFlush(false) {}

    ECode Constructor(
        /* [in] */ IOutputStream* out);

    ECode Constructor(
        /* [in] */ IOutputStream* out,
        /* [in] */ Boolean autoFlush);

    ECode Constructor(
        /* [in] */ IOutputStream* out,
        /* [in] */ Boolean autoFlush,
        /* [in] */ const String& encoding);

    ECode Constructor(
        /* [in] */ const String& fileName);

    ECode Constructor(
        /* [in] */ const String& fileName,
        /* [in] */ const String& csn);

    ECode Constructor(
        /* [in] */ IFile* file);

    ECode Constructor(
        /* [in] */ IFile* file,
        /* [in] */ const String& csn);

    ECode Write(
        /* [in] */ Integer byte) override;

    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode Flush() override;

    ECode Close() override;

    ECode CheckError(
        /* [out] */ Boolean& hasErrors) override;

    ECode Print(
        /* [in] */ Boolean b) override;

    ECode PrintChar(
        /* [in] */ Char c) override;

    ECode Print(
        /* [in] */ Integer i) override;

    ECode Print(
        /* [in] */ Long l) override;

    ECode Print(
        /* [in] */ Float f) override;

    ECode Print(
        /* [in] */ Double d) override;

    ECode Print(
        /* [in] */ const Array<Char>& s) override;

    ECode Print(
        /* [in] */ const String& s) override;

    ECode Print(
        /* [in] */ IInterface* obj) override;

    ECode Println() override;

    ECode Println(
        /* [in] */ Boolean b) override;

    ECode PrintCharln(
        /* [in] */ Char c) override;

    ECode Println(
        /* [in] */ Integer i) override;

    ECode Println(
        /* [in] */ Long l) override;

    ECode Println(
        /* [in] */ Float f) override;

    ECode Println(
        /* [in] */ Double d) override;

    ECode Println(
        /* [in] */ const Array<Char>& s) override;

    ECode Println(
        /* [in] */ const String& s) override;

    ECode Println(
        /* [in] */ IInterface* x) override;

    ECode Printf(
        /* [in] */ const String& format,
        /* [in] */ const Array<IInterface*>* args) override;

    ECode Printf(
        /* [in] */ ILocale* l,
        /* [in] */ const String& format,
        /* [in] */ const Array<IInterface*>* args) override;

    ECode Format(
        /* [in] */ const String& format,
        /* [in] */ const Array<IInterface*>* args) override;

    ECode Format(
        /* [in] */ ILocale* l,
        /* [in] */ const String& format,
        /* [in] */ const Array<IInterface*>* args) override;

    ECode Append(
        /* [in] */ ICharSequence* csq) override;

    ECode Append(
        /* [in] */ ICharSequence* csq,
        /* [in] */ Integer start,
        /* [in] */ Integer end) override;

    ECode Append(
        /* [in] */ Char c) override;

    using FilterOutputStream::Write;

protected:
    virtual void SetError();

    virtual void ClearError();

private:
    static ECode ToCharset(
        /* [in] */ const String& csn,
        /* [out] */ AutoPtr<ICharset>& cs);

    ECode Constructor(
        /* [in] */ ICharset* charset,
        /* [in] */ IOutputStream* out,
        /* [in] */ Boolean autoFlush);

    ECode EnsureOpen();

    /**
     * Hands the characters taken in so far over to the stream as bytes, and
     * flushes that stream only when this one was asked to flush itself.
     *
     * The original reaches the stream through its own Write(byte[]), which
     * flushes it whenever autoFlush is on - so every text write of the
     * original flushes the stream on its own, and none does otherwise. A full
     * flush of the writer here would flush the stream every time, whether the
     * caller asked for it or not; what is wanted is only the handing over.
     */
    ECode HandOver(
        /* [in] */ IWriter* textOut);

    /**
     * Hands back the text writer, building it on first use. Both the delay and
     * the shape of the chain (a writer on top of mOut) follow the original.
     */
    ECode GetTextOut(
        /* [out] */ AutoPtr<IWriter>& textOut);

    ECode WriteString(
        /* [in] */ const String& s);

    ECode WriteChars(
        /* [in] */ const Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size);

    ECode WriteChar(
        /* [in] */ Char c);

    void NewLine();

    /**
     * Java turns any failure of the underlying stream into a "trouble" flag
     * instead of letting it escape; an interrupted write alone asks the
     * current thread to be interrupted.
     */
    void HandleError(
        /* [in] */ ECode ec);

private:
    /**
     * Whether Write(Integer) and Write(Array<Byte>) flush the underlying
     * stream as soon as they are done.
     */
    Boolean mAutoFlush;

    /**
     * Set once a write failed, and reported by CheckError until ClearError.
     */
    Boolean mTrouble = false;

    /**
     * Guards Close so that closing twice stays harmless.
     */
    Boolean mClosing = false;

    AutoPtr<IFormatter> mFormatter;

    /**
     * The text writer chain, built by GetTextOut on the first text write.
     */
    AutoPtr<IWriter> mTextOut;

    /**
     * The charset the text writer encodes with; null asks for the default.
     */
    AutoPtr<ICharset> mCharset;

    /**
     * Line separator, read once at construction like the original does.
     */
    String mLineSeparator;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_PRINTSTREAM_H_
