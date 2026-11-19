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

#ifndef COMO_UTIL_PROPERTY_H_
#define COMO_UTIL_PROPERTY_H_

#include <string>

#include "como/core/SyncObject.h"
#include "como.util.IProperty.h"

using como::core::SyncObject;

namespace como {
namespace util {

/**
 * The table behind IProperty.
 *
 * The table itself is not a member: it is one static per process, made the
 * first time anything asks for it and shared by every CProperty there is - and
 * therefore by every language runtime in the process, because they are all
 * looking at the same libcore.so. Two handles made from two runtimes are two
 * handles to one table; that is the whole of "process scope" here.
 *
 * Two rules the implementation keeps, both about not holding the lock while
 * something else runs:
 *
 *  - a reference a Set or a Remove displaces is released after the lock is
 *    dropped;
 *  - nothing that belongs to a stored object is called while the lock is held.
 */
class COM_PUBLIC Property
    : public SyncObject
    , public IProperty
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Nothing to do: the table is made when it is first asked for, so making a
     * handle to it costs a handle.
     */
    ECode Constructor();

    ECode Set(
        /* [in] */ const String& key,
        /* [in] */ IInterface* value) override;

    ECode Get(
        /* [in] */ const String& key,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode Remove(
        /* [in] */ const String& key,
        /* [out] */ Boolean& removed) override;

    ECode Clear() override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode SetIn(
        /* [in] */ Integer scope,
        /* [in] */ const String& key,
        /* [in] */ IInterface* value) override;

    ECode GetIn(
        /* [in] */ Integer scope,
        /* [in] */ const String& key,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode RemoveIn(
        /* [in] */ Integer scope,
        /* [in] */ const String& key,
        /* [out] */ Boolean& removed) override;

    ECode GetSizeIn(
        /* [in] */ Integer scope,
        /* [out] */ Integer& size) override;

    ECode ClearIn(
        /* [in] */ Integer scope) override;

    ECode GetOwnerId(
        /* [in] */ Integer scope,
        /* [out] */ Long& owner) override;

    ECode NewSession(
        /* [out] */ Long& session) override;

    ECode SetInOwner(
        /* [in] */ Integer scope,
        /* [in] */ Long owner,
        /* [in] */ const String& key,
        /* [in] */ IInterface* value) override;

    ECode GetInOwner(
        /* [in] */ Integer scope,
        /* [in] */ Long owner,
        /* [in] */ const String& key,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode RemoveInOwner(
        /* [in] */ Integer scope,
        /* [in] */ Long owner,
        /* [in] */ const String& key,
        /* [out] */ Boolean& removed) override;

    ECode GetSizeInOwner(
        /* [in] */ Integer scope,
        /* [in] */ Long owner,
        /* [out] */ Integer& size) override;

    ECode ClearInOwner(
        /* [in] */ Integer scope,
        /* [in] */ Long owner) override;

private:
    /*
     * The owner this handle belongs to in a scope: the runtime id for the
     * runtime and context scopes, the handle's own session for the session
     * scope, and 0 for the process scope - which is what makes the *In calls
     * mean "this handle's view" of a scope.
     */
    Long OwnerOf(
        /* [in] */ Integer scope);

    /* The session this handle was given when it was made. */
    Long mSession;

    /*
     * The key as the table keeps it: every byte the String holds, a NUL among
     * them being a byte like any other. A String that is nothing and a String
     * that is empty are both refused by Set and both miss in Get; the
     * conversion is the one place that says so.
     */
    static Boolean KeyOf(
        /* [in] */ const String& key,
        /* [out] */ std::string& found);
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_PROPERTY_H_
