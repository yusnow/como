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

#include "como/core/AutoLock.h"
#include "como/core/StringUtils.h"
#include "como/core/System.h"
#include "como/core/Thread.h"
#include "como/io/CBufferedWriter.h"
#include "como/io/CFile.h"
#include "como/io/CFileOutputStream.h"
#include "como/io/COutputStreamWriter.h"
#include "como/io/PrintWriter.h"
#include "como/io/charset/Charset.h"
#include "como/util/CFormatter.h"
#include "como/util/Locale.h"
#include "como.core.IThread.h"
#include <comolog.h>

using como::core::AutoLock;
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

COMO_INTERFACE_IMPL_1(PrintWriter, Writer, IPrintWriter);

ECode PrintWriter::ToCharset(
    /* [in] */ const String& csn,
    /* [out] */ AutoPtr<ICharset>& cs)
{
    if (csn.IsNull()) {
        Logger::E("PrintWriter", "charsetName is null");
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    ECode ec = Charset::ForName(csn, cs);
    return SUCCEEDED(ec) ? NOERROR : E_UNSUPPORTED_ENCODING_EXCEPTION;
}

ECode PrintWriter::Constructor(
    /* [in] */ IWriter* outstream)
{
    return Constructor(outstream, false);
}

ECode PrintWriter::Constructor(
    /* [in] */ IWriter* outstream,
    /* [in] */ Boolean autoFlush)
{
    FAIL_RETURN(Writer::Constructor(ISynchronize::Probe(outstream)));

    mOut = outstream;
    mAutoFlush = autoFlush;
    System::GetProperty(String("line.separator"), mLineSeparator);
    return NOERROR;
}

ECode PrintWriter::Constructor(
    /* [in] */ IOutputStream* outstream)
{
    return Constructor(outstream, false);
}

ECode PrintWriter::Constructor(
    /* [in] */ IOutputStream* outstream,
    /* [in] */ Boolean autoFlush)
{
    AutoPtr<IWriter> osw, bw;
    FAIL_RETURN(COutputStreamWriter::New(outstream, IID_IWriter, (IInterface**)&osw));
    FAIL_RETURN(CBufferedWriter::New(osw, IID_IWriter, (IInterface**)&bw));
    FAIL_RETURN(Constructor(bw, autoFlush));

    // save print stream for error propagation
    if (nullptr != IPrintStream::Probe(outstream)) {
        mPsOut = IPrintStream::Probe(outstream);
    }
    return NOERROR;
}

ECode PrintWriter::Constructor(
    /* [in] */ const String& fileName)
{
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(fileName, IID_IOutputStream, (IInterface**)&fos));
    AutoPtr<IWriter> osw, bw;
    FAIL_RETURN(COutputStreamWriter::New(fos, IID_IWriter, (IInterface**)&osw));
    FAIL_RETURN(CBufferedWriter::New(osw, IID_IWriter, (IInterface**)&bw));
    return Constructor(bw, false);
}

ECode PrintWriter::Constructor(
    /* [in] */ ICharset* charset,
    /* [in] */ IFile* file)
{
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(file, IID_IOutputStream, (IInterface**)&fos));
    AutoPtr<IWriter> osw, bw;
    FAIL_RETURN(COutputStreamWriter::New(fos, charset, IID_IWriter, (IInterface**)&osw));
    FAIL_RETURN(CBufferedWriter::New(osw, IID_IWriter, (IInterface**)&bw));
    return Constructor(bw, false);
}

ECode PrintWriter::Constructor(
    /* [in] */ const String& fileName,
    /* [in] */ const String& csn)
{
    AutoPtr<IFile> f;
    FAIL_RETURN(CFile::New(fileName, IID_IFile, (IInterface**)&f));
    AutoPtr<ICharset> cs;
    FAIL_RETURN(ToCharset(csn, cs));
    return Constructor(cs, f);
}

ECode PrintWriter::Constructor(
    /* [in] */ IFile* file)
{
    AutoPtr<IOutputStream> fos;
    FAIL_RETURN(CFileOutputStream::New(file, IID_IOutputStream, (IInterface**)&fos));
    AutoPtr<IWriter> osw, bw;
    FAIL_RETURN(COutputStreamWriter::New(fos, IID_IWriter, (IInterface**)&osw));
    FAIL_RETURN(CBufferedWriter::New(osw, IID_IWriter, (IInterface**)&bw));
    return Constructor(bw, false);
}

ECode PrintWriter::Constructor(
    /* [in] */ IFile* file,
    /* [in] */ const String& csn)
{
    AutoPtr<ICharset> cs;
    FAIL_RETURN(ToCharset(csn, cs));
    return Constructor(cs, file);
}

ECode PrintWriter::EnsureOpen()
{
    if (nullptr == mOut) {
        Logger::E("PrintWriter", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode PrintWriter::Flush()
{
    {
        AutoLock lock(mLock);

        ECode ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        ec = mOut->Flush();
        if (FAILED(ec))
            goto ERROR;
        return NOERROR;
    }

ERROR:
    mTrouble = true;
    return NOERROR;
}

ECode PrintWriter::Close()
{
    {
        AutoLock lock(mLock);

        if (nullptr == mOut) {
            return NOERROR;
        }

        ECode ec = mOut->Close();
        if (FAILED(ec))
            goto ERROR;

        mOut = nullptr;
        return NOERROR;
    }

ERROR:
    mTrouble = true;
    return NOERROR;
}

ECode PrintWriter::CheckError(
    /* [out] */ Boolean& hasErrors)
{
    if (nullptr != mOut) {
        Flush();
    }
    if (nullptr != IPrintWriter::Probe(mOut)) {
        return IPrintWriter::Probe(mOut)->CheckError(hasErrors);
    } else if (nullptr != mPsOut) {
        return mPsOut->CheckError(hasErrors);
    }
    hasErrors = mTrouble;
    return NOERROR;
}

void PrintWriter::SetError()
{
    mTrouble = true;
}

void PrintWriter::ClearError()
{
    mTrouble = false;
}

ECode PrintWriter::Write(
    /* [in] */ Integer c)
{
    ECode ec;
    {
        AutoLock lock(mLock);

        ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        ec = mOut->Write(c);
        if (FAILED(ec))
            goto ERROR;

        return NOERROR;
    }

ERROR:
    if (ec == E_INTERRUPTED_IO_EXCEPTION) {
        AutoPtr<IThread> t;
        Thread::GetCurrentThread(&t);
        if (nullptr != t) {
            t->Interrupt();
        }
    } else if (ec == E_IO_EXCEPTION) {
        mTrouble = true;
    }
    return NOERROR;
}

ECode PrintWriter::Write(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer off,
    /* [in] */ Integer len)
{
    ECode ec;
    {
        AutoLock lock(mLock);

        ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        /* An array that is not there and a part of an array that is not in it
           are refused here rather than left to the writer below: what is asked
           for is written either in full or not at all, and a writer that was
           asked for nothing must not answer that it wrote it. The source this
           is taken from asks the array for its own length and throws. */
        if (buffer.IsNull()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        if ((off < 0) || (len < 0) || (off > buffer.GetLength()) ||
                (len > buffer.GetLength() - off)) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }

        ec = mOut->Write(buffer, off, len);
        if (FAILED(ec))
            goto ERROR;

        return NOERROR;
    }

ERROR:
    if (ec == E_INTERRUPTED_IO_EXCEPTION) {
        AutoPtr<IThread> t;
        Thread::GetCurrentThread(&t);
        if (nullptr != t) {
            t->Interrupt();
        }
    } else if (ec == E_IO_EXCEPTION) {
        mTrouble = true;
    }
    return NOERROR;
}

ECode PrintWriter::Write(
    /* [in] */ const Array<Char>& buffer)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Write(buffer, 0, buffer.GetLength());
}

ECode PrintWriter::Write(
    /* [in] */ const String& str,
    /* [in] */ Integer off,
    /* [in] */ Integer len)
{
    ECode ec;
    {
        AutoLock lock(mLock);

        ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        /* The same for a text: one that is not there, or a part of it that is
           not in it, is refused instead of being asked for. */
        if (str.IsNull()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        if ((off < 0) || (len < 0) || (off > str.GetLength()) ||
                (len > str.GetLength() - off)) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }

        ec = mOut->Write(str, off, len);
        if (FAILED(ec))
            goto ERROR;

        return NOERROR;
    }

ERROR:
    if (ec == E_INTERRUPTED_IO_EXCEPTION) {
        AutoPtr<IThread> t;
        Thread::GetCurrentThread(&t);
        if (nullptr != t) {
            t->Interrupt();
        }
    } else if (ec == E_IO_EXCEPTION) {
        mTrouble = true;
    }
    return NOERROR;
}

void PrintWriter::NewLine()
{
    ECode ec;
    {
        AutoLock lock(mLock);

        ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        ec = mOut->Write(mLineSeparator);
        if (FAILED(ec))
            goto ERROR;

        if (mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec))
                goto ERROR;
        }
        return;
    }

ERROR:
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

ECode PrintWriter::Print(
    /* [in] */ Boolean b)
{
    return Write(b ? String("true") : String("false"));
}

ECode PrintWriter::PrintChar(
    /* [in] */ Char c)
{
    return Write(c);
}

ECode PrintWriter::Print(
    /* [in] */ Integer i)
{
    return Write(StringUtils::ToString(i));
}

ECode PrintWriter::Print(
    /* [in] */ Long l)
{
    return Write(StringUtils::ToString(l));
}

ECode PrintWriter::Print(
    /* [in] */ Float f)
{
    return Write(StringUtils::ToString(f));
}

ECode PrintWriter::Print(
    /* [in] */ Double d)
{
    return Write(StringUtils::ToString(d));
}

ECode PrintWriter::Print(
    /* [in] */ const Array<Char>& s)
{
    return Write(s);
}

ECode PrintWriter::Print(
    /* [in] */ const String& s)
{
    if (s.IsNull()) {
        return Write(String("null"));
    }
    return Write(s);
}

ECode PrintWriter::Print(
    /* [in] */ IInterface* obj)
{
    // java's print(Object) is String.valueOf(obj): what the object's own
    // ToString says is what is printed, and what it refuses travels out of
    // the print - java only catches the IOException of the write into its
    // trouble flag, not the refusal of the text (B250). What is not an
    // object of the runtime at all still goes the old way.
    if (nullptr == obj) {
        return Write(String("null"));
    }
    AutoPtr<IObject> asObject = IObject::Probe(obj);
    if (nullptr == asObject.Get()) {
        return Write(Object::ToString(obj));
    }
    String s;
    FAIL_RETURN(asObject->ToString(s));
    return Write(s);
}

ECode PrintWriter::Println()
{
    NewLine();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ Boolean b)
{
    AutoLock lock(mLock);
    Print(b);
    Println();
    return NOERROR;
}

ECode PrintWriter::PrintCharln(
    /* [in] */ Char c)
{
    AutoLock lock(mLock);
    PrintChar(c);
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ Integer i)
{
    AutoLock lock(mLock);
    Print(i);
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ Long l)
{
    AutoLock lock(mLock);
    Print(l);
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ Float f)
{
    AutoLock lock(mLock);
    Print(f);
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ Double d)
{
    AutoLock lock(mLock);
    Print(d);
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ const Array<Char>& s)
{
    AutoLock lock(mLock);
    /* Only this one of the lines can be refused at all - an array that is not
       there - and when it is, nothing of the line is written, the separator
       included. */
    ECode ec = Print(s);
    if (FAILED(ec))
        return ec;
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ const String& s)
{
    AutoLock lock(mLock);
    Print(s);
    Println();
    return NOERROR;
}

ECode PrintWriter::Println(
    /* [in] */ IInterface* obj)
{
    // The text is asked for before the lock, the way java asks for it before
    // entering print; what the object refuses travels out (B250).
    String s;
    if (nullptr == obj) {
        s = "null";
    } else {
        AutoPtr<IObject> asObject = IObject::Probe(obj);
        if (nullptr == asObject.Get()) {
            s = Object::ToString(obj);
        } else {
            FAIL_RETURN(asObject->ToString(s));
        }
    }
    AutoLock lock(mLock);
    FAIL_RETURN(Print(s));
    return Println();
}

ECode PrintWriter::Printf(
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    return Format(format, args);
}

ECode PrintWriter::Printf(
    /* [in] */ ILocale* l,
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    return Format(l, format, args);
}

namespace {

/*
 * Whether what went wrong is a failure of the thing being written to rather
 * than of the format. java keeps the two apart in format(): an IOException is
 * counted as trouble, an IllegalFormatException is thrown out. The io errors of
 * this library are the 0x800103xx family, the format errors 0x800109xx.
 */
Boolean IsIoFailureOfAFormat(
    /* [in] */ ECode ec)
{
    return (((Integer)ec & 0xFFFFFF00) == (Integer)0x80010300);
}

} // anonymous namespace

ECode PrintWriter::Format(
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    ECode ec;
    {
        AutoLock lock(mLock);

        ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        AutoPtr<ILocale> l;
        if ((nullptr == mFormatter) || (mFormatter->GetLocale(l), l != Locale::GetDefault())) {
            mFormatter = nullptr;
            FAIL_RETURN(CFormatter::New(this, IID_IFormatter, (IInterface**)&mFormatter));
        }
        ec = mFormatter->Format(Locale::GetDefault(), format, args);
        if (FAILED(ec)) {
            // A format that does not fit its arguments is the caller's error
            // and is answered as one; what the writing itself fails at is
            // counted as trouble, which is what java does in both cases.
            if (!IsIoFailureOfAFormat(ec)) {
                return ec;
            }
            goto ERROR;
        }

        if (mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec))
                goto ERROR;
        }
        return NOERROR;
    }

ERROR:
    if (ec == E_INTERRUPTED_IO_EXCEPTION) {
        AutoPtr<IThread> t;
        Thread::GetCurrentThread(&t);
        if (nullptr != t) {
            t->Interrupt();
        }
    } else if (ec == E_IO_EXCEPTION) {
        mTrouble = true;
    }
    return NOERROR;
}

ECode PrintWriter::Format(
    /* [in] */ ILocale* l,
    /* [in] */ const String& format,
    /* [in] */ const Array<IInterface*>* args)
{
    ECode ec;
    {
        AutoLock lock(mLock);

        ec = EnsureOpen();
        if (FAILED(ec))
            goto ERROR;

        AutoPtr<ILocale> fl;
        if ((nullptr == mFormatter) || (mFormatter->GetLocale(fl), fl != l)) {
            mFormatter = nullptr;
            FAIL_RETURN(CFormatter::New(this, l, IID_IFormatter, (IInterface**)&mFormatter));
        }
        ec = mFormatter->Format(l, format, args);
        if (FAILED(ec)) {
            if (!IsIoFailureOfAFormat(ec)) {
                return ec;
            }
            goto ERROR;
        }

        if (mAutoFlush) {
            ec = mOut->Flush();
            if (FAILED(ec))
                goto ERROR;
        }
        return NOERROR;
    }

ERROR:
    if (ec == E_INTERRUPTED_IO_EXCEPTION) {
        AutoPtr<IThread> t;
        Thread::GetCurrentThread(&t);
        if (nullptr != t) {
            t->Interrupt();
        }
    } else if (ec == E_IO_EXCEPTION) {
        mTrouble = true;
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
