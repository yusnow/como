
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

// What a caller can hand to libcore, and what libcore makes of it.
//
// The question asked here is not whether a method can be reached through
// reflection - test/bug_hunting/reflect answers that. It is this: every
// argument of every public method of libcore is something a caller CAN hand
// over, because the metadata says nothing that stops it - an object argument
// can be no object at all, an index can be negative or larger than anything,
// an enumeration can be a number nobody ever named, an array can say it
// holds more than it was given room for. Whether the code behind each method
// looks at what it was given before using it is what this walks over.
//
// Each call is made in a child process of its own:
//
//   * one that answers with the death of whoever called it does not stop
//     the walk over the rest of them - it is a dead child and nothing more;
//
//   * one that never answers is told apart from one that answers badly,
//     which is a different defect and worth knowing separately;
//
//   * whatever the callee may do to this process is done to a copy.
//
// A call that fails is NOT a defect here: most of these calls must fail, and
// the ECode is never looked at. What is looked at is only whether the caller
// survived them.

#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>
#include "libcore.h"

#include <float.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>
#include <vector>

using namespace como;

namespace {


/**
 * Same three directions as CArgumentList::ArgumentComesOut: what the callee
 * writes rather than reads - an argument that is also given has room made
 * for it and is put in it before the call.
 */
bool ArgumentComesOut(
    /* [in] */ const IOAttribute io)
{
    return (IOAttribute::OUT == io) || (IOAttribute::IN_OUT == io) ||
           (IOAttribute::OUT_CALLEE == io);
}

Integer EnvInteger(
    /* [in] */ const char* name,
    /* [in] */ Integer instead)
{
    const char* text = getenv(name);
    if ((nullptr == text) || ('\0' == text[0])) {
        return instead;
    }
    return (Integer)strtoll(text, nullptr, 0);
}

/**
 * How long a call of its own is given before it is taken for one that never
 * answers. Two seconds is plenty where the library is built as it is shipped;
 * a build with sanitizers is an order of magnitude slower, and a call that
 * hands a text of hundreds of thousands of characters to a print stream takes
 * tens of seconds there - measured: the same group takes 19 s with a budget of
 * 120 s and has nothing in it that does not answer, while under a budget of 2 s
 * it is taken for hung. The budget is for "answered or hung", not for "fast",
 * so it is the sanitizer that decides, and LIBCOREARGS_TIMEOUT_SEC overrides
 * either way for a slow machine.
 */
unsigned TimeoutSec()
{
    Integer asked = EnvInteger("LIBCOREARGS_TIMEOUT_SEC", 0);
    if (asked > 0) {
        return (unsigned)asked;
    }
#if defined(__SANITIZE_ADDRESS__)
    return 30;
#else
    return 2;
#endif
}

//-------------------------------------------------------------------------
// What is handed over
//-------------------------------------------------------------------------

struct Val
{
    TypeKind    kind = TypeKind::Unknown;
    IOAttribute io = IOAttribute::IN;
    Char        c = 0;
    Byte        b = 0;
    Short       s = 0;
    Integer     i = 0;
    Long        l = 0;
    Float       f = 0.0f;
    Double      d = 0.0;
    Boolean     z = false;
    String      t;
    HANDLE      h = 0;
    ECode       e = 0;
    CoclassID   k{};
    ComponentID m{};
    InterfaceID u{};
    Triple      a;
    IInterface* o = nullptr;
    Integer     n = 0;
    const char* desc = "";
};

Triple ArrayOf(
    /* [in] */ TypeKind elemKind,
    /* [in] */ Integer n)
{
    Triple t;

    switch (elemKind) {
        case TypeKind::Char: {
            Array<Char> a(n > 0 ? n : 1);
            a.mType = TypeKind::Char;
            t = a;
            break;
        }
        case TypeKind::Byte: {
            Array<Byte> a(n > 0 ? n : 1);
            a.mType = TypeKind::Byte;
            t = a;
            break;
        }
        case TypeKind::Short: {
            Array<Short> a(n > 0 ? n : 1);
            a.mType = TypeKind::Short;
            t = a;
            break;
        }
        case TypeKind::Integer: {
            Array<Integer> a(n > 0 ? n : 1);
            a.mType = TypeKind::Integer;
            t = a;
            break;
        }
        case TypeKind::Long: {
            Array<Long> a(n > 0 ? n : 1);
            a.mType = TypeKind::Long;
            t = a;
            break;
        }
        case TypeKind::Float: {
            Array<Float> a(n > 0 ? n : 1);
            a.mType = TypeKind::Float;
            t = a;
            break;
        }
        case TypeKind::Double: {
            Array<Double> a(n > 0 ? n : 1);
            a.mType = TypeKind::Double;
            t = a;
            break;
        }
        case TypeKind::Boolean: {
            Array<Boolean> a(n > 0 ? n : 1);
            a.mType = TypeKind::Boolean;
            t = a;
            break;
        }
        case TypeKind::String: {
            Array<String> a(n > 0 ? n : 1);
            a.mType = TypeKind::String;
            t = a;
            break;
        }
        default:
            break;
    }
    return t;
}

Triple EmptyArrayOf(
    /* [in] */ TypeKind elemKind)
{
    Triple empty;
    Triple t = empty;
    t.mType = elemKind;
    return t;
}

/**
 * An array that says it holds more than it was given: no bytes at all, and
 * a size a caller is free to write down. Nothing in the metadata stops it.
 */
Triple ArrayThatSaysItHoldsMoreThanItDoes(
    /* [in] */ TypeKind elemKind)
{
    Triple t;
    t.mData = nullptr;
    t.mSize = 4096;
    t.mType = elemKind;
    return t;
}

/**
 * Whether a parameter nobody is asking about is given an object rather than
 * nothing. See DefaultOf: an object of the wrong interface is a defect of
 * whoever named it, not of whoever was called with it.
 */
bool UseFiller()
{
    const char* text = getenv("LIBCOREARGS_FILLER");
    return ((nullptr != text) && ('0' != text[0]));
}

Val DefaultOf(
    /* [in] */ TypeKind kind,
    /* [in] */ TypeKind elemKind,
    /* [in] */ IInterface* filler)
{
    Val v;

    /**
     * A parameter nobody is asking about is given what it is most likely to
     * be given by the caller nobody wrote: nothing at all.
     *
     * It used to be given an object of the mutation's own choosing - any
     * object this test happened to have - and every method with an interface
     * argument then died inside that argument, whatever was asked about the
     * others: handing an object of another interface to a parameter is a
     * use of a pointer of another type, which no callee can defend itself
     * against and which says nothing about whether that callee looks at
     * what it is given. "No object at all" is both what the metadata allows
     * and what a caller is least likely to have thought about.
     *
     * LIBCOREARGS_FILLER brings back the other object, for whoever wants to
     * see how deep that hole goes.
     */
    switch (kind) {
        case TypeKind::String:      v.t = String("");   break;
        case TypeKind::Interface:   v.o = UseFiller() ? filler : nullptr; break;
        case TypeKind::Array:       v.a = ArrayOf(elemKind, 1); break;
        default:                                        break;
    }
    v.desc = "plain";
    return v;
}

/**
 * The two-number questions put to every pair of Integers that stand next to
 * each other: first the place it starts at, then how many. Every one of
 * these asks about a sum no Integer can hold.
 */
static const std::pair<Integer, Integer> kNumberPairs[] = {
    {1, INT_MAX},
    {9, INT_MAX},
    {INT_MAX, 1},
    {INT_MAX, INT_MAX},
    {0, INT_MAX},
    {INT_MAX, 0},
    {-1, INT_MAX},
    {INT_MAX, -1},
    {INT_MIN, INT_MAX},
    {INT_MAX, INT_MIN},
};

static const size_t kPairNumber = sizeof(kNumberPairs) /
                                        sizeof(kNumberPairs[0]);

std::vector<Val> Candidates(
    /* [in] */ TypeKind kind,
    /* [in] */ TypeKind elemKind)
{
    std::vector<Val> out;
    Val v;

    switch (kind) {
        case TypeKind::Char:
            v.c = 0; v.desc = "0"; out.push_back(v);
            v.c = (Char)-1; v.desc = "(Char)-1"; out.push_back(v);
            break;

        case TypeKind::Byte:
            v.b = 0; v.desc = "0"; out.push_back(v);
            v.b = (Byte)-1; v.desc = "(Byte)-1"; out.push_back(v);
            break;

        case TypeKind::Short:
            v.s = 0; v.desc = "0"; out.push_back(v);
            v.s = -1; v.desc = "-1"; out.push_back(v);
            v.s = SHRT_MIN; v.desc = "SHRT_MIN"; out.push_back(v);
            v.s = SHRT_MAX; v.desc = "SHRT_MAX"; out.push_back(v);
            break;

        case TypeKind::Integer:
            v.i = 0; v.desc = "0"; out.push_back(v);
            v.i = -1; v.desc = "-1"; out.push_back(v);
            v.i = INT_MIN; v.desc = "INT_MIN"; out.push_back(v);
            v.i = INT_MAX; v.desc = "INT_MAX"; out.push_back(v);
            break;

        case TypeKind::Long:
            v.l = 0; v.desc = "0"; out.push_back(v);
            v.l = -1; v.desc = "-1"; out.push_back(v);
            v.l = LLONG_MIN; v.desc = "LLONG_MIN"; out.push_back(v);
            v.l = LLONG_MAX; v.desc = "LLONG_MAX"; out.push_back(v);
            break;

        case TypeKind::Float:
            v.f = 0.0f; v.desc = "0"; out.push_back(v);
            v.f = -1.0f; v.desc = "-1"; out.push_back(v);
            v.f = NAN; v.desc = "NAN"; out.push_back(v);
            v.f = INFINITY; v.desc = "INFINITY"; out.push_back(v);
            v.f = FLT_MAX; v.desc = "FLT_MAX"; out.push_back(v);
            break;

        case TypeKind::Double:
            v.d = 0.0; v.desc = "0"; out.push_back(v);
            v.d = -1.0; v.desc = "-1"; out.push_back(v);
            v.d = NAN; v.desc = "NAN"; out.push_back(v);
            v.d = INFINITY; v.desc = "INFINITY"; out.push_back(v);
            v.d = DBL_MAX; v.desc = "DBL_MAX"; out.push_back(v);
            break;

        case TypeKind::String: {
            v.t = String(""); v.desc = "the empty text"; out.push_back(v);
            String nothing;
            v.t = nothing; v.desc = "no text at all"; out.push_back(v);
            String longish;
            for (Integer x = 0; x < 20000; x++) {
                longish += String("0123456789abcdefghijklmnopqrstuvwxyz");
            }
            v.t = longish; v.desc = "a text of 720000 characters"; out.push_back(v);
            break;
        }

        case TypeKind::Boolean:
            v.z = true; v.desc = "true"; out.push_back(v);
            break;

        case TypeKind::Enum:
            v.n = 0; v.desc = "0"; out.push_back(v);
            v.n = -1; v.desc = "-1"; out.push_back(v);
            v.n = INT_MIN; v.desc = "INT_MIN"; out.push_back(v);
            v.n = INT_MAX; v.desc = "INT_MAX"; out.push_back(v);
            break;

        case TypeKind::ECode:
            v.e = 0; v.desc = "0"; out.push_back(v);
            v.e = -1; v.desc = "-1"; out.push_back(v);
            break;

        case TypeKind::HANDLE:
            v.h = (HANDLE)0; v.desc = "nothing"; out.push_back(v);
            v.h = (HANDLE)(intptr_t)-1; v.desc = "(HANDLE)-1"; out.push_back(v);
            break;

        case TypeKind::Interface:
            v.o = nullptr; v.desc = "no object at all"; out.push_back(v);
            break;

        case TypeKind::CoclassID:
        case TypeKind::ComponentID:
        case TypeKind::InterfaceID:
            v.desc = "an id of nothing but zeros"; out.push_back(v);
            break;

        case TypeKind::Array:
            v.a = ArrayOf(elemKind, 1); v.desc = "one element"; out.push_back(v);
            v.a = EmptyArrayOf(elemKind); v.desc = "an array with nothing in it";
            out.push_back(v);
            v.a = ArrayThatSaysItHoldsMoreThanItDoes(elemKind);
            v.desc = "an array with no bytes that says it holds 4096";
            out.push_back(v);
            break;

        default:
            break;
    }
    return out;
}

/**
 * Where a method writes an argument that comes out of it.
 *
 * Nothing anywhere fills this in for a caller: SetOutputArgumentOf* answers
 * "bad address" rather than take a place that is nothing, and the call that
 * does not give one gets its answer written to no place at all - a method
 * given a place that is not there cannot refuse it, it can only stop the
 * caller's process. So the place is made here, one of each kind, and given
 * before every call.
 */
struct OutSlot
{
    Char        c = 0;
    Byte        b = 0;
    Short       s = 0;
    Integer     i = 0;
    Long        l = 0;
    Float       f = 0.0f;
    Double      d = 0.0;
    Boolean     z = false;
    String      t;
    HANDLE      h = 0;
    ECode       e = 0;
    CoclassID   k{};
    ComponentID m{};
    InterfaceID u{};
    Triple      a;
    IInterface* o = nullptr;
    Integer     n = 0;
};

void LayOut(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind,
    /* [in] */ OutSlot& slot)
{
    switch (kind) {
        case TypeKind::Char:
            (void)args->SetOutputArgumentOfChar(index, (HANDLE)&slot.c);
            break;
        case TypeKind::Byte:
            (void)args->SetOutputArgumentOfByte(index, (HANDLE)&slot.b);
            break;
        case TypeKind::Short:
            (void)args->SetOutputArgumentOfShort(index, (HANDLE)&slot.s);
            break;
        case TypeKind::Integer:
            (void)args->SetOutputArgumentOfInteger(index, (HANDLE)&slot.i);
            break;
        case TypeKind::Long:
            (void)args->SetOutputArgumentOfLong(index, (HANDLE)&slot.l);
            break;
        case TypeKind::Float:
            (void)args->SetOutputArgumentOfFloat(index, (HANDLE)&slot.f);
            break;
        case TypeKind::Double:
            (void)args->SetOutputArgumentOfDouble(index, (HANDLE)&slot.d);
            break;
        case TypeKind::Boolean:
            (void)args->SetOutputArgumentOfBoolean(index, (HANDLE)&slot.z);
            break;
        case TypeKind::String:
            (void)args->SetOutputArgumentOfString(index, (HANDLE)&slot.t);
            break;
        case TypeKind::HANDLE:
            (void)args->SetOutputArgumentOfHANDLE(index, (HANDLE)&slot.h);
            break;
        case TypeKind::ECode:
            (void)args->SetOutputArgumentOfECode(index, (HANDLE)&slot.e);
            break;
        case TypeKind::CoclassID:
            (void)args->SetOutputArgumentOfCoclassID(index, (HANDLE)&slot.k);
            break;
        case TypeKind::ComponentID:
            (void)args->SetOutputArgumentOfComponentID(index, (HANDLE)&slot.m);
            break;
        case TypeKind::InterfaceID:
            (void)args->SetOutputArgumentOfInterfaceID(index, (HANDLE)&slot.u);
            break;
        case TypeKind::Enum:
            (void)args->SetOutputArgumentOfEnumeration(index, (HANDLE)&slot.n);
            break;
        case TypeKind::Array:
            (void)args->SetOutputArgumentOfArray(index, (HANDLE)&slot.a);
            break;
        case TypeKind::Interface:
            (void)args->SetOutputArgumentOfInterface(index, (HANDLE)&slot.o);
            break;
        default:
            break;
    }
}

ECode PutInput(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind,
    /* [in] */ const Val& v)
{
    switch (kind) {
        case TypeKind::Char:        return args->SetInputArgumentOfChar(index, v.c);
        case TypeKind::Byte:        return args->SetInputArgumentOfByte(index, v.b);
        case TypeKind::Short:       return args->SetInputArgumentOfShort(index, v.s);
        case TypeKind::Integer:     return args->SetInputArgumentOfInteger(index, v.i);
        case TypeKind::Long:        return args->SetInputArgumentOfLong(index, v.l);
        case TypeKind::Float:       return args->SetInputArgumentOfFloat(index, v.f);
        case TypeKind::Double:      return args->SetInputArgumentOfDouble(index, v.d);
        case TypeKind::Boolean:     return args->SetInputArgumentOfBoolean(index, v.z);
        case TypeKind::String:      return args->SetInputArgumentOfString(index, v.t);
        case TypeKind::HANDLE:      return args->SetInputArgumentOfHANDLE(index, v.h);
        case TypeKind::ECode:       return args->SetInputArgumentOfECode(index, v.e);
        case TypeKind::CoclassID:   return args->SetInputArgumentOfCoclassID(index, v.k);
        case TypeKind::ComponentID: return args->SetInputArgumentOfComponentID(index, v.m);
        case TypeKind::InterfaceID: return args->SetInputArgumentOfInterfaceID(index, v.u);
        case TypeKind::Enum:        return args->SetInputArgumentOfEnumeration(index, v.n);
        case TypeKind::Array:       return args->SetInputArgumentOfArray(index, v.a);
        case TypeKind::Interface:   return args->SetInputArgumentOfInterface(index, v.o);
        default:                    return E_TYPE_MISMATCH_EXCEPTION;
    }
}

//-------------------------------------------------------------------------
// One call, in a child of its own
//-------------------------------------------------------------------------

struct Outcome
{
    enum Sort { Answered, Died, GaveUp, Left };

    Sort        sort = Answered;
    int         signal = 0;
    int         code = 0;
};

/**
 * What a call left behind, as the exit code of its child. Zero is "answered and
 * the object is as it was"; the numbers below are the three ways an object can
 * be broken without anything crashing.
 */
enum {
    ExitLostObjectFace = 10,
    ExitHashChanged = 11,
    ExitNotEqualToItself = 12,
};

Outcome InChildOfItsOwn(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IInterface* object,
    /* [in] */ const std::vector<Val>& values)
{
    Outcome oc;

    pid_t pid = fork();
    if (0 == pid) {
        alarm(TimeoutSec());
        AutoPtr<IArgumentList> args;
        if (SUCCEEDED(method->CreateArgumentList(args)) && (nullptr != args)) {
            OutSlot slot;

            for (Integer p = 0; p < (Integer)values.size(); p++) {
                if (ArgumentComesOut(values[p].io)) {
                    LayOut(args, p, values[p].kind, slot);
                }
                else {
                    (void)PutInput(args, p, values[p].kind, values[p]);
                }
            }
            (void)method->Invoke(object, args);

            /**
             * What every object owes is asked again after the call. A method
             * that leaves the object unable to say what it is, or saying a
             * different hash each time, or no longer equal to itself, has
             * broken it in a way that does not crash and would otherwise go
             * unseen: the call answered, the process lived, and the damage
             * stays in the object. The answer travels out as the exit code so
             * the parent can name it.
             */
            AutoPtr<IObject> asObject = IObject::Probe(object);
            if (nullptr == asObject) {
                _exit(ExitLostObjectFace);
            }
            Long first = 0;
            Long second = -1;
            if (FAILED(asObject->GetHashCode(first)) ||
                    FAILED(asObject->GetHashCode(second)) || (first != second)) {
                _exit(ExitHashChanged);
            }
            Boolean same = false;
            if (FAILED(asObject->Equals(object, same)) || (! same)) {
                _exit(ExitNotEqualToItself);
            }
        }
        _exit(0);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        return oc;
    }

    if (WIFSIGNALED(status)) {
        oc.signal = WTERMSIG(status);
        oc.sort = (SIGALRM == oc.signal) ? Outcome::GaveUp : Outcome::Died;
    }
    else if (0 != WEXITSTATUS(status)) {
        oc.sort = Outcome::Left;
        oc.code = WEXITSTATUS(status);
    }
    return oc;
}

const char* NameOf(
    /* [in] */ const Outcome& oc)
{
    if (Outcome::Left == oc.sort) {
        switch (oc.code) {
            case ExitLostObjectFace:
                return "the object lost its object face";
            case ExitHashChanged:
                return "the object's hash changed while it was asked";
            case ExitNotEqualToItself:
                return "the object is no longer equal to itself";
            default:
                break;
        }
    }
    switch (oc.sort) {
        case Outcome::Answered: return "answered";
        case Outcome::Died:     return strsignal(oc.signal);
        case Outcome::GaveUp:   return "did not answer at all";
        case Outcome::Left:     return "left the process";
    }
    return "?";
}

//-------------------------------------------------------------------------
// What there is to be called
//-------------------------------------------------------------------------

struct ParamSpec
{
    TypeKind    kind = TypeKind::Unknown;
    TypeKind    elemKind = TypeKind::Unknown;
    IOAttribute io = IOAttribute::IN;
};

struct MethodCase
{
    std::string             coclass;
    std::string             intf;
    std::string             name;
    std::string             signature;
    IMetaMethod*            method = nullptr;
    AutoPtr<IInterface>     object;
    std::vector<ParamSpec>  params;
};

const char* NameOfKind(
    /* [in] */ TypeKind kind)
{
    switch (kind) {
        case TypeKind::Char:        return "Char";
        case TypeKind::Byte:        return "Byte";
        case TypeKind::Short:       return "Short";
        case TypeKind::Integer:     return "Integer";
        case TypeKind::Long:        return "Long";
        case TypeKind::Float:       return "Float";
        case TypeKind::Double:      return "Double";
        case TypeKind::Boolean:     return "Boolean";
        case TypeKind::String:      return "String";
        case TypeKind::HANDLE:      return "HANDLE";
        case TypeKind::ECode:       return "ECode";
        case TypeKind::CoclassID:   return "CoclassID";
        case TypeKind::ComponentID: return "ComponentID";
        case TypeKind::InterfaceID: return "InterfaceID";
        case TypeKind::Enum:        return "Enum";
        case TypeKind::Array:       return "Array";
        case TypeKind::Interface:   return "Interface";
        default:                    break;
    }
    return "another kind";
}

/**
 * A method that is asked to change what is on this machine - to remove a
 * file, to write one, to start a process - is not asked here. Whether such a
 * method looks at what it was given is a question worth asking, but asking
 * it by actually letting it work on whatever an argument list happens to
 * hold is not.
 */
const char* const kLeftAlone[] = {
    "Delete", "Remove", "Rename", "Write", "Copy", "Format", "Kill", "Execute",
    "Reset", "Clear", "SetDaemon", "Mkdir", "Mkdirs", "CreateNewFile",
    "Unmount", "Reboot", "Shutdown", "Load", "RunFinalization", "Join",

    /**
     * A method that moves the count of references is not asked about here
     * either, and not because anything is wrong with it: the object every
     * case is made from is shared by every case of its coclass, and one that
     * lets it go leaves the rest asking their questions of an object that is
     * no longer there - which answers about nothing but the appetite of this
     * test for objects nobody let go of.
     */
    "Release", "AddRef",

    /**
     * Three things that stop the walk for reasons of their own, and which
     * say nothing about whether they look at what they are given:
     *
     *   Exit / Halt end the process - that is the whole of what either one
     *   is for. A child that leaves instead of answering is these working,
     *   not these failing.
     *
     *   Park / ParkFor / ParkUntil wait until somebody comes, which is what
     *   waiting means. Given a time far away they are waiting still two
     *   seconds later, and nothing has gone wrong.
     *
     *   SetStdVector is handed a kept thing by its handle - a bare pointer
     *   to a vector that was handed out before. Whether that handle is one
     *   anybody ever handed out cannot be told from its number: nothing but
     *   the walk of GetStdVector knows, and asking it here would be asking
     *   nothing but the address. Named here rather than answered.
     *
     *   Exchange waits for another thread to come and hand something over,
     *   which is the whole of what it is for: given nothing to hand over and
     *   nobody coming, the two that were given no time are waiting still when
     *   the child is asked to stop. The one that was given a time does answer
     *   when it runs out, but the three of them answer to one name here, and
     *   a name is all this has to tell them apart - so none of them is asked.
     *
     *   AwaitAdvance waits for a round of a CPhaser to be over, which is
     *   the whole of what it is for: given a round that no thread is ever
     *   going to come to, it is waiting still when the child is asked to
     *   stop. Both it and the one an interrupt may end answer to one
     *   name here, and a name is all this has to tell them apart - so
     *   neither of them is asked.
     *
     *   Poll and IsConnected wait until something happens on a socket or
     *   until the time they are given runs out. Given a time far away they
     *   are waiting still when the child is asked to stop, and that is the
     *   two of them working: a timeout is a number a caller may give any
     *   value to, and waiting is what the number is for.
     */
    "Exit", "Halt", "Park", "SetStdVector", "Exchange", "AwaitAdvance",
    "Poll", "IsConnected"
};

bool IsLeftAlone(
    /* [in] */ const std::string& name)
{
    if (name.empty()) {
        return true;
    }
    for (const char* skip : kLeftAlone) {
        if (name.find(skip) != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool TakeInPart(
    /* [in] */ const IOAttribute io)
{
    return (IOAttribute::IN == io) || (IOAttribute::IN_OUT == io);
}

/**
 * LIBCOREARGS_KINDS asks about some kinds and not others. That is not because
 * the others cannot be given badly - an object argument given no object is
 * the first thing asked about - but because whatever the runtime does with
 * them is done before the callee is reached, and asking about them drowns
 * out everything else.
 */
bool IsKindAskedAbout(
    /* [in] */ TypeKind kind)
{
    const char* kinds = getenv("LIBCOREARGS_KINDS");
    if ((nullptr == kinds) || ('\0' == kinds[0])) {
        return true;
    }
    std::string said = kinds;
    if (std::string::npos != said.find("all")) {
        return true;
    }
    return std::string::npos != said.find(NameOfKind(kind));
}

} // namespace

TEST(LibcoreArgs, WhateverIsAnsweredToAMethodThatWasNotGivenWhatItWasPromised)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(String("libcore.so"),
                                                      nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetCoclassNumber(coclassNumber));
    ASSERT_LT(0, coclassNumber);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, comp->GetAllCoclasses(coclasses));

    std::vector<MethodCase> cases;
    AutoPtr<IInterface> filler;

    for (Integer c = 0; c < coclassNumber; c++) {
        IMetaCoclass* klass = coclasses[c];
        if (nullptr == klass) {
            continue;
        }

        String kokName;
        (void)klass->GetName(kokName);

        Integer intfNumber = 0;
        if (FAILED(klass->GetInterfaceNumber(intfNumber)) || (intfNumber <= 0)) {
            continue;
        }
        Array<IMetaInterface*> intfs(intfNumber);
        if (FAILED(klass->GetAllInterfaces(intfs))) {
            continue;
        }

        for (Integer t = 0; t < intfNumber; t++) {
            IMetaInterface* intf = intfs[t];
            if (nullptr == intf) {
                continue;
            }

            String intfName;
            (void)intf->GetName(intfName);
            if (intfName.Equals("IObject") || intfName.Equals("IInterface")) {
                continue;
            }

            InterfaceID iid;
            if (FAILED(intf->GetInterfaceID(iid))) {
                continue;
            }

            /**
             * One object for this interface: a method has to be called on an
             * object that is the interface the method belongs to, and that
             * is what CreateObject is asked for here.
             */
            IInterface* raw = nullptr;
            if (FAILED(klass->CreateObject(iid, &raw)) || (nullptr == raw)) {
                continue;
            }
            AutoPtr<IInterface> object = raw;
            raw->Release();

            if (nullptr == filler) {
                filler = object;
            }

            Integer methodNumber = 0;
            if (FAILED(intf->GetMethodNumber(methodNumber)) ||
                                                        (methodNumber <= 0)) {
                continue;
            }
            Array<IMetaMethod*> methods(methodNumber);
            if (FAILED(intf->GetAllMethods(methods))) {
                continue;
            }

            for (Integer m = 0; m < methodNumber; m++) {
                IMetaMethod* mm = methods[m];
                if (nullptr == mm) {
                    continue;
                }

                MethodCase kase;
                kase.coclass = kokName.string();
                kase.intf = intfName.string();
                kase.method = mm;

                String name;
                String signature;
                (void)mm->GetName(name);
                (void)mm->GetSignature(signature);
                kase.name = name.string();
                kase.signature = signature.string();

                /**
                 * Every argument is asked about, and only on its own: the
                 * others are given something ordinary, so that a call that
                 * comes to nothing can be laid at the door of the one that
                 * was given nothing.
                 */
                Integer paramNumber = 0;
                if (FAILED(mm->GetParameterNumber(paramNumber)) ||
                                                        (paramNumber <= 0)) {
                    continue;
                }
                Array<IMetaParameter*> params(paramNumber);
                if (FAILED(mm->GetAllParameters(params))) {
                    continue;
                }

                Boolean takenIn = false;
                for (Integer p = 0; p < paramNumber; p++) {
                    IMetaParameter* mp = params[p];
                    if (nullptr == mp) {
                        continue;
                    }

                    ParamSpec ps;
                    (void)mp->GetTypeKind(ps.kind);
                    (void)mp->GetIOAttribute(ps.io);

                    AutoPtr<IMetaType> type;
                    if (SUCCEEDED(mp->GetType(type)) && (nullptr != type)) {
                        AutoPtr<IMetaType> elemType;
                        if (SUCCEEDED(type->GetElementType(elemType)) &&
                                                    (nullptr != elemType)) {
                            (void)elemType->GetTypeKind(ps.elemKind);
                        }
                    }
                    kase.params.push_back(ps);
                    takenIn = takenIn || TakeInPart(ps.io);
                }

                if (takenIn && (! IsLeftAlone(kase.name))) {
                    kase.object = object;
                    cases.push_back(kase);
                }
            }
        }
    }

    printf("asking %zu methods of libcore about what they were not given\n",
                                                            cases.size());
    fflush(stdout);

    const char* only = getenv("LIBCOREARGS_ONLY");
    Integer madeBefore = EnvInteger("LIBCOREARGS_LIMIT", 0);

    long called = 0;
    long faults = 0;

    for (const MethodCase& kase : cases) {
        if ((nullptr != only) && (std::string::npos ==
                            kase.coclass.find(only))) {
            continue;
        }

        std::vector<Val> plain;
        for (const ParamSpec& ps : kase.params) {
            Val v = DefaultOf(ps.kind, ps.elemKind, filler);
            v.kind = ps.kind;
            v.io = ps.io;
            plain.push_back(v);
        }

        for (size_t p = 0; p < kase.params.size(); p++) {
            if (! TakeInPart(kase.params[p].io)) {
                continue;
            }

            if (! IsKindAskedAbout(kase.params[p].kind)) {
                continue;
            }

            std::vector<Val> cands = Candidates(kase.params[p].kind,
                                                kase.params[p].elemKind);
            if (cands.empty()) {
                continue;
            }

            for (size_t q = 0; q < cands.size(); q++) {
                Val held = cands[q];
                cands[q].kind = kase.params[p].kind;

                std::vector<Val> given = plain;
                given[p] = cands[q];
                /**
                 * A candidate is a value of a kind and says nothing about the
                 * direction the method gave that argument: put in whole it
                 * would say "in" where the method said "in and out", and the
                 * runtime answers a given "in and out" by writing the value
                 * through the place the caller laid out for it - a place this
                 * call never laid out, since the argument was thought to come
                 * in only. The direction is the method's, so it is kept.
                 */
                given[p].io = kase.params[p].io;

                Outcome oc = InChildOfItsOwn(kase.method, kase.object, given);
                called++;

                if (Outcome::Answered != oc.sort) {
                    faults++;
                    fprintf(stderr,
                            "FAULT %s %s::%s argument %zu (%s) given %s: %s\n",
                            kase.coclass.c_str(), kase.intf.c_str(),
                            kase.name.c_str(), p,
                            NameOfKind(kase.params[p].kind),
                            cands[q].desc, NameOf(oc));
                    fflush(stderr);
                }

                if ((madeBefore > 0) && (called >= madeBefore)) {
                    break;
                }
            }
            if ((madeBefore > 0) && (called >= madeBefore)) {
                break;
            }
        }

        /**
         * And now two of them at once.
         *
         * Almost every place a caller says "from here, this many of them"
         * takes the two as two arguments, and each of the two alone may be
         * any number at all: what makes a place illegal is not either of
         * them but the two together, since it is their sum that has to stay
         * inside whatever is there. Asked one at a time, 9 is a place in the
         * buffer and 2147483647 is a number of things one may ask for; asked
         * together they reach somewhere nothing does, and asking about them
         * by adding them up is asking about a sum that wraps. Three times
         * in this library that question has been put to a sum that wraps,
         * and answered with nothing at all.
         *
         * These pairs are put to every two Integers that stand next to each
         * other in a method, when both are things the caller gives.
         */
        if (0 == EnvInteger("LIBCOREARGS_NO_PAIRS", 0)) {
            for (size_t p = 0; p + 1 < kase.params.size(); p++) {
                if (! TakeInPart(kase.params[p].io) ||
                    ! TakeInPart(kase.params[p + 1].io)) {
                    continue;
                }
                if ((TypeKind::Integer != kase.params[p].kind) ||
                    (TypeKind::Integer != kase.params[p + 1].kind)) {
                    continue;
                }

                for (size_t q = 0; q < kPairNumber; q++) {
                    std::vector<Val> given = plain;
                    given[p].i = kNumberPairs[q].first;
                    given[p + 1].i = kNumberPairs[q].second;

                    Outcome oc = InChildOfItsOwn(kase.method, kase.object,
                                                                      given);
                    called++;

                    if (Outcome::Answered != oc.sort) {
                        faults++;
                        fprintf(stderr,
                                "FAULT %s %s::%s arguments %zu and %zu given "
                                "%d and %d: %s\n",
                                kase.coclass.c_str(), kase.intf.c_str(),
                                kase.name.c_str(), p, p + 1,
                                (int)kNumberPairs[q].first,
                                (int)kNumberPairs[q].second, NameOf(oc));
                        fflush(stderr);
                    }

                    if ((madeBefore > 0) && (called >= madeBefore)) {
                        break;
                    }
                }
                if ((madeBefore > 0) && (called >= madeBefore)) {
                    break;
                }
            }
        }
        if ((madeBefore > 0) && (called >= madeBefore)) {
            break;
        }
    }

    printf("%ld calls made, %ld of them answered by dying or never answering\n",
                                                        called, faults);
    EXPECT_EQ(0, faults) << called << " calls made through the metadata of "
                         << "libcore, each given one argument no caller could "
                         << "be stopped from giving; the ones named on stderr "
                         << "above did not answer them.";
}
