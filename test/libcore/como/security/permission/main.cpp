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

/**
 * What is asked of a permission: IPermission, the counterpart of
 * java.security.Permission, and of a gathering of permissions,
 * IPermissionCollection, the counterpart of java.security.PermissionCollection.
 *
 * A permission is a name and, where the kind stands for actions, a list of
 * them; whether one permission allows whatever another one allows is settled
 * by the kind. This tree has two kinds: CRuntimePermission (a basic
 * permission, which is a name alone) and CPropertyPermission (a name plus
 * "read" and "write"). What is asserted below is what java answers, taken
 * from a probe of the JDK on the same rows.
 *
 * The true rows are given as tables and checked with EXPECT rather than
 * ASSERT: one wrong row must not hide the ones after it.
 */
#include "como.core.CRuntimePermission.h"
#include "como.security.CPermissions.h"
#include "como.security.IGuard.h"
#include "como.security.IPermission.h"
#include "como.security.IPermissionCollection.h"
#include "como.util.CPropertyPermission.h"
#include "como.util.IEnumeration.h"
#include "libcore.h"
#include <comoobj.h>

#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>

using namespace como;
using como::core::CID_CRuntimePermission;
using como::core::CRuntimePermission;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::security::CID_CPermissions;
using como::security::CPermissions;
using como::security::IGuard;
using como::security::IID_IGuard;
using como::security::IID_IPermission;
using como::security::IID_IPermissionCollection;
using como::security::IPermission;
using como::security::IPermissionCollection;
using como::util::CID_CPropertyPermission;
using como::util::CPropertyPermission;
using como::util::IEnumeration;

namespace {

/**
 * The id something is asked by is not a number somebody made up: it is the
 * CityHash128 of its fully qualified name, together with the component the
 * name belongs to. como/runtime/util/comoobj.cpp answers all three of them
 * from the names alone - ComponentIDfromName for the module, CoclassIDfromName
 * for a coclass and InterfaceIDfromName for an interface - so a client that
 * knows only the names reaches the same things the generated IID_* and CID_*
 * constants name. Everything here is asked of libcore, and every call in this
 * file asks for its interface by name for that reason.
 *
 * The one id that is not a hash of a name is IID_IInterface, the reserved
 * {00000000-0000-0000-0000-000000000001} the runtime hands out itself, so that
 * one is still taken as it is.
 */
const ComponentID& TheComponent()
{
    static const ComponentID component = ComponentIDfromName(String("libcore"),
            "http://como.org/component/library/libcore.so");
    return component;
}

InterfaceID TheInterfaceIDOf(
    /* [in] */ const String& name)
{
    return InterfaceIDfromName(name, &TheComponent());
}

CoclassID TheCoclassIDOf(
    /* [in] */ const String& name)
{
    return CoclassIDfromName(name, &TheComponent());
}

/** The permission to read and write the named setting, or nothing. */
AutoPtr<IPermission> PropertyOf(
    /* [in] */ const String& name,
    /* [in] */ const String& actions)
{
    AutoPtr<IInterface> made;
    if (FAILED(CPropertyPermission::New(name, actions,
            TheInterfaceIDOf("como::security::IPermission"),
            (IInterface**)&made))) {
        return nullptr;
    }
    return IPermission::Probe(made);
}

/** A basic permission, which stands for its name alone. */
AutoPtr<IPermission> RuntimeOf(
    /* [in] */ const String& name)
{
    AutoPtr<IInterface> made;
    if (FAILED(CRuntimePermission::New(name,
            TheInterfaceIDOf("como::security::IPermission"),
            (IInterface**)&made))) {
        return nullptr;
    }
    return IPermission::Probe(made);
}

/** A gathering of permissions of many kinds, the general one. */
AutoPtr<IPermissionCollection> NewGathering()
{
    AutoPtr<IInterface> made;
    if (FAILED(CPermissions::New(
            TheInterfaceIDOf("como::security::IPermissionCollection"),
            (IInterface**)&made))) {
        return nullptr;
    }
    return IPermissionCollection::Probe(made);
}

/** Every permission a gathering holds, written as "name/actions", sorted. */
std::vector<std::string> HeldBy(
    /* [in] */ const AutoPtr<IPermissionCollection>& gathering)
{
    std::vector<std::string> held;
    if (nullptr == gathering.Get()) {
        return held;
    }
    AutoPtr<IEnumeration> elements;
    if (FAILED(gathering->GetElements(elements)) || nullptr == elements.Get()) {
        return held;
    }
    Boolean more = false;
    while (SUCCEEDED(elements->HasMoreElements(more)) && more) {
        AutoPtr<IInterface> one;
        if (FAILED(elements->NextElement(one))) {
            break;
        }
        AutoPtr<IPermission> permission = IPermission::Probe(one);
        if (nullptr == permission.Get()) {
            continue;
        }
        String name, actions;
        permission->GetName(name);
        permission->GetActions(actions);
        held.push_back(std::string(nullptr == name.string() ? "~" : name.string())
                + "/"
                + std::string(nullptr == actions.string() ? "~" : actions.string()));
    }
    std::sort(held.begin(), held.end());
    return held;
}

/** Whether the one allows whatever the other allows. */
Boolean Implied(
    /* [in] */ IPermission* mine,
    /* [in] */ IPermission* other)
{
    Boolean implied = true;
    EXPECT_EQ(NOERROR, mine->Implies(other, implied));
    return implied;
}

/** Whether a gathering allows the given permission. */
Boolean AllowedBy(
    /* [in] */ IPermissionCollection* gathering,
    /* [in] */ IPermission* permission)
{
    Boolean implied = true;
    EXPECT_EQ(NOERROR, gathering->Implies(permission, implied));
    return implied;
}

}  // namespace

/**
 * A permission is its name: the one given at the construction is the one
 * answered back, whatever it looks like - a word, a name with dots in it,
 * the wildcard, a lone dot. java's Permission does not read anything into
 * the name; what it stands for is the kind's business.
 */
TEST(PermissionTest, ANameIsWhatAPermissionIs)
{
    struct Row {
        const char* name;
        const char* actions;
        bool isProperty;
    };
    static const Row ROWS[] = {
        { "user.language", "read", true },
        { "user.timeZone", "write", true },
        { "*", "read", true },
        { "a.*", "read,write", true },
        { ".", "read", true },
        { "createClassLoader", "", false },
        { "accessClassInPackage.como.core", "", false },
        { "*", "", false },
        { ".", "", false },
    };

    for (const Row& row : ROWS) {
        AutoPtr<IPermission> permission = row.isProperty
                ? PropertyOf(row.name, row.actions)
                : RuntimeOf(row.name);
        ASSERT_TRUE(nullptr != permission.Get()) << row.name;

        String name;
        EXPECT_EQ(NOERROR, permission->GetName(name)) << row.name;
        EXPECT_FALSE(name.IsNull()) << row.name;
        EXPECT_STREQ(row.name, name.string()) << row.name;
    }
}

/**
 * A name that is not there at all is not a name: java's Permission answers a
 * NullPointerException for it, and asks it before anything about the actions
 * (java's PropertyPermission hands the name to BasicPermission first, so a
 * null name with a list of actions that are not read or write is still the
 * name that is refused).
 */
TEST(PermissionTest, NoNameAtAllIsRefused)
{
    AutoPtr<IInterface> made;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPropertyPermission::New(
            String(), String("read"), IID_IPermission, (IInterface**)&made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPropertyPermission::New(
            String(), String("read, write"), IID_IPermission,
            (IInterface**)&made));
    EXPECT_EQ(nullptr, made.Get());

    // The name is refused before the actions are read: what is wrong with
    // both is still answered as the name.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPropertyPermission::New(
            String(), String("nonsense"), IID_IPermission,
            (IInterface**)&made));
    EXPECT_EQ(nullptr, made.Get());

    AutoPtr<IInterface> runtime;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CRuntimePermission::New(
            String(), IID_IPermission, (IInterface**)&runtime));
    EXPECT_EQ(nullptr, runtime.Get());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CRuntimePermission::New(
            String(), String("read"), IID_IPermission, (IInterface**)&runtime));
    EXPECT_EQ(nullptr, runtime.Get());
}

/**
 * A property permission stands for its actions, and answers them back in the
 * order java answers them in ("read,write", whichever order they were given
 * in). The words are case insensitive and the whitespace around them is not
 * part of them.
 */
TEST(PermissionTest, TheActionsOfAPropertyPermissionAreWhatItStandsFor)
{
    struct Row {
        const char* given;
        const char* answered;
    };
    static const Row ROWS[] = {
        { "read", "read" },
        { "write", "write" },
        { "read,write", "read,write" },
        { "write,read", "read,write" },
        { "Read", "read" },
        { "WRITE", "write" },
        { "READ, WRITE", "read,write" },
        { " read ", "read" },
        { "read , write", "read,write" },
        { "read\t,\nwrite", "read,write" },
        { "read, write, read", "read,write" },
        { ",read", "read" },
    };

    for (const Row& row : ROWS) {
        AutoPtr<IPermission> permission = PropertyOf("user.language", row.given);
        ASSERT_TRUE(nullptr != permission.Get()) << "[" << row.given << "]";

        String actions;
        EXPECT_EQ(NOERROR, permission->GetActions(actions)) << "[" << row.given << "]";
        EXPECT_FALSE(actions.IsNull()) << "[" << row.given << "]";
        EXPECT_STREQ(row.answered, actions.string()) << "[" << row.given << "]";
    }
}

/**
 * A list of actions that is not "read", "write" or both is refused, the way
 * java's PropertyPermission refuses one with an IllegalArgumentException. A
 * list that is not there at all is one of those: no action is read out of it,
 * and a permission that stands for no action is not a permission.
 */
TEST(PermissionTest, ActionsThatAreNotReadOrWriteAreRefused)
{
    static const char* REFUSED[] = {
        "", "execute", "read,execute", "read write", "readonly", "re ad",
        "read,", "read,,", ",,read", " , read", "read , ", ",", " , ", "writex",
    };

    for (const char* actions : REFUSED) {
        AutoPtr<IInterface> made;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CPropertyPermission::New(
                String("a"), String(actions), IID_IPermission,
                (IInterface**)&made)) << "[" << actions << "]";
        EXPECT_EQ(nullptr, made.Get()) << "[" << actions << "]";
    }

    // A list that is not there at all is not a list of actions either.
    AutoPtr<IInterface> made;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CPropertyPermission::New(
            String("a"), String(), IID_IPermission, (IInterface**)&made));
    EXPECT_EQ(nullptr, made.Get());
}

/**
 * A basic permission stands for its name alone: java's BasicPermission keeps
 * no actions and answers the empty text from getActions() whichever
 * construction was used. Nothing about the actions is read, so anything may
 * be written there - even a list that a property permission would refuse.
 */
TEST(PermissionTest, ABasicPermissionKeepsNoActions)
{
    struct Row {
        const char* name;
        bool withActions;
    };
    static const Row ROWS[] = {
        { "createClassLoader", false },
        { "createClassLoader", true },
        { "*", false },
        { "a.b", true },
    };

    for (const Row& row : ROWS) {
        AutoPtr<IInterface> made;
        ECode ec = row.withActions
                ? CRuntimePermission::New(String(row.name), String("anything"),
                        IID_IPermission, (IInterface**)&made)
                : CRuntimePermission::New(String(row.name), IID_IPermission,
                        (IInterface**)&made);
        ASSERT_EQ(NOERROR, ec) << row.name;
        AutoPtr<IPermission> permission = IPermission::Probe(made);
        ASSERT_TRUE(nullptr != permission.Get()) << row.name;

        String actions;
        EXPECT_EQ(NOERROR, permission->GetActions(actions)) << row.name;
        EXPECT_FALSE(actions.IsNull()) << row.name;
        EXPECT_STREQ("", actions.string()) << row.name;
    }
}

/**
 * What the name of a basic permission allows, the way java's
 * BasicPermission.implies answers it: the same name, or a name that stands
 * under a wildcard - "*" covers everything, "a.*" covers every name that
 * starts "a." and not "a" itself, "a.b" does not cover "a.b.c" - and a
 * permission that is not there at all is allowed by nothing.
 */
TEST(PermissionTest, WhatTheNameOfABasicPermissionAllows)
{
    struct Row {
        const char* mine;
        const char* that;
        Boolean implied;
    };
    static const Row ROWS[] = {
        { "a", "a", true },
        { "a", "b", false },
        { "a", "a.b", false },
        { "*", "anything", true },
        { "*", "a.b", true },
        { "a.*", "a.b", true },
        { "a.*", "a", false },
        { "a.*", "b.c", false },
        { "a.b", "a.b.c", false },
        { "a.b.*", "a.b", false },
        { "a.b.*", "a.b.c", true },
        { ".", ".", true },
    };

    for (const Row& row : ROWS) {
        AutoPtr<IPermission> mine = RuntimeOf(row.mine);
        AutoPtr<IPermission> that = RuntimeOf(row.that);
        ASSERT_TRUE(nullptr != mine.Get()) << row.mine;
        ASSERT_TRUE(nullptr != that.Get()) << row.that;

        EXPECT_EQ(row.implied, Implied(mine, that))
                << "[" << row.mine << "] over [" << row.that << "]";
        EXPECT_FALSE(Implied(mine, nullptr))
                << "[" << row.mine << "] over nothing";
    }
}

/**
 * A property permission asks for the actions as well as the name, the way
 * java's PropertyPermission.implies answers (this.mask & that.mask) ==
 * that.mask: what is held has to stand for at least what is asked for, so a
 * permission to read a setting does not allow writing it, and one to write it
 * does not allow reading it.
 */
TEST(PermissionTest, WhatTheNameAndTheActionsOfAPropertyPermissionAllow)
{
    struct Row {
        const char* mineName;
        const char* mineActions;
        const char* thatName;
        const char* thatActions;
        Boolean implied;
    };
    static const Row ROWS[] = {
        { "a", "read", "a", "read", true },
        { "a", "read", "a", "write", false },
        { "a", "write", "a", "read", false },
        { "a", "read,write", "a", "read", true },
        { "a", "read,write", "a", "write", true },
        { "a", "read", "a", "read,write", false },
        { "a", "write", "a", "read,write", false },
        { "a", "read,write", "a", "read,write", true },
        { "a.*", "read", "a.b", "read", true },
        { "a.*", "read", "a.b", "write", false },
        { "a.*", "read,write", "a.b", "read,write", true },
        { "*", "write", "a", "write", true },
        { "*", "write", "a", "read", false },
        { "a", "read", "a.*", "read", false },
        { "a", "read", "b", "read", false },
        { "a", "read", "a.b", "read", false },
    };

    for (const Row& row : ROWS) {
        AutoPtr<IPermission> mine = PropertyOf(row.mineName, row.mineActions);
        AutoPtr<IPermission> that = PropertyOf(row.thatName, row.thatActions);
        ASSERT_TRUE(nullptr != mine.Get()) << row.mineName;
        ASSERT_TRUE(nullptr != that.Get()) << row.thatName;

        EXPECT_EQ(row.implied, Implied(mine, that))
                << "[" << row.mineName << "/" << row.mineActions << "] over ["
                << row.thatName << "/" << row.thatActions << "]";
        EXPECT_FALSE(Implied(mine, nullptr))
                << "[" << row.mineName << "/" << row.mineActions
                << "] over nothing";
    }
}

/**
 * Only a permission of the very same kind is allowed by another: what
 * "createClassLoader" allows has nothing to do with what a property
 * permission allows, even when the names are the same, and the wildcard of
 * one kind does not reach into another kind either.
 */
TEST(PermissionTest, OnlyAPermissionOfTheSameKindAllows)
{
    AutoPtr<IPermission> runtimeA = RuntimeOf("a");
    AutoPtr<IPermission> runtimeStar = RuntimeOf("*");
    AutoPtr<IPermission> propertyA = PropertyOf("a", "read");
    AutoPtr<IPermission> propertyStar = PropertyOf("*", "read");
    ASSERT_TRUE(nullptr != runtimeA.Get());
    ASSERT_TRUE(nullptr != runtimeStar.Get());
    ASSERT_TRUE(nullptr != propertyA.Get());
    ASSERT_TRUE(nullptr != propertyStar.Get());

    EXPECT_FALSE(Implied(runtimeA, propertyA));
    EXPECT_FALSE(Implied(runtimeStar, propertyA));
    EXPECT_FALSE(Implied(propertyA, runtimeA));
    EXPECT_FALSE(Implied(propertyStar, runtimeA));
}

/**
 * A permission is a guard: it stands before something and decides whether it
 * may be reached. No security manager is in force in this tree (there is no
 * coclass of ISecurityManager yet, and java's Permission.checkGuard does
 * nothing when none is installed), so the guard lets everything through -
 * including nothing at all, which java's checkGuard also allows.
 */
TEST(PermissionTest, AGuardLetsEverythingThroughWhileNoManagerIsInForce)
{
    AutoPtr<IPermission> permission = PropertyOf("user.language", "read");
    ASSERT_TRUE(nullptr != permission.Get());

    EXPECT_EQ(NOERROR, permission->CheckGuard(nullptr));
    AutoPtr<IPermission> other = RuntimeOf("createClassLoader");
    ASSERT_TRUE(nullptr != other.Get());
    EXPECT_EQ(NOERROR, permission->CheckGuard(other));

    // Every permission is a guard, the basic ones included: java's Permission
    // implements Guard and the kinds are built on it.
    AutoPtr<IGuard> runtimeGuard = IGuard::Probe(other);
    EXPECT_TRUE(nullptr != runtimeGuard.Get())
            << "a permission that is not a property permission answers the "
               "guard face too";
    if (nullptr != runtimeGuard.Get()) {
        EXPECT_EQ(NOERROR, runtimeGuard->CheckGuard(nullptr));
        EXPECT_EQ(NOERROR, runtimeGuard->CheckGuard(other));
    }

    // The same object answers the guard face it is declared to serve, and it
    // is asked for by the name of that interface, as everywhere in this file.
    AutoPtr<IInterface> made;
    ASSERT_EQ(NOERROR, CPropertyPermission::New(String("user.language"),
            String("read"), TheInterfaceIDOf("como::security::IGuard"),
            (IInterface**)&made));
    ASSERT_TRUE(nullptr != made.Get());
    AutoPtr<IGuard> guard = IGuard::Probe(made);
    ASSERT_TRUE(nullptr != guard.Get());
    EXPECT_EQ(NOERROR, guard->CheckGuard(other));
    EXPECT_EQ(NOERROR, guard->CheckGuard(nullptr));
}

/**
 * A kind answers the gathering it wants its permissions kept in, and answers
 * a new one every time: java's BasicPermission and PropertyPermission both
 * answer a collection here, never null, and one that is not read-only yet
 * (java's Permission base class answers null, and this tree answers the
 * general gathering there instead). The gathering of this tree is that
 * general one, which takes permissions of any kind - what java's Permissions
 * does.
 */
TEST(PermissionTest, AKindAnswersTheGatheringItWantsItsPermissionsKeptIn)
{
    AutoPtr<IPermission> permission = PropertyOf("a", "read");
    ASSERT_TRUE(nullptr != permission.Get());

    AutoPtr<IPermissionCollection> gathering;
    EXPECT_EQ(NOERROR, permission->NewPermissionCollection(gathering));
    ASSERT_TRUE(nullptr != gathering.Get());

    Boolean readonly = true;
    EXPECT_EQ(NOERROR, gathering->IsReadOnly(readonly));
    EXPECT_FALSE(readonly) << "a gathering handed out is not read-only";

    EXPECT_TRUE(HeldBy(gathering).empty()) << "and it holds nothing yet";

    // It is a gathering this permission may be put into, and one that answers
    // what it holds.
    EXPECT_EQ(NOERROR, gathering->Add(permission));
    EXPECT_EQ(NOERROR, gathering->Add(RuntimeOf("r")));
    std::vector<std::string> expect = { "a/read", "r/" };
    EXPECT_EQ(expect, HeldBy(gathering));

    // A second asking is another gathering, not the one handed out before.
    AutoPtr<IPermissionCollection> another;
    EXPECT_EQ(NOERROR, permission->NewPermissionCollection(another));
    ASSERT_TRUE(nullptr != another.Get());
    EXPECT_TRUE(HeldBy(another).empty()) << "the gathering is a new one";

    AutoPtr<IPermission> runtime = RuntimeOf("r");
    ASSERT_TRUE(nullptr != runtime.Get());
    AutoPtr<IPermissionCollection> fromRuntime;
    EXPECT_EQ(NOERROR, runtime->NewPermissionCollection(fromRuntime));
    ASSERT_TRUE(nullptr != fromRuntime.Get());
    EXPECT_TRUE(HeldBy(fromRuntime).empty());
}

/**
 * A gathering allows what any permission in it allows, the way java's
 * Permissions answers implies by asking every permission it holds. It is the
 * name and the actions of the kind that decide, so a gathering holding
 * "a/read" does not allow writing "a", and one holding nothing allows
 * nothing, not even the wildcard.
 */
TEST(PermissionTest, AGatheringAllowsWhatAnyPermissionInItAllows)
{
    AutoPtr<IPermissionCollection> gathering = NewGathering();
    ASSERT_TRUE(nullptr != gathering.Get());

    AutoPtr<IPermission> star = RuntimeOf("*");
    ASSERT_TRUE(nullptr != star.Get());
    Boolean implied = true;
    EXPECT_EQ(NOERROR, gathering->Implies(star, implied));
    EXPECT_FALSE(implied) << "an empty gathering allows nothing";

    AutoPtr<IPermission> aRead = PropertyOf("a", "read");
    AutoPtr<IPermission> bStarRead = PropertyOf("b.*", "read");
    ASSERT_TRUE(nullptr != aRead.Get());
    ASSERT_TRUE(nullptr != bStarRead.Get());
    ASSERT_EQ(NOERROR, gathering->Add(aRead));
    ASSERT_EQ(NOERROR, gathering->Add(bStarRead));

    struct Row {
        const char* name;
        const char* actions;
        Boolean implied;
    };
    static const Row ROWS[] = {
        { "a", "read", true },
        { "a", "write", false },
        { "a", "read,write", false },
        { "b.c", "read", true },
        { "b.c.d", "read", true },
        { "b.c", "write", false },
        { "b", "read", false },
        { "c", "read", false },
    };

    for (const Row& row : ROWS) {
        AutoPtr<IPermission> asked = PropertyOf(row.name, row.actions);
        ASSERT_TRUE(nullptr != asked.Get()) << row.name;
        Boolean each = true;
        EXPECT_EQ(NOERROR, gathering->Implies(asked, each))
                << row.name << "/" << row.actions;
        EXPECT_EQ(row.implied, each) << row.name << "/" << row.actions;
    }

    // A permission that is not there at all is allowed by nothing.
    EXPECT_EQ(NOERROR, gathering->Implies(nullptr, implied));
    EXPECT_FALSE(implied);

    // A gathering holds permissions of many kinds at once: what one kind
    // implies and another does not is each answered by its own kind.
    AutoPtr<IPermission> runtime = RuntimeOf("r");
    ASSERT_TRUE(nullptr != runtime.Get());
    ASSERT_EQ(NOERROR, gathering->Add(runtime));
    EXPECT_TRUE(AllowedBy(gathering, runtime));
    EXPECT_FALSE(AllowedBy(gathering, RuntimeOf("s")));
    EXPECT_FALSE(AllowedBy(gathering, RuntimeOf("*")));
}

/**
 * A gathering answers everything that was put into it, each one once, the way
 * java hands the elements back. What was added twice is held twice, since a
 * gathering is a list of permissions and not a set of them.
 */
TEST(PermissionTest, AGatheringAnswersEverythingThatWasPutIntoIt)
{
    AutoPtr<IPermissionCollection> gathering = NewGathering();
    ASSERT_TRUE(nullptr != gathering.Get());

    ASSERT_EQ(NOERROR, gathering->Add(PropertyOf("a", "read")));
    ASSERT_EQ(NOERROR, gathering->Add(PropertyOf("b.*", "read,write")));
    ASSERT_EQ(NOERROR, gathering->Add(RuntimeOf("createClassLoader")));
    ASSERT_EQ(NOERROR, gathering->Add(PropertyOf("a", "read")));

    std::vector<std::string> expect = {
        "a/read", "a/read", "b.*/read,write", "createClassLoader/" };
    EXPECT_EQ(expect, HeldBy(gathering));

    // Walking past the end of a gathering is answered as no such element,
    // the way java's Enumeration answers NoSuchElementException.
    AutoPtr<IEnumeration> elements;
    ASSERT_EQ(NOERROR, gathering->GetElements(elements));
    ASSERT_TRUE(nullptr != elements.Get());
    Boolean more = true;
    Integer seen = 0;
    while (true) {
        ASSERT_EQ(NOERROR, elements->HasMoreElements(more));
        if (!more) {
            break;
        }
        AutoPtr<IInterface> one;
        ASSERT_EQ(NOERROR, elements->NextElement(one));
        EXPECT_TRUE(nullptr != one.Get());
        seen++;
    }
    EXPECT_EQ(4, seen);

    // Reading a gathering is not taking anything out of it: it still holds
    // what it held, and still allows it. (Asking for the elements used to
    // move the whole holding into the walk, which left a gathering that had
    // been read once holding nothing and allowing nothing.)
    EXPECT_EQ(expect, HeldBy(gathering));
    EXPECT_TRUE(AllowedBy(gathering, PropertyOf("a", "read")));
    EXPECT_FALSE(AllowedBy(gathering, PropertyOf("a", "write")));
    EXPECT_TRUE(AllowedBy(gathering, RuntimeOf("createClassLoader")));

    AutoPtr<IInterface> past;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            elements->NextElement(past));
    EXPECT_EQ(nullptr, past.Get());
}

/**
 * A gathering that was told to be read-only refuses what is added to it from
 * then on, and stays read-only however often it is told. java answers a
 * SecurityException there; the family this tree answers with for "not
 * permitted here" is the unsupported one.
 */
TEST(PermissionTest, AGatheringThatIsReadOnlyRefusesMore)
{
    AutoPtr<IPermissionCollection> gathering = NewGathering();
    ASSERT_TRUE(nullptr != gathering.Get());

    Boolean readonly = true;
    EXPECT_EQ(NOERROR, gathering->IsReadOnly(readonly));
    EXPECT_FALSE(readonly);

    EXPECT_EQ(NOERROR, gathering->SetReadOnly());
    EXPECT_EQ(NOERROR, gathering->IsReadOnly(readonly));
    EXPECT_TRUE(readonly);

    AutoPtr<IPermission> permission = PropertyOf("a", "read");
    ASSERT_TRUE(nullptr != permission.Get());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, gathering->Add(permission));
    EXPECT_TRUE(HeldBy(gathering).empty()) << "nothing went in";

    // Being told again changes nothing.
    EXPECT_EQ(NOERROR, gathering->SetReadOnly());
    EXPECT_EQ(NOERROR, gathering->IsReadOnly(readonly));
    EXPECT_TRUE(readonly);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, gathering->Add(permission));

    // A permission that is not there at all is refused the way java refuses
    // it, before the gathering is asked whether it takes any.
    AutoPtr<IPermissionCollection> fresh = NewGathering();
    ASSERT_TRUE(nullptr != fresh.Get());
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, fresh->Add(nullptr));
}

/**
 * The interface is what a client asks for: an object made for one face
 * answers the others it is declared to serve, and each of them answers the
 * same thing about the same object.
 */
TEST(PermissionTest, TheSameObjectAnswersEveryFaceItServes)
{
    AutoPtr<IInterface> made;
    ASSERT_EQ(NOERROR, CPropertyPermission::New(String("user.language"),
            String("read,write"), IID_IInterface, (IInterface**)&made));
    ASSERT_TRUE(nullptr != made.Get());

    AutoPtr<IPermission> asPermission = IPermission::Probe(made);
    ASSERT_TRUE(nullptr != asPermission.Get());
    AutoPtr<IGuard> asGuard = IGuard::Probe(made);
    ASSERT_TRUE(nullptr != asGuard.Get());

    String name, actions;
    EXPECT_EQ(NOERROR, asPermission->GetName(name));
    EXPECT_STREQ("user.language", name.string());
    EXPECT_EQ(NOERROR, asPermission->GetActions(actions));
    EXPECT_STREQ("read,write", actions.string());

    // What the permission allows is asked of the same object through another
    // face: a guard lets through whatever it is asked about here.
    EXPECT_EQ(NOERROR, asGuard->CheckGuard(nullptr));
    EXPECT_EQ(NOERROR, asGuard->CheckGuard(asPermission));

    // And what it allows is still settled by the same name and actions.
    AutoPtr<IPermission> reading = PropertyOf("user.language", "read");
    AutoPtr<IPermission> writing = PropertyOf("user.language", "write");
    ASSERT_TRUE(nullptr != reading.Get());
    ASSERT_TRUE(nullptr != writing.Get());
    EXPECT_TRUE(Implied(asPermission, reading));
    EXPECT_TRUE(Implied(asPermission, writing));
    EXPECT_FALSE(Implied(reading, asPermission));
}

/**
 * An id is the hash of a name, not a number somebody made up: the component,
 * its coclasses and its interfaces each answer to the CityHash128 of their
 * fully qualified names (como/runtime/util/comoobj.cpp). What the generator
 * wrote into the IID_* and CID_* constants is therefore the same sixteen
 * bytes a client computes, and a client holding nothing but the names reaches
 * the same interfaces - which is what every call in this file does.
 *
 * Note that the id is compared by its UUID alone (comotypes.h): the component
 * a name belongs to is not part of what makes two ids equal, so the constant
 * and the computed one agree whether or not they point at the same
 * ComponentID variable.
 */
TEST(PermissionTest, AnIdIsWhatTheNamesMakeIt)
{
    // The module, and the kinds under test.
    EXPECT_TRUE(CID_libcore == TheComponent());
    EXPECT_TRUE(CID_CRuntimePermission
            == TheCoclassIDOf("como::core::CRuntimePermission"));
    EXPECT_TRUE(CID_CPropertyPermission
            == TheCoclassIDOf("como::util::CPropertyPermission"));
    EXPECT_TRUE(CID_CPermissions
            == TheCoclassIDOf("como::security::CPermissions"));

    // And the three interfaces, which are what the calls here ask by.
    EXPECT_TRUE(IID_IGuard == TheInterfaceIDOf("como::security::IGuard"));
    EXPECT_TRUE(IID_IPermission
            == TheInterfaceIDOf("como::security::IPermission"));
    EXPECT_TRUE(IID_IPermissionCollection
            == TheInterfaceIDOf("como::security::IPermissionCollection"));

    // One name is one id, and two names are two ids; the same name is the
    // same id every time, wherever it is asked from.
    EXPECT_TRUE(TheInterfaceIDOf("como::security::IPermission")
            == TheInterfaceIDOf("como::security::IPermission"));
    EXPECT_FALSE(TheInterfaceIDOf("como::security::IPermission")
            == TheInterfaceIDOf("como::security::IPermissionCollection"));

    // And a name alone is enough to make an object and ask it back.
    AutoPtr<IInterface> made;
    ASSERT_EQ(NOERROR, CPropertyPermission::New(String("a"), String("read"),
            TheInterfaceIDOf("como::security::IPermission"),
            (IInterface**)&made));
    ASSERT_TRUE(nullptr != made.Get());

    AutoPtr<IPermission> permission = IPermission::Probe(made);
    ASSERT_TRUE(nullptr != permission.Get());
    String name;
    EXPECT_EQ(NOERROR, permission->GetName(name));
    EXPECT_STREQ("a", name.string());
    EXPECT_FALSE(Implied(permission, PropertyOf("a", "write")));
}
