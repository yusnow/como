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

#ifndef __LIBCORE_IO_DROPBOX_H__
#define __LIBCORE_IO_DROPBOX_H__

#include "libcore.io.IReporter.h"
#include <comotypes.h>

namespace libcore {
namespace io {

/**
 * Central point for logging events, mirroring libcore.io.DropBox.
 *
 * The Java class keeps a `private static volatile Reporter REPORTER`, which is
 * swapped at startup by ActivityThread. COMO cannot expose a nested interface
 * or a static field, so the reporter is a top-level interface (IReporter) and
 * the field is a file-local reference reachable only through GetReporter() and
 * SetReporter().
 */
class DropBox
{
public:
    /**
     * Replaces the IReporter used for logging events. Must be non-null.
     */
    static ECode SetReporter(
        /* [in] */ IReporter* reporter);

    /**
     * Returns the non-null IReporter currently in use. Before the first call
     * to SetReporter() this is the default reporter, which writes to
     * System.out the same way libcore.io.DropBox.DefaultReporter does.
     */
    static AutoPtr<IReporter> GetReporter();

    static ECode AddData(
        /* [in] */ const String& tag,
        /* [in] */ const Array<Byte>& data,
        /* [in] */ Integer flags);

    static ECode AddText(
        /* [in] */ const String& tag,
        /* [in] */ const String& data);

private:
    DropBox();
};

} // namespace io
} // namespace libcore

#endif // __LIBCORE_IO_DROPBOX_H__
