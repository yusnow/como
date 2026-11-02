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

#include "como/io/FileWriter.h"
#include "como/io/CFileOutputStream.h"
#include "como.io.IOutputStream.h"

using como::io::CFileOutputStream;
using como::io::IID_IOutputStream;
using como::io::IOutputStream;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(FileWriter, OutputStreamWriter, IWriter);

ECode FileWriter::Constructor(
    /* [in] */ const String& fileName)
{
    AutoPtr<IOutputStream> out;
    FAIL_RETURN(CFileOutputStream::New(fileName, IID_IOutputStream, (IInterface**)&out));
    // What turns the chars into bytes is the writer that already does it, with
    // the charset of the process, which is what java's FileWriter is made of.
    return OutputStreamWriter::Constructor(out.Get());
}

ECode FileWriter::Constructor(
    /* [in] */ const String& fileName,
    /* [in] */ Boolean append)
{
    AutoPtr<IOutputStream> out;
    FAIL_RETURN(CFileOutputStream::New(fileName, append, IID_IOutputStream,
            (IInterface**)&out));
    return OutputStreamWriter::Constructor(out.Get());
}

ECode FileWriter::Constructor(
    /* [in] */ IFile* file)
{
    AutoPtr<IOutputStream> out;
    FAIL_RETURN(CFileOutputStream::New(file, IID_IOutputStream, (IInterface**)&out));
    return OutputStreamWriter::Constructor(out.Get());
}

ECode FileWriter::Constructor(
    /* [in] */ IFile* file,
    /* [in] */ Boolean append)
{
    AutoPtr<IOutputStream> out;
    FAIL_RETURN(CFileOutputStream::New(file, append, IID_IOutputStream,
            (IInterface**)&out));
    return OutputStreamWriter::Constructor(out.Get());
}

}  // namespace io
}  // namespace como
