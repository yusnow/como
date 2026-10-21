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

#ifndef LIBCORE_IO_CSOCKETOPTIONS_H_
#define LIBCORE_IO_CSOCKETOPTIONS_H_

#include "libcore.io.ISocketOptions.h"
#include "_libcore_io_CSocketOptions.h"
#include <comoobj.h>

namespace libcore {
namespace io {

/**
 * The coclass face of libcore.io.SocketOptions, see libcore/luni
 * libcore/io/SocketOptions.java.
 *
 * There is nothing to do here, every selector being a constant kept on the
 * interface; the object is made so that the selectors may be reached through
 * an object as well as through the metadata of the interface.
 */
Coclass(CSocketOptions), public Object, public ISocketOptions
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace libcore

#endif  // LIBCORE_IO_CSOCKETOPTIONS_H_
