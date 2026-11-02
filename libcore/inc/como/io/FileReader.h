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

#ifndef COMO_IO_FILEREADER_H_
#define COMO_IO_FILEREADER_H_

#include "como/io/InputStreamReader.h"
#include "como.io.IFile.h"

namespace como {
namespace io {

using como::io::IFile;

/**
 * The COMO counterpart of java.io.FileReader: a reader over a file, the bytes
 * being turned into chars by the default charset of the process.
 *
 * What it is made of, told straight: a FileInputStream and the reader that
 * turns bytes into chars - which is what java makes it of as well. What is not
 * offered is the constructor that takes a bare file descriptor, for the reason
 * told in FileWriter.
 */
class COM_PUBLIC FileReader
    : public InputStreamReader
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Creates a reader over the file at the path given.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the path is not there, and
     * E_IO_EXCEPTION when the file cannot be opened.
     */
    ECode Constructor(
        /* [in] */ const String& fileName);

    /** Creates a reader over the file given. */
    ECode Constructor(
        /* [in] */ IFile* file);
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_FILEREADER_H_
