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

#ifndef __COMO_IO_CBUFFEREDREADER_H__
#define __COMO_IO_CBUFFEREDREADER_H__

#include "como/io/BufferedReader.h"
#include "_como_io_CBufferedReader.h"

namespace como {
namespace io {

Coclass(CBufferedReader)
    , public BufferedReader
{
public:
    COMO_OBJECT_DECL();
};

} // namespace io
} // namespace como

#endif // __COMO_IO_CBUFFEREDREADER_H__
