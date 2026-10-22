//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include "comort/system/CCloseGuard.h"
#include "comort/system/CloseGuard.h"
#include <comolog.h>

namespace comort {
namespace system {

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(CCloseGuard, Object, ICloseGuard);

COMO_OBJECT_IMPL(CCloseGuard);

AutoPtr<ICloseGuard> CCloseGuard::Guard()
{
    if (nullptr == mGuard) {
        // What CloseGuard.get() answers: the guard that does nothing when
        // guarding is off, and one to note in when it is on. Reached here as
        // well as from the constructor, so that a guard made along any path
        // answers rather than answering out of nothing.
        mGuard = CloseGuard::Get();
        if (nullptr == mGuard) {
            Logger::E("CCloseGuard", "guard == null");
        }
    }

    return mGuard;
}

ECode CCloseGuard::Constructor()
{
    return (nullptr == Guard()) ? como::E_OUT_OF_MEMORY_ERROR : NOERROR;
}

ECode CCloseGuard::Close()
{
    AutoPtr<ICloseGuard> guard = Guard();
    if (nullptr == guard) {
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return guard->Close();
}

ECode CCloseGuard::Open(
    /* [in] */ const String& closer)
{
    AutoPtr<ICloseGuard> guard = Guard();
    if (nullptr == guard) {
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return guard->Open(closer);
}

ECode CCloseGuard::WarnIfOpen()
{
    AutoPtr<ICloseGuard> guard = Guard();
    if (nullptr == guard) {
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return guard->WarnIfOpen();
}

}  // namespace system
}  // namespace comort
