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

#include "como/security/BasicPermission.h"

#include <comosp.h>

namespace como {
namespace security {

ECode BasicPermission::Implies(
    /* [in] */ IPermission* permission,
    /* [out] */ Boolean& result)
{
    /**
     * The name of this one is what decides, the way java's
     * BasicPermission.implies does (B261 - this one answered true for
     * everything): the other must be of the very same kind, and its name
     * must be this one's name, or stand under it - "a.*" covers every name
     * that starts "a.", and "*" covers everything.
     */
    result = false;
    if (nullptr == permission) {
        return NOERROR;
    }

    String myKind = Object::GetCoclassName((IObject*)this);
    String thatKind = Object::GetCoclassName(permission);
    if (myKind.IsEmpty() || myKind != thatKind) {
        return NOERROR;
    }

    AutoPtr<IPermission> asPermission;
    String myName;
    FAIL_RETURN(GetName(myName));
    String thatName;
    FAIL_RETURN(permission->GetName(thatName));
    if (thatName.Equals(myName)) {
        result = true;
        return NOERROR;
    }

    /**
     * The wildcard that covers everything is asked before anything about
     * the dots: java answers "*" implying a name without a dot in it the
     * same way (JDK probe: "*" implies "anything" and implies ".").
     */
    if (myName.Equals("*")) {
        result = true;
        return NOERROR;
    }
    Integer at = thatName.LastIndexOf('.');
    if (at < 0) {
        return NOERROR;
    }
    if (myName.EndsWith(".*")
            && thatName.StartsWith(myName.Substring(0, myName.GetLength() - 1))) {
        result = true;
        return NOERROR;
    }
    return NOERROR;
}

ECode BasicPermission::GetActions(
    /* [out] */ String& actions)
{
    actions = "";
    return NOERROR;
}

}  // namespace security
}  // namespace como
