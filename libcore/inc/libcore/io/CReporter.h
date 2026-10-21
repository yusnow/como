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

#ifndef LIBCORE_IO_CREPORTER_H_
#define LIBCORE_IO_CREPORTER_H_

#include "libcore.io.IReporter.h"
#include "_libcore_io_CReporter.h"
#include <comoobj.h>

namespace libcore {
namespace io {

/**
 * The coclass face of the reporter libcore.io.DropBox hands its events to, the
 * counterpart of DropBox.DefaultReporter, see libcore/luni
 * libcore/io/Reporter.java.
 *
 * It writes what it is given to the standard output: the bytes are written in
 * base64 under their tag, and the text as it stands under its tag.
 */
Coclass(CReporter), public Object, public IReporter
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode AddData(
        /* [in] */ const String& tag,
        /* [in] */ const Array<Byte>& data,
        /* [in] */ Integer flags) override;

    ECode AddText(
        /* [in] */ const String& tag,
        /* [in] */ const String& data) override;
};

}  // namespace io
}  // namespace libcore

#endif  // LIBCORE_IO_CREPORTER_H_
