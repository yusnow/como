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

#ifndef COMO_UTIL_CPROPERTYPERMISSION_H_
#define COMO_UTIL_CPROPERTYPERMISSION_H_

#include "como/security/BasicPermission.h"
#include "_como_util_CPropertyPermission.h"

using como::security::BasicPermission;

namespace como {
namespace util {

/**
 * The two actions a property permission may stand for, as the bits this
 * kind keeps: java's PropertyPermission uses the same two bits (READ is 1,
 * WRITE is 2) and answers both of them when both were given.
 */
constexpr Integer PROPERTY_PERMISSION_READ = 1;
constexpr Integer PROPERTY_PERMISSION_WRITE = 2;

/**
 * Reads a list of actions the way java's PropertyPermission reads one: the
 * words "read" and "write", either case, separated by commas, with
 * whitespace around them tolerated. Answers a negative number when the text
 * is not such a list (a null or empty list is one of those: java keeps no
 * action for it and then refuses it).
 *
 * A comma on its own is not a word, so a list may not begin with a blank
 * group nor end with one - except that java's reading, which walks the text
 * backwards, does let a single comma stand right before the first word.
 */
inline Integer MaskOfPropertyActions(
    /* [in] */ const String& actions)
{
    if (actions.IsNull()) {
        return -1;
    }

    Integer mask = 0;
    Integer length = actions.GetLength();
    Integer from = 0;
    Boolean first = true;
    while (from <= length) {
        Integer comma = actions.IndexOf(',', from);
        Integer end = (comma < 0) ? length : comma;
        String word = actions.Substring(from, end).Trim();
        if (word.IsEmpty()) {
            // A blank group is not an action; only the one a single comma
            // standing at the very beginning leaves behind is tolerated.
            if (!(first && 0 == comma)) {
                return -1;
            }
        }
        else if (word.EqualsIgnoreCase("read")) {
            mask |= PROPERTY_PERMISSION_READ;
        }
        else if (word.EqualsIgnoreCase("write")) {
            mask |= PROPERTY_PERMISSION_WRITE;
        }
        else {
            return -1;
        }
        if (comma < 0) {
            break;
        }
        from = comma + 1;
        first = false;
    }
    return (0 == mask) ? -1 : mask;
}

Coclass(CPropertyPermission), public BasicPermission {
public:
    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const String& name,
        /* [in] */ const String& actioins);

    ECode GetActions(
        /* [out] */ String& actions) override;

    ECode Implies(
        /* [in] */ IPermission* permission,
        /* [out] */ Boolean& result) override;

private:
    // What this permission stands for: a reading of the setting, a writing
    // of it, or both.
    Integer mActions = 0;
};

inline ECode CPropertyPermission::Constructor(
    /* [in] */ const String& name,
    /* [in] */ const String& actioins)
{
    /**
     * The name is what the permission is, and it is handed down the way
     * java's PropertyPermission hands it to BasicPermission - this one
     * used to throw both away and construct with empty strings, which is
     * what left every property permission nameless and its implies
     * answering true for everything (B261).
     */
    FAIL_RETURN(BasicPermission::Constructor(name, actioins));

    /**
     * And the actions are what it allows: java's PropertyPermission keeps
     * them as two bits and answers IllegalArgumentException for a list that
     * is neither "read", "write" nor both (a list that is not there at all
     * is one of those, its mask staying empty).
     */
    Integer actions = MaskOfPropertyActions(actioins);
    if (actions < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mActions = actions;

    return NOERROR;
}

inline ECode CPropertyPermission::GetActions(
    /* [out] */ String& actions)
{
    // java answers the two words in this order whichever order they were
    // given in, and a permission always stands for at least one of them.
    if (PROPERTY_PERMISSION_READ == mActions) {
        actions = "read";
    }
    else if (PROPERTY_PERMISSION_WRITE == mActions) {
        actions = "write";
    }
    else {
        actions = "read,write";
    }
    return NOERROR;
}

inline ECode CPropertyPermission::Implies(
    /* [in] */ IPermission* permission,
    /* [out] */ Boolean& result)
{
    result = false;

    // The name decides first, the way java's BasicPermission.implies asks it:
    // the other must be of this very kind, and its name must stand under
    // this one's.
    Boolean byName = false;
    FAIL_RETURN(BasicPermission::Implies(permission, byName));
    if (!byName) {
        return NOERROR;
    }

    /**
     * Then this kind also asks what the other stands for: a permission to
     * read a setting does not allow writing it. java answers
     * (this.mask & that.mask) == that.mask, so both bits of the other have to
     * be here.
     */
    String thatActions;
    FAIL_RETURN(permission->GetActions(thatActions));
    Integer thatActionsMask = MaskOfPropertyActions(thatActions);
    if (thatActionsMask <= 0) {
        return NOERROR;
    }
    result = ((mActions & thatActionsMask) == thatActionsMask);

    return NOERROR;
}

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CPROPERTYPERMISSION_H_
