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

#include "como/core/AutoLock.h"
#include "como/security/cca/DefaultProvider.h"
#include "como/security/cca/Providers.h"

using como::core::AutoLock;

namespace como {
namespace security {
namespace cca {

/* java keeps the roll in a static field of Providers and swaps whole lists in
 * and out of it; the roll kept here is one list that is changed in place, so
 * the lock is taken here rather than by each reader of it. Both of these are
 * made on first use: nothing in this file runs before main() does. */
static SyncObject& TheRollLock()
{
    static SyncObject sLock;
    return sLock;
}

static AutoPtr<ProviderList>& TheRoll()
{
    static AutoPtr<ProviderList> sRoll;
    return sRoll;
}

AutoPtr<ProviderList> Providers::CurrentProviderList()
{
    AutoLock lock(TheRollLock());

    AutoPtr<ProviderList>& roll = TheRoll();
    if (nullptr == roll) {
        roll = new ProviderList();
        // The platform's own supplier, put in the way java puts its own in:
        // the first time the roll is asked for, it already carries one.
        RegisterTheDefaultProvider(roll.Get());
    }
    return roll;
}

AutoPtr<IProviderList> Providers::GetProviderList()
{
    AutoPtr<IProviderList> answer = CurrentProviderList();
    return answer;
}

ECode Providers::SetProviderList(
    /* [in] */ ProviderList* list)
{
    AutoLock lock(TheRollLock());
    TheRoll() = list;
    return NOERROR;
}

ECode Providers::AddProvider(
    /* [in] */ IProvider* provider,
    /* [out] */ Boolean& added)
{
    AutoPtr<ProviderList> roll = CurrentProviderList();
    return roll->InsertProviderAt(provider, roll->Size(), added);
}

ECode Providers::InsertProviderAt(
    /* [in] */ IProvider* provider,
    /* [in] */ Integer position,
    /* [out] */ Boolean& added)
{
    AutoPtr<ProviderList> roll = CurrentProviderList();
    return roll->InsertProviderAt(provider, position, added);
}

ECode Providers::RemoveProvider(
    /* [in] */ const String& name,
    /* [out] */ Boolean& removed)
{
    AutoPtr<ProviderList> roll = CurrentProviderList();
    return roll->RemoveProvider(name, removed);
}

}  // namespace cca
}  // namespace security
}  // namespace como
