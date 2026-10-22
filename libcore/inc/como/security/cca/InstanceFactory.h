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

#ifndef COMO_SECURITY_CCA_INSTANCEFACTORY_H_
#define COMO_SECURITY_CCA_INSTANCEFACTORY_H_

#include "como.security.IProvider.h"
#include "como.security.cca.IInstance.h"
#include <comosp.h>

namespace como {
namespace security {
namespace cca {

/**
 * The looking up of one working by the kind it belongs to and by its name, the
 * counterpart of sun.security.jca.GetInstance, see libcore/luni
 * sun/security/jca/GetInstance.java and java/security/Provider.java.
 *
 * The three ways of asking are java's three: among the suppliers that are on
 * the roll in the order they were registered, among those of one named
 * supplier, or among those of one supplier handed in. Each of them answers the
 * working together with the supplier it came from, wrapped in an Instance.
 *
 * What the roll answers for a working is a service, and a service makes the
 * working - a new one every time, so that two callers are handed two workings
 * of their own. A service that cannot make one, or that makes one that does not
 * serve the interface that was asked for, is passed over and the next supplier
 * offering the same working is asked, which is how java falls over from one
 * supplier to the next; only when no supplier can answer does the lookup fail,
 * and it then answers E_NULL_POINTER_EXCEPTION, the same answer a roll that
 * offers no such working gives.
 *
 * The interface asked for plays the part of the class java passes: it says what
 * the working must be, and a working that does not serve it is not the one that
 * was asked for. Asking for IID_IInterface asks for no such check, which is
 * java's null class.
 *
 * A kind, a name or a supplier that is nothing is refused with
 * E_NULL_POINTER_EXCEPTION, the same answer no supplier offering the working
 * gets; java tells the three apart by which exception it throws, and the
 * contract these calls answer on has one answer for all of them.
 */
class COM_PUBLIC InstanceFactory
{
public:
    /**
     * Looks the working up among the suppliers on the roll, in the order they
     * were registered.
     */
    static ECode GetInstance(
        /* [in] */ const String& type,
        /* [in] */ const InterfaceID& iid,
        /* [in] */ const String& algorithm,
        /* [out] */ IInstance** instance);

    /**
     * Looks the working up among the workings of the supplier of the given
     * name, that name being the one IProvider::GetName() answers.
     */
    static ECode GetInstance(
        /* [in] */ const String& type,
        /* [in] */ const InterfaceID& iid,
        /* [in] */ const String& algorithm,
        /* [in] */ const String& provider,
        /* [out] */ IInstance** instance);

    /**
     * Looks the working up among the workings of the given supplier.
     */
    static ECode GetInstance(
        /* [in] */ const String& type,
        /* [in] */ const InterfaceID& iid,
        /* [in] */ const String& algorithm,
        /* [in] */ IProvider* provider,
        /* [out] */ IInstance** instance);
};

}  // namespace cca
}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_CCA_INSTANCEFACTORY_H_
