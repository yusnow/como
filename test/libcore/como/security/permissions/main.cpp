/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
 */

#include <gtest/gtest.h>

#include <comosp.h>
#include "como.security.CPermissions.h"
#include "como.security.IPermissionCollection.h"
#include "como.security.IPermission.h"
#include "como.util.CPropertyPermission.h"
#include "como.util.IEnumeration.h"
#include "como.core.CRuntimePermission.h"

using namespace como;
using como::security::CPermissions;
using como::security::IPermission;
using como::security::IPermissionCollection;
using como::security::IID_IPermissionCollection;
using como::util::CPropertyPermission;
using como::util::IEnumeration;
using como::security::IID_IPermission;
using como::util::IID_IEnumeration;
using como::core::CRuntimePermission;

namespace {

AutoPtr<IPermissionCollection> NewPermissions()
{
    AutoPtr<IPermissionCollection> made;
    CPermissions::New(IID_IPermissionCollection, (IInterface**)&made);
    return made;
}

AutoPtr<IPermission> PropertyOf(
    /* [in] */ const char* name,
    /* [in] */ const char* actions)
{
    AutoPtr<IInterface> made;
    CPropertyPermission::New(String(name), String(actions),
            IID_IPermission, (IInterface**)&made);
    AutoPtr<IPermission> asPermission =
            (IPermission*)(IObject*)IInterface::Probe(made);
    return asPermission;
}

AutoPtr<IPermission> RuntimeOf(
    /* [in] */ const char* name)
{
    AutoPtr<IInterface> made;
    CRuntimePermission::New(String(name), IID_IPermission,
            (IInterface**)&made);
    AutoPtr<IPermission> asPermission =
            (IPermission*)(IObject*)IInterface::Probe(made);
    return asPermission;
}

}

/**
 * B261: a collection is read-only from the moment setReadOnly is called and
 * before that it is not - which is the opposite of what this one answered
 * (true always), and what java's PermissionCollection answers.
 */
TEST(PermissionsTest, ACollectionIsReadOnlyFromWhenItIsToldSo)
{
    AutoPtr<IPermissionCollection> collection = NewPermissions();
    ASSERT_TRUE(nullptr != collection.Get());

    Boolean readonly = true;
    EXPECT_EQ(NOERROR, collection->IsReadOnly(readonly));
    EXPECT_FALSE(readonly) << "a fresh collection is not read-only";

    EXPECT_EQ(NOERROR, collection->SetReadOnly());

    EXPECT_EQ(NOERROR, collection->IsReadOnly(readonly));
    EXPECT_TRUE(readonly) << "and it is, from the moment it was told";
}

/**
 * B261: what was added is held, and the collection answers implies by asking
 * every one of them - a permission that one of them implies is implied, and
 * one that none of them implies is not.
 */
TEST(PermissionsTest, WhatWasAddedIsHeldAndIsWhatImpliesIsAskedOf)
{
    AutoPtr<IPermissionCollection> collection = NewPermissions();
    ASSERT_TRUE(nullptr != collection.Get());

    AutoPtr<IPermission> a = PropertyOf("a", "read");
    AutoPtr<IPermission> bStar = PropertyOf("b.*", "read");
    ASSERT_TRUE(nullptr != a.Get());
    ASSERT_TRUE(nullptr != bStar.Get());

    EXPECT_EQ(NOERROR, collection->Add(a));
    EXPECT_EQ(NOERROR, collection->Add(bStar));

    Boolean implied = true;
    EXPECT_EQ(NOERROR, collection->Implies(PropertyOf("a", "read"), implied));
    EXPECT_TRUE(implied) << "the one named a, with the action held, is implied";

    // The actions are asked as well: a permission to read a setting does not
    // allow writing it (java's PropertyPermission.implies answers
    // (this.mask & that.mask) == that.mask). This row used to expect true,
    // back when a property permission kept no actions at all.
    EXPECT_EQ(NOERROR, collection->Implies(PropertyOf("a", "write"), implied));
    EXPECT_FALSE(implied) << "but reading the setting is not writing it";

    EXPECT_EQ(NOERROR, collection->Implies(PropertyOf("b.c", "read"), implied));
    EXPECT_TRUE(implied) << "b.c, read, is implied by b.*";

    EXPECT_EQ(NOERROR, collection->Implies(PropertyOf("b.c", "write"), implied));
    EXPECT_FALSE(implied) << "but b.* was only for reading";

    EXPECT_EQ(NOERROR, collection->Implies(PropertyOf("b", "read"), implied));
    EXPECT_FALSE(implied) << "b itself is not under b.*";

    EXPECT_EQ(NOERROR, collection->Implies(PropertyOf("c", "read"), implied));
    EXPECT_FALSE(implied) << "and c is under nothing held";

    EXPECT_EQ(NOERROR, collection->Implies(nullptr, implied));
    EXPECT_FALSE(implied) << "and nothing is implied by no permission";

    // What was held comes back out of the enumeration, the way java hands
    // the elements back.
    AutoPtr<IEnumeration> elements;
    ASSERT_EQ(NOERROR, collection->GetElements(elements));
    ASSERT_TRUE(nullptr != elements.Get());
    Integer seen = 0;
    Boolean more = false;
    while (true) {
        EXPECT_EQ(NOERROR, elements->HasMoreElements(more));
        if (!more) {
            break;
        }
        AutoPtr<IInterface> one;
        EXPECT_EQ(NOERROR, elements->NextElement(one));
        EXPECT_TRUE(nullptr != one.Get());
        seen++;
    }
    EXPECT_EQ(2, seen) << "both of what was added comes back";
}

/**
 * B261: what is added to a read-only collection is refused, and what is
 * added from a place holding nothing is refused the way java refuses it.
 */
TEST(PermissionsTest, WhatIsAddedToAReadOnlyCollectionIsRefused)
{
    AutoPtr<IPermissionCollection> collection = NewPermissions();
    ASSERT_TRUE(nullptr != collection.Get());
    collection->SetReadOnly();

    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
              collection->Add(PropertyOf("a", "read")))
            << "nothing is added to a read-only collection";

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, collection->Add(nullptr));
}

/**
 * B261: the name of a basic permission is what implies, the way java's
 * BasicPermission.implies answers it (JDK probe on every row): the very
 * same name, or a name standing under a wildcard - "*" under everything,
 * "a.*" under everything that starts "a." and not under "a" itself - and
 * only between two permissions of the very same kind.
 */
TEST(PermissionsTest, WhatTheNameOfABasicPermissionImplies)
{
    struct Row {
        const char* mine;
        const char* that;
        Boolean implied;
        bool thatIsRuntime;
    };
    static const Row ROWS[] = {
        { "a", "a", true, false },
        { "a", "b", false, false },
        { "*", "anything", true, false },
        { "a.*", "a.b", true, false },
        { "a.*", "a", false, false },
        { "a.*", "b.c", false, false },
        { "a.b", "a.b.c", false, false },
        { "a.b.*", "a.b", false, false },
        { "a.b.*", "a.b.c", true, false },
        { "a.*", "a.b", false, true },   // another kind, same name
        { "a.b", "a.b", false, true },   // another kind, same name
    };

    for (Integer i = 0; i < (Integer)(sizeof(ROWS) / sizeof(ROWS[0])); i++) {
        AutoPtr<IPermission> mine = PropertyOf(ROWS[i].mine, "read");
        AutoPtr<IPermission> that = ROWS[i].thatIsRuntime
                ? RuntimeOf(ROWS[i].that)
                : PropertyOf(ROWS[i].that, "read");
        ASSERT_TRUE(nullptr != mine.Get()) << ROWS[i].mine;
        ASSERT_TRUE(nullptr != that.Get()) << ROWS[i].that;

        Boolean implied = true;
        EXPECT_EQ(NOERROR, mine->Implies(that, implied))
                << "row " << ROWS[i].mine << " over " << ROWS[i].that;
        EXPECT_EQ(ROWS[i].implied, implied)
                << "row " << ROWS[i].mine << " over " << ROWS[i].that;

        EXPECT_EQ(NOERROR, mine->Implies(nullptr, implied))
                << "row " << ROWS[i].mine << " over nothing";
        EXPECT_FALSE(implied) << "nothing implies nothing";
    }
}
