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

#ifndef __LIBCORE_IO_SIZEOF_H__
#define __LIBCORE_IO_SIZEOF_H__

#include <comotypes.h>

using namespace como;

namespace libcore {
namespace io {

/**
 * Size in bytes of the Java primitive types. Note that these are not the same
 * as the sizes of the C++ types on every platform: a Java Char is 2 bytes and
 * a Java Long is 8 bytes wherever the code runs.
 */
class SizeOf
{
public:
    static constexpr Integer CHAR = 2;
    static constexpr Integer DOUBLE = 8;
    static constexpr Integer FLOAT = 4;
    static constexpr Integer INT = 4;
    static constexpr Integer LONG = 8;
    static constexpr Integer SHORT = 2;

private:
    SizeOf();
};

} // namespace io
} // namespace libcore

#endif // __LIBCORE_IO_SIZEOF_H__
