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

#ifndef COMO_SECURITY_CCA_PROVIDERS_H_
#define COMO_SECURITY_CCA_PROVIDERS_H_

#include "como.security.IProvider.h"
#include "como.security.cca.IProviderList.h"
#include "como/security/cca/ProviderList.h"
#include <comosp.h>

namespace como {
namespace security {
namespace cca {

/**
 * The roll of suppliers the process has, the counterpart of
 * sun.security.jca.Providers together with the part of java.security.Security
 * that keeps the registering, see libcore/luni
 * sun/security/jca/Providers.java and java/security/Security.java.
 *
 * In java the roll lives in Security, which owns the providers that were
 * registered and hands a ProviderList over to whoever asks to look a working
 * up; Providers is the viewpoint from the looking-up side. COMO has no
 * Security yet, so the roll and the three ways of changing it are kept here,
 * with the order java keeps: the supplier registered first is the one asked
 * first, and a name already on the roll is not put on twice.
 *
 * A process that registers nothing has an empty roll, which is a roll all the
 * same: asking it for a working answers that no supplier offers one.
 */
class COM_PUBLIC Providers
{
public:
    /**
     * Answers the roll in force, which is what java's
     * Providers.getProviderList() answers.
     */
    static AutoPtr<IProviderList> GetProviderList();

    /**
     * Answers the same roll as the thing it is, which is what a lookup needs:
     * the roll is walked and asked in order, and that is not part of the
     * contract IProviderList holds.
     */
    static AutoPtr<ProviderList> CurrentProviderList();

    /**
     * Makes the given roll the one in force, which is what java's
     * Providers.setProviderList() does. Nothing is copied: the roll handed in
     * is the roll that is asked from then on.
     */
    static ECode SetProviderList(
        /* [in] */ ProviderList* list);

    /**
     * Puts the supplier on the roll after the ones that are already there,
     * which is what java's Security.addProvider() does. Answers through added
     * whether it went on: a supplier of that name that is on the roll already
     * is not put on twice.
     */
    static ECode AddProvider(
        /* [in] */ IProvider* provider,
        /* [out] */ Boolean& added);

    /**
     * Puts the supplier on the roll at the given place, the first being 0; a
     * place past the end puts it last. Answers through added whether it went
     * on, for the reason above.
     */
    static ECode InsertProviderAt(
        /* [in] */ IProvider* provider,
        /* [in] */ Integer position,
        /* [out] */ Boolean& added);

    /**
     * Takes the supplier known by the given name off the roll, which is what
     * java's Security.removeProvider() does. Answers through removed whether
     * one was there to take off, and E_NULL_POINTER_EXCEPTION when the name is
     * null - the same two answers the roll itself gives.
     */
    static ECode RemoveProvider(
        /* [in] */ const String& name,
        /* [out] */ Boolean& removed);
};

}  // namespace cca
}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_CCA_PROVIDERS_H_
