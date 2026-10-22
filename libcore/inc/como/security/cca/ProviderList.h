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

#ifndef COMO_SECURITY_CCA_PROVIDERLIST_H_
#define COMO_SECURITY_CCA_PROVIDERLIST_H_

#include "como/core/SyncObject.h"
#include "como.security.IProvider.h"
#include "como.security.IProviderService.h"
#include "como.security.cca.IProviderList.h"
#include "como.util.IList.h"
#include <comosp.h>
#include <vector>

using como::core::SyncObject;
using como::util::IList;

namespace como {
namespace security {
namespace cca {

/**
 * One working together with the supplier that offers it, as the roll answers
 * them while a working is looked for.
 *
 * java keeps the same pair implicit: ProviderList.getService() walks the
 * suppliers and answers the Service, which knows its own provider. COMO's
 * service does not have to, so the walk that finds it carries the supplier
 * along - which is also what the answer of a successful lookup is made of.
 */
struct ServiceOfProvider
{
    AutoPtr<IProvider> provider;

    AutoPtr<IProviderService> service;
};

/**
 * The roll of suppliers that are registered, the counterpart of
 * sun.security.jca.ProviderList, see libcore/luni
 * sun/security/jca/ProviderList.java and java/security/Provider.java.
 *
 * The order is the order the suppliers were registered in, and it is the whole
 * point of the roll: a working offered by more than one supplier is answered by
 * the one that was registered first, so that what a caller is given does not
 * depend on the order things happen in. java keeps its roll immutable and swaps
 * a new one in when something is registered; the roll kept here may be changed
 * in place, and every read takes its lock, so a lookup is never answered out of
 * a half-changed roll.
 *
 * The roll of a running process is held by Providers, which is also where the
 * registering is done; one of these may be made and handed over as well.
 */
class COM_PUBLIC ProviderList
    : public SyncObject
    , public IProviderList
{
public:
    COMO_INTERFACE_DECL();

    ProviderList();

    ECode Providers(
        /* [out] */ AutoPtr<IList>& providers) override;

    /**
     * Answers how many suppliers are on the roll.
     */
    Integer Size();

    /**
     * Answers the supplier at the given place, the first being 0, or nothing
     * when there is no such place.
     */
    AutoPtr<IProvider> Get(
        /* [in] */ Integer index);

    /**
     * Answers the supplier known by the given name, or nothing when the roll
     * holds none of that name.
     */
    AutoPtr<IProvider> GetProvider(
        /* [in] */ const String& name);

    /**
     * Puts the supplier on the roll at the given place, the first being 0; a
     * place past the end puts it last. A supplier whose name is already on the
     * roll is not put on twice, which is what java's
     * Security.insertProviderAt() does with the place it is given.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the supplier is null.
     */
    ECode InsertProviderAt(
        /* [in] */ IProvider* provider,
        /* [in] */ Integer position,
        /* [out] */ Boolean& added);

    /**
     * Takes the supplier known by the given name off the roll.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the name is null.
     */
    ECode RemoveProvider(
        /* [in] */ const String& name,
        /* [out] */ Boolean& removed);

    /**
     * Answers every working that stands for the given kind and the given
     * name, in the order the roll asks the suppliers, together with the
     * supplier offering each of them. The given supplier narrows the walk down
     * to the workings it offers; nothing walks the whole roll.
     *
     * The first of them is what java's ProviderList.getService() answers; the
     * whole of them is what a lookup falls over to when the first cannot make
     * a working.
     *
     * The kind is matched as it stands (java keeps the kinds as they are
     * named), the name of the working without regard to case (java upper-cases
     * it before comparing), which is how a caller may name "md5" and be given
     * MD5.
     */
    void FindServices(
        /* [in] */ IProvider* provider,
        /* [in] */ const String& type,
        /* [in] */ const String& algorithm,
        /* [out] */ std::vector<ServiceOfProvider>& found);

private:
    /* The supplier known by the given name, taken without the lock: every
     * caller of it holds the lock already. */
    AutoPtr<IProvider> FindByName(
        /* [in] */ const String& name);

    void FindServicesOf(
        /* [in] */ IProvider* provider,
        /* [in] */ const String& type,
        /* [in] */ const String& algorithm,
        /* [out] */ std::vector<ServiceOfProvider>& found);

    std::vector<AutoPtr<IProvider>> mProviders;
};

}  // namespace cca
}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_CCA_PROVIDERLIST_H_
