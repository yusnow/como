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
#include "como/security/cca/ProviderList.h"
#include "como/util/CArrayList.h"
#include "como.util.IIterator.h"
#include "como.util.ISet.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::util::CArrayList;
using como::util::IID_IList;
using como::util::IIterator;
using como::util::ISet;

namespace como {
namespace security {
namespace cca {

COMO_INTERFACE_IMPL_1(ProviderList, SyncObject, IProviderList);

ProviderList::ProviderList()
{}

ECode ProviderList::Providers(
    /* [out] */ AutoPtr<IList>& providers)
{
    AutoPtr<IList> answer;
    ECode ec = CArrayList::New(IID_IList, (IInterface**)&answer);
    if (FAILED(ec)) {
        return ec;
    }

    {
        AutoLock lock(*this);
        for (size_t i = 0; i < mProviders.size(); i++) {
            ec = answer->Add(mProviders[i].Get());
            if (FAILED(ec)) {
                return ec;
            }
        }
    }

    providers = answer;
    return NOERROR;
}

Integer ProviderList::Size()
{
    AutoLock lock(*this);
    return (Integer)mProviders.size();
}

AutoPtr<IProvider> ProviderList::Get(
    /* [in] */ Integer index)
{
    AutoLock lock(*this);
    if ((index < 0) || (index >= (Integer)mProviders.size())) {
        return nullptr;
    }
    return mProviders[(size_t)index];
}

AutoPtr<IProvider> ProviderList::GetProvider(
    /* [in] */ const String& name)
{
    AutoLock lock(*this);
    return FindByName(name);
}

ECode ProviderList::InsertProviderAt(
    /* [in] */ IProvider* provider,
    /* [in] */ Integer position,
    /* [out] */ Boolean& added)
{
    added = false;
    if (nullptr == provider) {
        Logger::E("ProviderList", "provider == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    String name;
    FAIL_RETURN(provider->GetName(name));

    AutoLock lock(*this);
    if (!name.IsNull() && (nullptr != FindByName(name))) {
        /* A supplier of that name is on the roll already: java's
         * Security.insertProviderAt() answers -1 and changes nothing, since two
         * suppliers of one name cannot be told apart by a caller naming it. */
        return NOERROR;
    }

    if (position < 0) {
        position = 0;
    }
    if (position > (Integer)mProviders.size()) {
        position = (Integer)mProviders.size();
    }

    mProviders.insert(mProviders.begin() + position, AutoPtr<IProvider>(provider));
    added = true;
    return NOERROR;
}

ECode ProviderList::RemoveProvider(
    /* [in] */ const String& name,
    /* [out] */ Boolean& removed)
{
    removed = false;
    if (name.IsNull()) {
        /* java's Security.removeProvider(null) dies on the name it is given,
         * which is the same thing said with an answer. */
        Logger::E("ProviderList", "name == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(*this);
    for (size_t i = 0; i < mProviders.size(); i++) {
        String known;
        if (FAILED(mProviders[i]->GetName(known))) {
            continue;
        }
        if (!known.IsNull() && known.Equals(name)) {
            mProviders.erase(mProviders.begin() + i);
            removed = true;
            return NOERROR;
        }
    }
    return NOERROR;
}

void ProviderList::FindServices(
    /* [in] */ IProvider* provider,
    /* [in] */ const String& type,
    /* [in] */ const String& algorithm,
    /* [out] */ std::vector<ServiceOfProvider>& found)
{
    found.clear();

    if (nullptr != provider) {
        FindServicesOf(provider, type, algorithm, found);
        return;
    }

    std::vector<AutoPtr<IProvider>> roll;
    {
        AutoLock lock(*this);
        roll = mProviders;
    }

    for (size_t i = 0; i < roll.size(); i++) {
        FindServicesOf(roll[i].Get(), type, algorithm, found);
    }
}

AutoPtr<IProvider> ProviderList::FindByName(
    /* [in] */ const String& name)
{
    if (name.IsNull()) {
        return nullptr;
    }

    for (size_t i = 0; i < mProviders.size(); i++) {
        String known;
        if (FAILED(mProviders[i]->GetName(known))) {
            continue;
        }
        if (!known.IsNull() && known.Equals(name)) {
            return mProviders[i];
        }
    }
    return nullptr;
}

void ProviderList::FindServicesOf(
    /* [in] */ IProvider* provider,
    /* [in] */ const String& type,
    /* [in] */ const String& algorithm,
    /* [out] */ std::vector<ServiceOfProvider>& found)
{
    AutoPtr<ISet> services;
    if (FAILED(provider->GetServices(services)) || (nullptr == services)) {
        return;
    }

    AutoPtr<IIterator> it;
    if (FAILED(services->GetIterator(it)) || (nullptr == it)) {
        return;
    }

    Boolean hasNext = false;
    while (SUCCEEDED(it->HasNext(hasNext)) && hasNext) {
        AutoPtr<IInterface> object;
        if (FAILED(it->Next(object)) || (nullptr == object)) {
            break;
        }

        AutoPtr<IProviderService> service = IProviderService::Probe(object);
        if (nullptr == service) {
            continue;
        }

        String thisType;
        if (FAILED(service->GetType(thisType)) || thisType.IsNull() ||
                !thisType.Equals(type)) {
            continue;
        }

        String thisAlgorithm;
        if (FAILED(service->GetAlgorithm(thisAlgorithm)) || thisAlgorithm.IsNull() ||
                !thisAlgorithm.EqualsIgnoreCase(algorithm)) {
            continue;
        }

        ServiceOfProvider one;
        one.provider = provider;
        one.service = service;
        found.push_back(one);
    }
}

}  // namespace cca
}  // namespace security
}  // namespace como
