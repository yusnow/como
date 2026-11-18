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

#include "como/core/AutoLock.h"
#include "como/core/CoreUtils.h"
#include "como/core/StringUtils.h"
#include "como/core/System.h"
#include "como/core/Thread.h"
#include "como/io/CFileOutputStream.h"
#include "como/io/COutputStreamWriter.h"
#include "como/io/OutputStreamWriter.h"
#include "como/io/PrintStream.h"
#include "como/io/charset/Charset.h"
#include "como/util/CFormatter.h"
#include "como/util/Locale.h"
#include "como.core.IThread.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::CoreUtils;
using como::core::IID_IAppendable;
using como::core::IThread;
using como::core::StringUtils;
using como::core::System;
using como::core::Thread;
using como::io::charset::Charset;
using como::util::CFormatter;
using como::util::IID_IFormatter;
using como::util::Locale;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(PrintStream, FilterOutputStream, IPrintStream, IAppendable);

ECode PrintStream::ToCharset(
    /* [in] */ const String& csn,
    /* [out] */ AutoPtr<ICharset>& cs)
{
    if (csn.IsNull()) {
        Logger::E("PrintStream", "charsetName is null");
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    ECode ec = Charset::ForName(csn, cs);
    return SUCCEEDED(ec) ? NOERROR : E_UNSUPPORTED_ENCODING_EXCEPTION;
}

ECode PrintStream::Constructor(
    /* [in] */ ICharset* charset,
    /* [in] */ IOutputStream* out,
    /* [in] */ Boolean autoFlush)
{
    if (nullptr == out) {
        Logger::E("PrintStream", "out is null");
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    mOut = out;
    mAutoFlush = autoFlush;
    mCharset = charset;

    mLineSeparator = System::GetLineSeparator();
    if (mLineSeparator.IsEmpty()) {
        mLineSeparator = String("\n");
    }
    return NOERROR;
}

ECode PrintStream::Constructor(
    /* [in] */ IOutputStream* out)
{
    return Constructor(nullptr, out, false);
}

ECode PrintStream::Constructor(
    /* [in] */ IOutputStream* out,
    /* [in] */ Boolean autoFlush)
{
    return Constructor(nullptr, out, autoFlush);
}

ECode PrintStream::Constructor(
    /* [in] */ IOutputStream* out,
    /* [in] */ Boolean autoFlush,
    /* [in] */ const String& encoding)
{
    AutoPtr<ICharset> cs;
    FAIL_RETURN(ToCharset(encoding, cs));
    return Constructor(cs, out, autoFlush);
}

ECode PrintStream::Constructor(
    /* [in] */ const String& fileName)
{
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(fileName, IID_IOutputStream, (IInterface**)&fos));
    return Constructor(nullptr, fos, false);
}

ECode PrintStream::Constructor(
    /* [in] */ const String& fileName,
    /* [in] */ const String& csn)
{
    AutoPtr<ICharset> cs;
    FAIL_RETURN(ToCharset(csn, cs));
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(fileName, IID_IOutputStream, (IInterface**)&fos));
    return Constructor(cs, fos, false);
}

ECode PrintStream::Constructor(
    /* [in] */ IFile* file)
{
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(file, IID_IOutputStream, (IInterface**)&fos));
    return Constructor(nullptr, fos, false);
}

ECode PrintStream::Constructor(
    /* [in] */ IFile* file,
    /* [in] */ const String& csn)
{
    AutoPtr<ICharset> cs;
    FAIL_RETURN(ToCharset(csn, cs));
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(file, IID_IOutputStream, (IInterface**)&fos));
    return Constructor(cs, fos, false);
}

ECode PrintStream::EnsureOpen()
{
    if (nullptr == mOut) {
        Logger::E("PrintStream", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

void PrintStream::HandleError(
    /* [in] */ ECode ec)
{
    if (ec == E_INTERRUPTED_IO_EXCEPTION) {
        AutoPtr<IThread> t;
        Thread::GetCurrentThread(&t);
        if (nullptr != t) {
            t->Interrupt();
        }
    } else if (ec == E_IO_EXCEPTION) {
        mTrouble = true;
    }
}

ECode PrintStream::HandOver(
    /* [in] */ IWriter* textOut)
{
    ECode ec = static_cast<OutputStreamWriter*>(textOut)->FlushBuffer();
    if (FAILED(ec)) {
        return ec;
    }

    if (mAutoFlush) {
        return mOut->Flush();
    }
    return NOERROR;
}

ECode PrintStream::GetTextOut(
    /* [out] */ AutoPtr<IWriter>& textOut)
{
    if (nullptr != mTextOut) {
        textOut = mTextOut;
        return NOERROR;
    }

    ECode ec;
    if (nullptr != mCharset) {
        ec = COutputStreamWriter::New(mOut, mCharset, IID_IWriter, (IInterface**)&mTextOut);
    } else {
        ec = COutputStreamWriter::New(mOut, IID_IWriter, (IInterface**)&mTextOut);
    }
    if (FAILED(ec)) {
        return ec;
    }

    textOut = mTextOut;
    return NOERROR;
}

ECode PrintStream::Write(
    /* [in] */ Integer byte)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = mOut->Write(byte);
        if (FAILED(ec)) {
            goto ERROR;
        }

        if ((byte == '\n') && mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec)) {
                goto ERROR;
            }
        }
        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        // An array that is not there is refused, the way java refuses it: an
        // array of no bytes is a different thing and is written as nothing.
        if (buffer.IsNull()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        ec = mOut->Write(buffer, offset, size);
        if (FAILED(ec)) {
            goto ERROR;
        }

        if (mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec)) {
                goto ERROR;
            }
        }
        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::Flush()
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = mOut->Flush();
        if (FAILED(ec)) {
            goto ERROR;
        }

        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::Close()
{
    AutoLock lock(this);

    if (mClosing) {
        return NOERROR;
    }
    mClosing = true;

    ECode ec;
    if (nullptr != mTextOut) {
        AutoPtr<IWriter> textOut = mTextOut;
        mTextOut = nullptr;
        ec = textOut->Flush();
        if (FAILED(ec)) {
            goto ERROR;
        }
    }

    if (nullptr != mOut) {
        AutoPtr<IOutputStream> out = mOut;
        mOut = nullptr;
        ec = out->Close();
        if (FAILED(ec))
            goto ERROR;
    }
    return NOERROR;

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::CheckError(
    /* [out] */ Boolean& hasErrors)
{
    if (nullptr != mOut) {
        Flush();
    }
    if (nullptr != IPrintStream::Probe(mOut)) {
        return IPrintStream::Probe(mOut)->CheckError(hasErrors);
    }
    hasErrors = mTrouble;
    return NOERROR;
}

void PrintStream::SetError()
{
    mTrouble = true;
}

void PrintStream::ClearError()
{
    mTrouble = false;
}

ECode PrintStream::WriteString(
    /* [in] */ const String& s)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        AutoPtr<IWriter> textOut;
        ec = GetTextOut(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = textOut->Write(s);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = HandOver(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::WriteChars(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        AutoPtr<IWriter> textOut;
        ec = GetTextOut(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = textOut->Write(buffer, offset, size);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = HandOver(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::WriteChar(
    /* [in] */ Char c)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        AutoPtr<IWriter> textOut;
        ec = GetTextOut(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = textOut->Write(c);
        if (FAILED(ec))
            goto ERROR;

        ec = HandOver(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

void PrintStream::NewLine()
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        AutoPtr<IWriter> textOut;
        ec = GetTextOut(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = textOut->Write(mLineSeparator);
        if (FAILED(ec)) {
            goto ERROR;
        }

        ec = HandOver(textOut);
        if (FAILED(ec)) {
            goto ERROR;
        }

        return;
    }

ERROR:
    HandleError(ec);
}

ECode PrintStream::Print(
    /* [in] */ Boolean b)
{
    return WriteString(b ? String("true") : String("false"));
}

ECode PrintStream::PrintChar(
    /* [in] */ Char c)
{
    return WriteChar(c);
}

ECode PrintStream::Print(
    /* [in] */ Integer i)
{
    return WriteString(StringUtils::ToString(i));
}

ECode PrintStream::Print(
    /* [in] */ Long l)
{
    return WriteString(StringUtils::ToString(l));
}

ECode PrintStream::Print(
    /* [in] */ Float f)
{
    return WriteString(StringUtils::ToString(f));
}

ECode PrintStream::Print(
    /* [in] */ Double d)
{
    return WriteString(StringUtils::ToString(d));
}

ECode PrintStream::Print(
    /* [in] */ const Array<Char>& s)
{
    if (s.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return WriteChars(s, 0, s.GetLength());
}

ECode PrintStream::Print(
    /* [in] */ const String& s)
{
    return WriteString(s.IsNull() ? String("null") : s);
}

ECode PrintStream::Print(
    /* [in] */ IInterface* obj)
{
    // java's print(Object) is String.valueOf(obj): what the object refuses
    // travels out of the print, the way java only catches the IOException
    // of the write (B250). What is not an object of the runtime at all
    // still goes the old way.
    if (nullptr == obj) {
        return WriteString(String("null"));
    }
    AutoPtr<IObject> asObject = IObject::Probe(obj);
    if (nullptr == asObject.Get()) {
        return WriteString(Object::ToString(obj));
    }
    String s;
    FAIL_RETURN(asObject->ToString(s));
    return WriteString(s);
}

ECode PrintStream::Println()
{
    NewLine();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ Boolean b)
{
    AutoLock lock(this);
    Print(b);
    Println();
    return NOERROR;
}

ECode PrintStream::PrintCharln(
    /* [in] */ Char c)
{
    AutoLock lock(this);
    PrintChar(c);
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ Integer i)
{
    AutoLock lock(this);
    Print(i);
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ Long l)
{
    AutoLock lock(this);
    Print(l);
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ Float f)
{
    AutoLock lock(this);
    Print(f);
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ Double d)
{
    AutoLock lock(this);
    Print(d);
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ const Array<Char>& s)
{
    AutoLock lock(this);
    // What Print answers is what this answers: a refused text does not end in
    // a newline on its own.
    FAIL_RETURN(Print(s));
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ const String& s)
{
    AutoLock lock(this);
    Print(s);
    Println();
    return NOERROR;
}

ECode PrintStream::Println(
    /* [in] */ IInterface* x)
{
    // The text is asked for before the lock, the way java asks for it before
    // entering print; what the object refuses travels out (B250).
    String s;
    if (nullptr == x) {
        s = "null";
    } else {
        AutoPtr<IObject> asObject = IObject::Probe(x);
        if (nullptr == asObject.Get()) {
            s = Object::ToString(x);
        } else {
            FAIL_RETURN(asObject->ToString(s));
        }
    }
    AutoLock lock(this);
    FAIL_RETURN(Print(s));
    return Println();
}

ECode PrintStream::Printf(
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    return Format(format, args);
}

ECode PrintStream::Printf(
    /* [in] */ ILocale* l,
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    return Format(l, format, args);
}

ECode PrintStream::Format(
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        AutoPtr<ILocale> l;
        if ((nullptr == mFormatter) || (mFormatter->GetLocale(l), l != Locale::GetDefault())) {
            mFormatter = nullptr;
            // A PrintStream is both an IAppendable and an IPrintStream, so the
            // Appendable overload has to be picked out by hand.
            FAIL_RETURN(CFormatter::New(static_cast<IAppendable*>(this), IID_IFormatter,
                                        (IInterface**)&mFormatter));
        }
        // A format that does not fit its arguments is an error of the caller
        // and is answered as one - java lets the format exception out of
        // format() rather than counting it as trouble. What the writing itself
        // fails at has already been counted by Append, which answers NOERROR.
        ec = mFormatter->Format(Locale::GetDefault(), format, args);
        if (FAILED(ec)) {
            return ec;
        }

        if (mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec)) {
                goto ERROR;
            }
        }
        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::Format(
    /* [in] */ ILocale* l,
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    ECode ec;
    {
        AutoLock lock(this);

        ec = EnsureOpen();
        if (FAILED(ec)) {
            goto ERROR;
        }

        AutoPtr<ILocale> fl;
        if ((nullptr == mFormatter) || (mFormatter->GetLocale(fl), fl != l)) {
            mFormatter = nullptr;
            FAIL_RETURN(CFormatter::New(static_cast<IAppendable*>(this), l, IID_IFormatter,
                                        (IInterface**)&mFormatter));
        }
        ec = mFormatter->Format(l, format, args);
        if (FAILED(ec)) {
            return ec;
        }

        if (mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec)) {
                goto ERROR;
            }
        }
        return NOERROR;
    }

ERROR:
    HandleError(ec);
    return NOERROR;
}

ECode PrintStream::Append(
    /* [in] */ ICharSequence* csq)
{
    if (nullptr == csq) {
        return WriteString(String("null"));
    }
    return WriteString(CoreUtils::Unbox(csq));
}

ECode PrintStream::Append(
    /* [in] */ ICharSequence* csq,
    /* [in] */ Integer start,
    /* [in] */ Integer end)
{
    AutoPtr<ICharSequence> cs = csq;
    if (nullptr == cs) {
        cs = CoreUtils::Box(String("null"));
    }
    AutoPtr<ICharSequence> subcs;
    FAIL_RETURN(cs->SubSequence(start, end, subcs));
    return WriteString(CoreUtils::Unbox(subcs));
}

ECode PrintStream::Append(
    /* [in] */ Char c)
{
    return WriteChar(c);
}

}  // namespace io
}  // namespace como
