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

#ifndef COMO_IO_FILEWRITER_H_
#define COMO_IO_FILEWRITER_H_

#include "como/io/OutputStreamWriter.h"
#include "como.io.IFile.h"

namespace como {
namespace io {

using como::io::IFile;

/**
 * The COMO counterpart of java.io.FileWriter: a writer over a file, the chars
 * written being turned into bytes by the default charset of the process.
 *
 * What it is made of, told straight: a FileOutputStream and the writer that
 * turns chars into bytes - which is what java makes it of as well. What is not
 * offered is the constructor that takes a bare file descriptor: a descriptor
 * stands behind a stream here, and the two stream constructors that take one
 * are where a caller reaches for it.
 */
class COM_PUBLIC FileWriter
    : public OutputStreamWriter
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Creates a writer over the file at the path given, cutting away what
     * stands in it.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the path is not there, and
     * E_IO_EXCEPTION when the file cannot be opened.
     */
    ECode Constructor(
        /* [in] */ const String& fileName);

    /**
     * Creates a writer over the file at the path given; what stands in it is
     * kept and what is written goes after it when append is true.
     *
     * Returns the same codes as the constructor above.
     */
    ECode Constructor(
        /* [in] */ const String& fileName,
        /* [in] */ Boolean append);

    /**
     * Creates a writer over the file given, cutting away what stands in it.
     */
    ECode Constructor(
        /* [in] */ IFile* file);

    /**
     * Creates a writer over the file given; what is written goes after what
     * stands in it when append is true.
     */
    ECode Constructor(
        /* [in] */ IFile* file,
        /* [in] */ Boolean append);
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_FILEWRITER_H_
