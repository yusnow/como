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

#include "como/core/SyncObject.h"
#include "como/io/charset/CodingErrorAction.h"

using como::core::SyncObject;

namespace como {
namespace io {
namespace charset {

/**
 * A trivial marker object. CharsetDecoder/CharsetEncoder only ever compare
 * these by identity, and they are never mutated, so there is nothing else to
 * implement.
 */
class CodingErrorActionImpl
    : public SyncObject
    , public ICodingErrorAction
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const String& name);

    ECode GetName(
        /* [out] */ String& name);

private:
    String mName;
};

COMO_INTERFACE_IMPL_1(CodingErrorActionImpl, SyncObject, ICodingErrorAction);

ECode CodingErrorActionImpl::Constructor(
    /* [in] */ const String& name)
{
    mName = name;
    return NOERROR;
}

ECode CodingErrorActionImpl::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

static ICodingErrorAction* CreateAction(
    /* [in] */ const char* name)
{
    AutoPtr<CodingErrorActionImpl> action = new CodingErrorActionImpl();
    if (nullptr == action) {
        return nullptr;
    }
    action->Constructor(String(name));
    ICodingErrorAction* result = (ICodingErrorAction*)action.Get();
    // The three actions live for the whole process, so hold one strong
    // reference that is deliberately never released. This keeps them alive
    // without relying on the destruction order of static objects at exit.
    result->AddRef();
    return result;
}

AutoPtr<ICodingErrorAction> CodingErrorAction::GetIGNORE()
{
    static ICodingErrorAction* sIgnore = CreateAction("IGNORE");
    return sIgnore;
}

AutoPtr<ICodingErrorAction> CodingErrorAction::GetREPLACE()
{
    static ICodingErrorAction* sReplace = CreateAction("REPLACE");
    return sReplace;
}

AutoPtr<ICodingErrorAction> CodingErrorAction::GetREPORT()
{
    static ICodingErrorAction* sReport = CreateAction("REPORT");
    return sReport;
}

} // namespace charset
} // namespace io
} // namespace como
