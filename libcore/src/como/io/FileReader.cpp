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

#include "como/io/FileReader.h"
#include "como/io/CFileInputStream.h"
#include "como.io.IInputStream.h"

using como::io::CFileInputStream;
using como::io::IID_IInputStream;
using como::io::IInputStream;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(FileReader, InputStreamReader, IReader);

ECode FileReader::Constructor(
    /* [in] */ const String& fileName)
{
    AutoPtr<IInputStream> in;
    FAIL_RETURN(CFileInputStream::New(fileName, IID_IInputStream, (IInterface**)&in));
    // What turns the bytes into chars is the reader that already does it, with
    // the charset of the process, which is what java's FileReader is made of.
    return InputStreamReader::Constructor(in.Get());
}

ECode FileReader::Constructor(
    /* [in] */ IFile* file)
{
    AutoPtr<IInputStream> in;
    FAIL_RETURN(CFileInputStream::New(file, IID_IInputStream, (IInterface**)&in));
    return InputStreamReader::Constructor(in.Get());
}

}  // namespace io
}  // namespace como
