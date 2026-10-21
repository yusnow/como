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

#include "como/core/System.h"
#include "como/util/Base64.h"
#include "libcore/io/CReporter.h"

using como::core::System;
using como::io::IPrintStream;
using como::util::Base64;

namespace libcore {
namespace io {

COMO_INTERFACE_IMPL_1(CReporter, Object, IReporter);

COMO_OBJECT_IMPL(CReporter);

// The bytes are reported in base64, which is what DropBox.DefaultReporter does
// before it writes them out.
ECode CReporter::AddData(
    /* [in] */ const String& tag,
    /* [in] */ const Array<Byte>& data,
    /* [in] */ Integer flags)
{
    AutoPtr<IPrintStream> out = System::GetOut();
    if (nullptr == out) {
        return NOERROR;
    }

    String encoded;
    ECode ec = Base64::GetEncoder()->EncodeToString(data, encoded);
    if (FAILED(ec)) {
        return ec;
    }

    return out->Println(tag + ": " + encoded);
}

ECode CReporter::AddText(
    /* [in] */ const String& tag,
    /* [in] */ const String& data)
{
    AutoPtr<IPrintStream> out = System::GetOut();
    if (nullptr == out) {
        return NOERROR;
    }

    return out->Println(tag + ": " + data);
}

}  // namespace io
}  // namespace libcore
