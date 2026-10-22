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

#include "como/security/cca/Instance.h"
#include "como/security/cca/InstanceFactory.h"
#include "como/security/cca/ProviderList.h"
#include "como/security/cca/Providers.h"
#include <comolog.h>

using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace security {
namespace cca {

/* java's checkSuperClass(): a working is only the one that was asked for if it
 * is one of the class that was named. Named here by the interface the working
 * has to serve, and IID_IInterface is java's null - it asks for no check, since
 * every object serves it. */
static Boolean Serves(
    /* [in] */ IInterface* impl,
    /* [in] */ const InterfaceID& iid)
{
    if (iid == IID_IInterface) {
        return true;
    }
    return nullptr != impl->Probe(iid);
}

/* One service asked to make its working, wrapped together with the supplier
 * that offers it. Every way the asking can come to nothing - the service cannot
 * make one, or makes one that is not the one asked for - answers a failure, and
 * the walk goes on to the next supplier, which is what java's failover loop
 * does with the NoSuchAlgorithmException it gets. */
static ECode MakeOf(
    /* [in] */ const ServiceOfProvider& one,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInstance** instance)
{
    AutoPtr<IInterface> impl;
    FAIL_RETURN(one.service->NewInstance(impl));
    if (nullptr == impl) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    if (!Serves(impl, iid)) {
        return E_INTERFACE_NOT_FOUND_EXCEPTION;
    }

    AutoPtr<Instance> made = new Instance(impl, one.provider);
    IInstance* answer = (IInstance*)made.Get();
    REFCOUNT_ADD(answer);
    *instance = answer;
    return NOERROR;
}

/* The workings that stand for the given kind and name, asked in the order the
 * roll answered them; the first one that can be made is the answer. */
static ECode LookThrough(
    /* [in] */ const std::vector<ServiceOfProvider>& services,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInstance** instance)
{
    for (size_t i = 0; i < services.size(); i++) {
        if (SUCCEEDED(MakeOf(services[i], iid, instance))) {
            return NOERROR;
        }
    }
    return E_NULL_POINTER_EXCEPTION;
}

ECode InstanceFactory::GetInstance(
    /* [in] */ const String& type,
    /* [in] */ const InterfaceID& iid,
    /* [in] */ const String& algorithm,
    /* [out] */ IInstance** instance)
{
    if (nullptr == instance) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *instance = nullptr;

    if (type.IsNull() || algorithm.IsNull()) {
        Logger::E("InstanceFactory", "type == null || algorithm == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ProviderList> roll = Providers::CurrentProviderList();
    std::vector<ServiceOfProvider> services;
    roll->FindServices(nullptr, type, algorithm, services);

    return LookThrough(services, iid, instance);
}

ECode InstanceFactory::GetInstance(
    /* [in] */ const String& type,
    /* [in] */ const InterfaceID& iid,
    /* [in] */ const String& algorithm,
    /* [in] */ const String& provider,
    /* [out] */ IInstance** instance)
{
    if (nullptr == instance) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *instance = nullptr;

    if (provider.IsNull() || provider.IsEmpty()) {
        /* java refuses a name of nothing with IllegalArgumentException before
         * the roll is asked at all, "missing provider"; there is no separate
         * answer for a name that is nothing and for a name nothing answers. */
        Logger::E("InstanceFactory", "provider == null || provider == \"\"");
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ProviderList> roll = Providers::CurrentProviderList();
    AutoPtr<IProvider> supplier = roll->GetProvider(provider);
    if (nullptr == supplier) {
        Logger::E("InstanceFactory", "no such provider: %s", provider.string());
        return E_NULL_POINTER_EXCEPTION;
    }

    return GetInstance(type, iid, algorithm, supplier.Get(), instance);
}

ECode InstanceFactory::GetInstance(
    /* [in] */ const String& type,
    /* [in] */ const InterfaceID& iid,
    /* [in] */ const String& algorithm,
    /* [in] */ IProvider* provider,
    /* [out] */ IInstance** instance)
{
    if (nullptr == instance) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *instance = nullptr;

    if (nullptr == provider) {
        Logger::E("InstanceFactory", "provider == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    if (type.IsNull() || algorithm.IsNull()) {
        Logger::E("InstanceFactory", "type == null || algorithm == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    std::vector<ServiceOfProvider> services;
    AutoPtr<ProviderList> roll = Providers::CurrentProviderList();
    roll->FindServices(provider, type, algorithm, services);

    return LookThrough(services, iid, instance);
}

}  // namespace cca
}  // namespace security
}  // namespace como
