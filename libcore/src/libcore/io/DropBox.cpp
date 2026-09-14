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
#include "libcore/io/DropBox.h"
#include <pthread.h>

using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::System;
using como::io::IPrintStream;
using como::util::Base64;

namespace libcore {
namespace io {

// Java keeps `private static volatile Reporter REPORTER`. COMO has no atomic
// smart pointer, so the reference is swapped under a mutex. GetReporter() sits
// on the hot path of every event, hence the lock only covers copying the
// AutoPtr out and never the reporter call itself.
static pthread_mutex_t sReporterLock = PTHREAD_MUTEX_INITIALIZER;
static AutoPtr<IReporter> sReporter;

//--------------------------------------------------------------------------
// DefaultReporter
//--------------------------------------------------------------------------

// The COMO counterpart of DropBox.DefaultReporter. Java can nest a private
// class inside DropBox; COMO can only instantiate a coclass, and the reporter
// is an implementation detail, so it is a file-local class here rather than a
// coclass exposed through the metadata.
class _DefaultReporter
    : public LightRefBase
    , public IReporter
{
public:
    COMO_INTERFACE_DECL();

    ECode AddData(
        /* [in] */ const String& tag,
        /* [in] */ const Array<Byte>& data,
        /* [in] */ Integer flags) override;

    ECode AddText(
        /* [in] */ const String& tag,
        /* [in] */ const String& data) override;
};

COMO_INTERFACE_IMPL_LIGHT_1(_DefaultReporter, LightRefBase, IReporter);

ECode _DefaultReporter::AddData(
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

ECode _DefaultReporter::AddText(
    /* [in] */ const String& tag,
    /* [in] */ const String& data)
{
    AutoPtr<IPrintStream> out = System::GetOut();
    if (nullptr == out) {
        return NOERROR;
    }
    return out->Println(tag + ": " + data);
}

//--------------------------------------------------------------------------
// DropBox
//--------------------------------------------------------------------------

static AutoPtr<IReporter> GetOrCreateReporter()
{
    pthread_mutex_lock(&sReporterLock);
    if (nullptr == sReporter) {
        sReporter = new _DefaultReporter();
    }
    AutoPtr<IReporter> reporter = sReporter;
    pthread_mutex_unlock(&sReporterLock);

    return reporter;
}

ECode DropBox::SetReporter(
    /* [in] */ IReporter* reporter)
{
    if (nullptr == reporter) {
        // "reporter == null"
        return E_NULL_POINTER_EXCEPTION;
    }

    pthread_mutex_lock(&sReporterLock);
    sReporter = reporter;
    pthread_mutex_unlock(&sReporterLock);

    return NOERROR;
}

AutoPtr<IReporter> DropBox::GetReporter()
{
    return GetOrCreateReporter();
}

ECode DropBox::AddData(
    /* [in] */ const String& tag,
    /* [in] */ const Array<Byte>& data,
    /* [in] */ Integer flags)
{
    AutoPtr<IReporter> reporter = GetOrCreateReporter();
    if (nullptr == reporter) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return reporter->AddData(tag, data, flags);
}

ECode DropBox::AddText(
    /* [in] */ const String& tag,
    /* [in] */ const String& data)
{
    AutoPtr<IReporter> reporter = GetOrCreateReporter();
    if (nullptr == reporter) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return reporter->AddText(tag, data);
}

} // namespace io
} // namespace libcore
