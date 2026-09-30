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

#include "StressReflection.h"
#include "StressConcurrency.h"

#include <como/core/Thread.h>
#include <comoapi.h>
#include <comoreflapi.h>
#include <comosp.h>

#include <atomic>
#include <mutex>
#include <stdio.h>
#include <string.h>
#include <string>

namespace como {
namespace stress {

static const char* const kComponentName     = "RPCTestUnit";
static const char* const kCoclassService    = "como::test::rpc::CService";
static const char* const kCoclassParcelable = "como::test::rpc::CParcelableTestObject";
// The component the whole run is compared against: two orders of magnitude
// more coclasses than the one under test, none of them asked about before this
// run starts, which is what makes the "built the first time it is asked for"
// paths happen more than once per process.
static const char* const kBigComponent      = "libcore.so";

static const Long        kArgumentRange     = 9973;
// How much of the big component one call of the walk looks at. A coclass of
// libcore has tens of methods, and a soak run asks for this step tens of
// thousands of times: walking all of it every time would make the run a walk
// and nothing else.
static const Integer     kBigMethodsPerCoclass = 8;

//=========================================================================
// What several of the scenarios need
//=========================================================================

/**
 * The method of a coclass that answers to a name, found by walking rather than
 * by writing its signature down in a second place.
 */
static AutoPtr<IMetaMethod> FindMethod(
    /* [in] */ IMetaCoclass* klass,
    /* [in] */ const char* name)
{
    Integer number = 0;
    if (FAILED(klass->GetMethodNumber(number)) || (number <= 0)) {
        return nullptr;
    }

    Array<IMetaMethod*> methods(number);
    if (FAILED(klass->GetAllMethods(methods))) {
        return nullptr;
    }

    for (Integer i = 0;  i < methods.GetLength();  i++) {
        if (nullptr == methods[i]) {
            continue;
        }
        String methodName;
        methods[i]->GetName(methodName);
        if (methodName.Equals(name)) {
            return methods[i];
        }
    }
    return nullptr;
}

/**
 * True when every place in an array the metadata filled has something in it.
 * This is the check that says whether a list that is built when it is first
 * asked for was whole when this thread read it.
 */
template <class T>
static Boolean EveryPlaceFilled(
    /* [in] */ const Array<T*>& array)
{
    for (Integer i = 0;  i < array.GetLength();  i++) {
        if (nullptr == array[i]) {
            return false;
        }
    }
    return true;
}

static void NoteMismatch(
    /* [out] */ std::string& mismatch,
    /* [in] */ const char* name,
    /* [in] */ Long expected,
    /* [in] */ Long actual)
{
    if (!mismatch.empty() || (expected == actual)) {
        return;
    }
    char text[192];
    snprintf(text, sizeof(text), "%s: %lld expected, %lld came back",
             name, (long long)expected, (long long)actual);
    mismatch = text;
}

/**
 * A list of parameters with one in every place, asked for of a list the
 * metadata answered about. Some methods of a component have a parameter the
 * metadata has no type for - a parameter of an interface the runtime itself
 * owns - and about those the build says no and nothing is written; that is
 * counted and not reported, because it is a fact about the metadata and not a
 * fault of the runtime. What is reported is a list that was handed out with a
 * hole in it: the runtime reads the list without asking whether the build
 * answered, and a hole is what it comes to grief on.
 */
static void VerifyParametersWhole(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ const char* scenario,
    /* [in] */ const char* method,
    /* [in] */ const Array<IMetaParameter*>& params,
    /* [in] */ ECode ec)
{
    CountCall(ctx, Channel::Reflection);

    if (NOERROR != ec) {
        ctx.stats->reflectionRefused.fetch_add(1);
        return;
    }

    Integer filled = 0;
    for (Integer i = 0;  i < params.GetLength();  i++) {
        if (nullptr != params[i]) {
            filled++;
            ctx.stats->reflectionParameters.fetch_add(1);
        }
    }

    if (filled == params.GetLength()) {
        return;
    }

    char actual[192];
    snprintf(actual, sizeof(actual), "0x%08X and %lld of %lld places filled",
             ec, (long long)filled, (long long)params.GetLength());
    Fail(ctx, Channel::Reflection, scenario, kBigComponent, "IMetaMethod",
         method, DescribeInteger("parameters", params.GetLength()),
         "a parameter in every place", actual);
}

static void NoteMismatchReal(
    /* [out] */ std::string& mismatch,
    /* [in] */ const char* name,
    /* [in] */ Double expected,
    /* [in] */ Double actual)
{
    if (!mismatch.empty() || (expected == actual)) {
        return;
    }
    char text[192];
    snprintf(text, sizeof(text), "%s: %.9g expected, %.9g came back",
             name, expected, actual);
    mismatch = text;
}

//=========================================================================
// The parameters of a method
//=========================================================================

void ReflectionParameters(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionParameters";
    CountCall(ctx, Channel::Reflection);

    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassService), klass);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassService, ec, nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    Integer methodNumber = 0;
    ec = klass->GetMethodNumber(methodNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetMethodNumber", "none", ec,
                    methodNumber > 0, "at least one method");
    if (methodNumber <= 0) {
        return;
    }

    Array<IMetaMethod*> methods(methodNumber);
    ec = klass->GetAllMethods(methods);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "GetAllMethods", "none", ec, NOERROR == ec);

    for (Integer i = 0;  i < methods.GetLength();  i++) {
        IMetaMethod* method = methods[i];
        if (nullptr == method) {
            continue;
        }

        String methodName;
        method->GetName(methodName);

        Integer number = 0;
        ec = method->GetParameterNumber(number);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaMethod", "GetParameterNumber", methodName.string(),
                        ec, number >= 0, "a number of parameters");
        if (number <= 0) {
            continue;
        }

        Array<IMetaParameter*> params(number);
        ec = method->GetAllParameters(params);
        VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                      "IMetaMethod", "GetAllParameters", methodName.string(), ec,
                      number, params.GetLength());
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaMethod", "GetAllParameters",
                        DescribeInteger("parameters", number), ec,
                        EveryPlaceFilled(params), "a parameter in every place");

        // The same list asked for twice has to be the same list: the number
        // and the array are built once and never change, and a second answer
        // that disagrees with the first is a list that is still being built.
        Integer again = -1;
        ec = method->GetParameterNumber(again);
        VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                      "IMetaMethod", "GetParameterNumber(again)",
                      methodName.string(), ec, number, again);

        for (Integer j = 0;  j < params.GetLength();  j++) {
            IMetaParameter* param = params[j];
            if (nullptr == param) {
                continue;
            }

            String name;
            ec = param->GetName(name);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaParameter", "GetName",
                            DescribeInteger("index", j), ec,
                            name.GetLength() > 0, "a name");

            Integer index = -1;
            ec = param->GetIndex(index);
            VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                          "IMetaParameter", "GetIndex", name.string(), ec,
                          j, index);

            IOAttribute attr = IOAttribute::UNKNOWN;
            ec = param->GetIOAttribute(attr);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaParameter", "GetIOAttribute", name.string(),
                            ec,
                            (IOAttribute::IN == attr) || (IOAttribute::OUT == attr),
                            "in or out");

            /**
             * What the parameter is a value of. The runtime asks for this on
             * its way through the channel - it is how it knows what to write
             * into the parcel - so a parameter the metadata has no type for is
             * not a curiosity of the metadata, it is a call that cannot be
             * made. A null here is worth a fault and not a shrug.
             */
            AutoPtr<IMetaType> type;
            ec = param->GetType(type);
            VerifyOk(ctx, Channel::Reflection, scenario, kComponentName,
                     "IMetaParameter", "GetType", name.string(), ec,
                     nullptr != type);
            ctx.stats->reflectionParameters.fetch_add(1);
            if (nullptr == type) {
                ctx.stats->reflectionNoType.fetch_add(1);
                continue;
            }

            TypeKind kind = TypeKind::Unknown;
            ec = param->GetTypeKind(kind);
            TypeKind typeKind = TypeKind::Unknown;
            type->GetTypeKind(typeKind);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaParameter", "GetTypeKind", name.string(), ec,
                            kind == typeKind, "the kind the type says");

            // Asked for by its place and by its name, the parameter has to be
            // the same one either way.
            AutoPtr<IMetaParameter> byIndex;
            ec = method->GetParameter(j, byIndex);
            String byIndexName;
            if (nullptr != byIndex) {
                byIndex->GetName(byIndexName);
            }
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaMethod", "GetParameter(index)",
                         DescribeInteger("index", j), ec, name.string(),
                         byIndexName.string());

            AutoPtr<IMetaParameter> byName;
            ec = method->GetParameter(name, byName);
            String byNameName;
            if (nullptr != byName) {
                byName->GetName(byNameName);
            }
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaMethod", "GetParameter(name)", name.string(), ec,
                         name.string(), byNameName.string());

            // And the method a parameter belongs to has to be the one it was
            // found under.
            AutoPtr<IMetaMethod> owner;
            ec = param->GetMethod(owner);
            String ownerName;
            if (nullptr != owner) {
                owner->GetName(ownerName);
            }
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaParameter", "GetMethod", name.string(), ec,
                         methodName.string(), ownerName.string());
        }
    }
}

//=========================================================================
// The interfaces of a coclass
//=========================================================================

void ReflectionInterfaces(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionInterfaces";
    CountCall(ctx, Channel::Reflection);

    // A coclass of two interfaces, so that what is walked is more than one.
    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassParcelable), klass);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassParcelable, ec, nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    Integer intfNumber = 0;
    ec = klass->GetInterfaceNumber(intfNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetInterfaceNumber", "none", ec,
                    intfNumber > 0, "at least one interface");

    Array<IMetaInterface*> intfs(intfNumber);
    ec = klass->GetAllInterfaces(intfs);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetAllInterfaces",
                    DescribeInteger("interfaces", intfNumber), ec,
                    EveryPlaceFilled(intfs), "an interface in every place");

    for (Integer i = 0;  i < intfs.GetLength();  i++) {
        IMetaInterface* intf = intfs[i];
        if (nullptr == intf) {
            continue;
        }

        String intfName;
        ec = intf->GetName(intfName);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetName", "none", ec,
                        intfName.GetLength() > 0, "a name");

        InterfaceID iid;
        ec = intf->GetInterfaceID(iid);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetInterfaceID", intfName.string(), ec,
                        !(iid == InterfaceID::Null), "an ID that is something");

        // An interface belongs to the component it was found in.
        AutoPtr<IMetaComponent> owner;
        ec = intf->GetComponent(owner);
        String ownerName;
        if (nullptr != owner) {
            owner->GetName(ownerName);
        }
        VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                     "IMetaInterface", "GetComponent", intfName.string(), ec,
                     kComponentName, ownerName.string());

        Integer methodNumber = 0;
        ec = intf->GetMethodNumber(methodNumber);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetMethodNumber", intfName.string(),
                        ec, methodNumber > 0, "at least one method");

        Array<IMetaMethod*> methods(methodNumber);
        ec = intf->GetAllMethods(methods);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetAllMethods", intfName.string(), ec,
                        EveryPlaceFilled(methods), "a method in every place");

        for (Integer j = 0;  j < methods.GetLength();  j++) {
            IMetaMethod* method = methods[j];
            if (nullptr == method) {
                continue;
            }

            String methodName, signature;
            method->GetName(methodName);
            ec = method->GetSignature(signature);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaMethod", "GetSignature", methodName.string(),
                            ec, signature.GetLength() > 0, "a signature");

            // Asked for by name and signature, the interface has to answer
            // with the method the walk found.
            AutoPtr<IMetaMethod> byName;
            ec = intf->GetMethod(methodName, signature, byName);
            String byNameName;
            if (nullptr != byName) {
                byName->GetName(byNameName);
            }
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaInterface", "GetMethod(name, signature)",
                         methodName.string(), ec, methodName.string(),
                         byNameName.string());

            // And the method is a method of this interface and not of another.
            AutoPtr<IMetaInterface> methodIntf;
            ec = method->GetInterface(methodIntf);
            String methodIntfName;
            if (nullptr != methodIntf) {
                methodIntf->GetName(methodIntfName);
            }
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaMethod", "GetInterface", methodName.string(), ec,
                         intfName.string(), methodIntfName.string());
        }

        /**
         * What an interface does not have, it does not hand out. Asking for a
         * name nobody has is answered the way the rest of the metadata answers
         * a question it has nothing to say to: with nothing, and not with a
         * method somebody else might take for the one they asked about.
         */
        AutoPtr<IMetaMethod> bogus;
        ec = intf->GetMethod(String("NoSuchMethod"), String("()"), bogus);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetMethod", "NoSuchMethod", ec,
                        nullptr == bogus, "no method for a name it does not have");
    }
}

//=========================================================================
// The enumerations and the constants
//=========================================================================

void ReflectionEnumerationsAndConstants(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionEnumerations";
    CountCall(ctx, Channel::Reflection);

    Integer enumnNumber = 0;
    ECode ec = ctx.metaComponent->GetEnumerationNumber(enumnNumber);
    Array<IMetaEnumeration*> enumns(enumnNumber);
    if (NOERROR == ec) {
        ec = ctx.metaComponent->GetAllEnumerations(enumns);
    }
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaComponent", "GetAllEnumerations",
                    DescribeInteger("enumerations", enumnNumber), ec,
                    EveryPlaceFilled(enumns), "an enumeration in every place");

    for (Integer i = 0;  i < enumns.GetLength();  i++) {
        IMetaEnumeration* enumn = enumns[i];
        if (nullptr == enumn) {
            continue;
        }

        String enumnName;
        ec = enumn->GetName(enumnName);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaEnumeration", "GetName", "none", ec,
                        enumnName.GetLength() > 0, "a name");

        Integer number = 0;
        ec = enumn->GetEnumeratorNumber(number);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaEnumeration", "GetEnumeratorNumber",
                        enumnName.string(), ec, number > 0, "at least one");

        Array<IMetaEnumerator*> enumrs(number);
        ec = enumn->GetAllEnumerators(enumrs);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaEnumeration", "GetAllEnumerators",
                        DescribeInteger("enumerators", number), ec,
                        EveryPlaceFilled(enumrs), "an enumerator in every place");

        for (Integer j = 0;  j < enumrs.GetLength();  j++) {
            IMetaEnumerator* enumr = enumrs[j];
            if (nullptr == enumr) {
                continue;
            }

            String name;
            ec = enumr->GetName(name);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaEnumerator", "GetName", enumnName.string(), ec,
                            name.GetLength() > 0, "a name");

            Integer value = -1;
            ec = enumr->GetValue(value);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaEnumerator", "GetValue", name.string(), ec,
                            value >= 0, "a value");

            // Asked for by its name, the enumeration has to answer with this
            // enumerator and its value.
            AutoPtr<IMetaEnumerator> byName;
            ec = enumn->GetEnumerator(name, byName);
            Integer byNameValue = -1;
            if (nullptr != byName) {
                byName->GetValue(byNameValue);
            }
            VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                          "IMetaEnumeration", "GetEnumerator(name)",
                          name.string(), ec, value, byNameValue);

            AutoPtr<IMetaEnumeration> owner;
            ec = enumr->GetEnumeration(owner);
            String ownerName;
            if (nullptr != owner) {
                owner->GetName(ownerName);
            }
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaEnumerator", "GetEnumeration", name.string(), ec,
                         enumnName.string(), ownerName.string());
        }

        // What the .cdl wrote down for StressEnum, asked for here so that the
        // walk is not only a walk: four enumerators, and the values in the
        // order they were declared.
        if (enumnName.Equals("StressEnum")) {
            VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                          "IMetaEnumeration", "GetEnumeratorNumber",
                          enumnName.string(), NOERROR, 4, number);
            static const char* const kNames[] = { "Zero", "One", "Two", "Three" };
            for (Integer j = 0;
                    (j < enumrs.GetLength()) && (j < 4);  j++) {
                if (nullptr == enumrs[j]) {
                    continue;
                }
                String name;
                enumrs[j]->GetName(name);
                Integer value = -1;
                enumrs[j]->GetValue(value);
                VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                             "IMetaEnumerator", "GetName", enumnName.string(),
                             NOERROR, kNames[j], name.string());
                VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                              "IMetaEnumerator", "GetValue", name.string(),
                              NOERROR, j, value);
            }
        }
    }

    /**
     * The constants, walked the same way. What a constant is a value of and
     * what its value says it is have to agree, and the value has to be there:
     * a constant without a value is a constant nobody can use.
     */
    const char* constScenario = "ReflectionConstants";
    Integer constNumber = 0;
    ec = ctx.metaComponent->GetConstantNumber(constNumber);
    Array<IMetaConstant*> consts(constNumber);
    if (NOERROR == ec) {
        ec = ctx.metaComponent->GetAllConstants(consts);
    }
    VerifyCondition(ctx, Channel::Reflection, constScenario, kComponentName,
                    "IMetaComponent", "GetAllConstants",
                    DescribeInteger("constants", constNumber), ec,
                    EveryPlaceFilled(consts), "a constant in every place");

    for (Integer i = 0;  i < consts.GetLength();  i++) {
        IMetaConstant* constt = consts[i];
        if (nullptr == constt) {
            continue;
        }

        String name;
        ec = constt->GetName(name);
        VerifyCondition(ctx, Channel::Reflection, constScenario, kComponentName,
                        "IMetaConstant", "GetName", "none", ec,
                        name.GetLength() > 0, "a name");

        TypeKind kind = TypeKind::Unknown;
        ec = constt->GetTypeKind(kind);
        VerifyCondition(ctx, Channel::Reflection, constScenario, kComponentName,
                        "IMetaConstant", "GetTypeKind", name.string(), ec,
                        TypeKind::Unknown != kind, "a kind of value");

        AutoPtr<IMetaValue> value;
        ec = constt->GetValue(value);
        VerifyOk(ctx, Channel::Reflection, constScenario, kComponentName,
                 "IMetaConstant", "GetValue", name.string(), ec,
                 nullptr != value);
        if (nullptr == value) {
            continue;
        }

        TypeKind valueKind = TypeKind::Unknown;
        ec = value->GetTypeKind(valueKind);
        VerifyCondition(ctx, Channel::Reflection, constScenario, kComponentName,
                        "IMetaValue", "GetTypeKind", name.string(), ec,
                        kind == valueKind, "the kind the constant says");
    }
}

//=========================================================================
// Calling through the metadata with every kind of argument
//=========================================================================

void ReflectionTypeMatrix(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionTypeMatrix";
    CountCall(ctx, Channel::Reflection);

    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassService), klass);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassService, ec, nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_IInterface, &object);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassService, ec, nullptr != object);
    if (nullptr == object) {
        return;
    }

    /**
     * Sixteen scalars in, sixteen out: every kind the language has, each of
     * them written into an argument list by its own setter and read back out
     * of the place the runtime was told to put the answer.
     */
    AutoPtr<IMetaMethod> method = FindMethod(klass, "TestMethod2");
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "GetAllMethods", "TestMethod2", NOERROR, nullptr != method);

    if (nullptr != method) {
        AutoPtr<IArgumentList> args;
        ec = method->CreateArgumentList(args);
        VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaMethod",
                 "CreateArgumentList", "TestMethod2", ec, nullptr != args);

        if (nullptr != args) {
            Long n = ctx.iterations;
            Integer in1  = (Integer)(n % kArgumentRange);
            Long    in2  = n * 3;
            Boolean in3  = (0 == (n % 2));
            Char    in4  = (Char)(U'a' + (n % 26));
            Short   in5  = (Short)(n % 32767);
            Double  in6  = (Double)n + 0.5;
            Float   in7  = (Float)(n % 1000) + 0.25f;
            Integer in8  = (Integer)(n % 251);
            Float   in9  = (Float)(n % 97) + 0.5f;
            Double  in10 = (Double)(n % 500) - 0.25;
            Double  in11 = (Double)(n % 77) * 1.5;
            Float   in12 = (Float)(n % 31) + 1.25f;
            Float   in13 = (Float)(n % 13) - 0.75f;
            Double  in14 = (Double)(n % 999) / 4.0;
            Double  in15 = (Double)(n % 64) + 0.125;
            Float   in16 = (Float)(n % 7) + 2.5f;

            Integer out1 = 0;  Long out2 = 0;    Boolean out3 = false;
            Char out4 = 0;     Short out5 = 0;   Double out6 = 0;
            Float out7 = 0;    Integer out8 = 0; Float out9 = 0;
            Double out10 = 0;  Double out11 = 0; Float out12 = 0;
            Float out13 = 0;   Double out14 = 0; Double out15 = 0;
            Float out16 = 0;

            ec = args->SetInputArgumentOfInteger(0, in1);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IArgumentList", "SetInputArgumentOfInteger",
                            DescribeInteger("index", 0), ec, true, "set");
            args->SetInputArgumentOfLong(1, in2);
            args->SetInputArgumentOfBoolean(2, in3);
            args->SetInputArgumentOfChar(3, in4);
            args->SetInputArgumentOfShort(4, in5);
            args->SetInputArgumentOfDouble(5, in6);
            args->SetInputArgumentOfFloat(6, in7);
            args->SetInputArgumentOfInteger(7, in8);
            args->SetInputArgumentOfFloat(8, in9);
            args->SetInputArgumentOfDouble(9, in10);
            args->SetInputArgumentOfDouble(10, in11);
            args->SetInputArgumentOfFloat(11, in12);
            args->SetInputArgumentOfFloat(12, in13);
            args->SetInputArgumentOfDouble(13, in14);
            args->SetInputArgumentOfDouble(14, in15);
            args->SetInputArgumentOfFloat(15, in16);

            args->SetOutputArgumentOfInteger(16, reinterpret_cast<HANDLE>(&out1));
            args->SetOutputArgumentOfLong(17, reinterpret_cast<HANDLE>(&out2));
            args->SetOutputArgumentOfBoolean(18, reinterpret_cast<HANDLE>(&out3));
            args->SetOutputArgumentOfChar(19, reinterpret_cast<HANDLE>(&out4));
            args->SetOutputArgumentOfShort(20, reinterpret_cast<HANDLE>(&out5));
            args->SetOutputArgumentOfDouble(21, reinterpret_cast<HANDLE>(&out6));
            args->SetOutputArgumentOfFloat(22, reinterpret_cast<HANDLE>(&out7));
            args->SetOutputArgumentOfInteger(23, reinterpret_cast<HANDLE>(&out8));
            args->SetOutputArgumentOfFloat(24, reinterpret_cast<HANDLE>(&out9));
            args->SetOutputArgumentOfDouble(25, reinterpret_cast<HANDLE>(&out10));
            args->SetOutputArgumentOfDouble(26, reinterpret_cast<HANDLE>(&out11));
            args->SetOutputArgumentOfFloat(27, reinterpret_cast<HANDLE>(&out12));
            args->SetOutputArgumentOfFloat(28, reinterpret_cast<HANDLE>(&out13));
            args->SetOutputArgumentOfDouble(29, reinterpret_cast<HANDLE>(&out14));
            args->SetOutputArgumentOfDouble(30, reinterpret_cast<HANDLE>(&out15));
            args->SetOutputArgumentOfFloat(31, reinterpret_cast<HANDLE>(&out16));

            ec = method->Invoke(object, args);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaMethod", "Invoke", "TestMethod2", ec,
                            NOERROR == ec, "the call made");

            std::string mismatch;
            NoteMismatch(mismatch, "result1", in1, out1);
            NoteMismatch(mismatch, "result2", in2, out2);
            NoteMismatch(mismatch, "result3", in3 ? 1 : 0, out3 ? 1 : 0);
            NoteMismatch(mismatch, "result4", in4, out4);
            NoteMismatch(mismatch, "result5", in5, out5);
            NoteMismatchReal(mismatch, "result6", in6, out6);
            NoteMismatchReal(mismatch, "result7", in7, out7);
            NoteMismatch(mismatch, "result8", in8, out8);
            NoteMismatchReal(mismatch, "result9", in9, out9);
            NoteMismatchReal(mismatch, "result10", in10, out10);
            NoteMismatchReal(mismatch, "result11", in11, out11);
            NoteMismatchReal(mismatch, "result12", in12, out12);
            NoteMismatchReal(mismatch, "result13", in13, out13);
            NoteMismatchReal(mismatch, "result14", in14, out14);
            NoteMismatchReal(mismatch, "result15", in15, out15);
            NoteMismatchReal(mismatch, "result16", in16, out16);

            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaMethod", "Invoke", "TestMethod2: every argument",
                            ec, mismatch.empty(),
                            mismatch.empty() ? "every argument back" : mismatch.c_str());
        }
    }

    /**
     * A String in and a String out, which is the one argument that is not a
     * value the caller owns but a thing of its own with a life of its own.
     */
    AutoPtr<IMetaMethod> strMethod = FindMethod(klass, "TestMethod3");
    if (nullptr != strMethod) {
        AutoPtr<IArgumentList> args;
        ec = strMethod->CreateArgumentList(args);
        VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaMethod",
                 "CreateArgumentList", "TestMethod3", ec, nullptr != args);
        if (nullptr != args) {
            Integer in = (Integer)(ctx.iterations % kArgumentRange);
            char text[64];
            snprintf(text, sizeof(text), "soak-%lld", (long long)ctx.iterations);
            String inStr(text);
            Integer outInteger = 0;
            String outStr;

            args->SetInputArgumentOfInteger(0, in);
            args->SetInputArgumentOfString(1, inStr);
            args->SetOutputArgumentOfInteger(2, reinterpret_cast<HANDLE>(&outInteger));
            args->SetOutputArgumentOfString(3, reinterpret_cast<HANDLE>(&outStr));

            ec = strMethod->Invoke(object, args);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaMethod", "Invoke", "TestMethod3", ec,
                            NOERROR == ec, "the call made");
            VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                          "IMetaMethod", "Invoke", DescribeInteger("arg1", in), ec,
                          in, outInteger);
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaMethod", "Invoke", inStr.string(), ec,
                         inStr.string(), outStr.string());
        }
    }

    /**
     * An enumeration: not one of the kinds a value can be on its own, and the
     * one the metadata has to say is an enumeration rather than an Integer
     * that happens to have the same number in it.
     */
    AutoPtr<IMetaMethod> enumMethod = FindMethod(klass, "TestMethod7");
    if (nullptr != enumMethod) {
        AutoPtr<IArgumentList> args;
        ec = enumMethod->CreateArgumentList(args);
        VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaMethod",
                 "CreateArgumentList", "TestMethod7", ec, nullptr != args);
        if (nullptr != args) {
            static const char* const kNames[] = { "Zero", "One", "Two", "Three" };
            Integer which = (Integer)(ctx.iterations % 4);
            Integer outInteger = -1;
            String outStr;

            ec = args->SetInputArgumentOfEnumeration(0, which);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IArgumentList", "SetInputArgumentOfEnumeration",
                            DescribeInteger("value", which), ec, true, "set");
            args->SetOutputArgumentOfInteger(1, reinterpret_cast<HANDLE>(&outInteger));
            args->SetOutputArgumentOfString(2, reinterpret_cast<HANDLE>(&outStr));

            ec = enumMethod->Invoke(object, args);
            VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                            "IMetaMethod", "Invoke", "TestMethod7", ec,
                            NOERROR == ec, "the call made");
            VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                          "IMetaMethod", "Invoke", DescribeInteger("arg1", which),
                          ec, which, outInteger);
            VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                         "IMetaMethod", "Invoke", DescribeInteger("arg1", which),
                         ec, kNames[which], outStr.string());
        }
    }
}

//=========================================================================
// The component nobody in this process has asked about
//=========================================================================

static std::mutex      gBigLock;
static IMetaComponent* gBigComponent = nullptr;
static Boolean         gBigTried     = false;
static std::atomic<Long> gBigCursor{0};

/**
 * The metadata of libcore, made once and shared by every worker afterwards:
 * it is one component in this process no matter how often it is asked for, and
 * what is wanted here is to walk it and not to load it again.
 */
static IMetaComponent* AcquireBigComponent(
    /* [in] */ WorkerContext& ctx)
{
    std::lock_guard<std::mutex> lock(gBigLock);
    if (nullptr != gBigComponent) {
        return gBigComponent;
    }
    if (gBigTried) {
        return nullptr;
    }
    gBigTried = true;

    AutoPtr<IMetaComponent> big;
    ECode ec = CoGetComponentMetadataWithPath(String(kBigComponent), nullptr, big);
    if (FAILED(ec) || (nullptr == big)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Reflection, "ReflectionBigComponent", kBigComponent,
             "IMetaComponent", "CoGetComponentMetadataWithPath", kBigComponent,
             "the metadata", actualText);
        return nullptr;
    }

    big->AddRef();
    gBigComponent = big;
    return gBigComponent;
}

void ReflectionBigComponent(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionBigComponent";
    CountCall(ctx, Channel::Reflection);

    IMetaComponent* big = AcquireBigComponent(ctx);
    if (nullptr == big) {
        return;
    }

    Integer coclassNumber = 0;
    ECode ec = big->GetCoclassNumber(coclassNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                    "IMetaComponent", "GetCoclassNumber", "none", ec,
                    coclassNumber > 0, "at least one coclass");
    if (coclassNumber <= 0) {
        return;
    }

    Array<IMetaCoclass*> klasses(coclassNumber);
    ec = big->GetAllCoclasses(klasses);
    VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                    "IMetaComponent", "GetAllCoclasses",
                    DescribeInteger("coclasses", coclassNumber), ec,
                    EveryPlaceFilled(klasses), "a coclass in every place");

    /**
     * One coclass per call, and a different one each time: the cursor is what
     * makes a long run walk the whole component instead of the first coclass
     * of it over and over, and it is what asks each coclass for its methods
     * for the first time exactly once.
     */
    Long cursor = gBigCursor.fetch_add(1);
    Integer at = (Integer)(cursor % coclassNumber);
    IMetaCoclass* klass = klasses[at];
    if (nullptr == klass) {
        return;
    }

    String klassName;
    ec = klass->GetName(klassName);
    VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                    "IMetaCoclass", "GetName", DescribeInteger("index", at), ec,
                    klassName.GetLength() > 0, "a name");

    Integer methodNumber = 0;
    ec = klass->GetMethodNumber(methodNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                    "IMetaCoclass", "GetMethodNumber", klassName.string(), ec,
                    methodNumber >= 0, "a number of methods");
    if (methodNumber <= 0) {
        return;
    }

    Array<IMetaMethod*> methods(methodNumber);
    ec = klass->GetAllMethods(methods);
    VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                    "IMetaCoclass", "GetAllMethods",
                    DescribeInteger("methods", methodNumber), ec,
                    EveryPlaceFilled(methods), "a method in every place");

    Integer asked = 0;
    for (Integer i = 0;
            (i < methods.GetLength()) && (asked < kBigMethodsPerCoclass);
            i++) {
        IMetaMethod* method = methods[i];
        if (nullptr == method) {
            continue;
        }
        asked++;

        String methodName;
        ec = method->GetName(methodName);
        VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                        "IMetaMethod", "GetName", DescribeInteger("index", i), ec,
                        methodName.GetLength() > 0, "a name");

        Integer number = 0;
        ec = method->GetParameterNumber(number);
        if (number <= 0) {
            continue;
        }

        Array<IMetaParameter*> params(number);
        ec = method->GetAllParameters(params);
        VerifyParametersWhole(ctx, scenario, methodName.string(), params, ec);

        for (Integer j = 0;  j < params.GetLength();  j++) {
            IMetaParameter* param = params[j];
            if (nullptr == param) {
                continue;
            }
            String name;
            ec = param->GetName(name);
            VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                            "IMetaParameter", "GetName", methodName.string(), ec,
                            name.GetLength() > 0, "a name");

            /**
             * Some parameters of a component have no type in its metadata -
             * the interfaces of the runtime itself are not written into the
             * type table of every component that mentions them. That is not a
             * fault of the metadata, but it is worth counting: it is the shape
             * of parameter a caller that asks for the type without looking at
             * the answer comes to grief on.
             */
            AutoPtr<IMetaType> type;
            ec = param->GetType(type);
            if (nullptr == type) {
                ctx.stats->reflectionNoType.fetch_add(1);
            }
        }

        // The list one call is made through, which is the piece the runtime
        // builds for every call it marshals.
        AutoPtr<IArgumentList> args;
        ec = method->CreateArgumentList(args);
        if (NOERROR == ec) {
            VerifyOk(ctx, Channel::Reflection, scenario, kBigComponent,
                     "IMetaMethod", "CreateArgumentList", methodName.string(), ec,
                     nullptr != args);
        }
    }
}

//=========================================================================
// Several threads asking for the same thing for the first time
//=========================================================================

static std::mutex      gFreshLock;
static Long            gFreshBurstId    = -1;
static Integer         gFreshIndex      = 0;
static std::atomic<Long> gFreshCursor{0};

/**
 * Which coclass this burst is about. Every thread of a burst has to ask about
 * the same one - that is the contention - and every burst has to be about one
 * nobody has asked about before, because the building only happens the first
 * time. The iteration of the run is what tells two bursts apart.
 */
static Integer FreshCoclassForBurst(
    /* [in] */ Long burstId,
    /* [in] */ Integer coclassNumber)
{
    std::lock_guard<std::mutex> lock(gFreshLock);
    if (gFreshBurstId != burstId) {
        gFreshBurstId = burstId;
        gFreshIndex = (Integer)(gFreshCursor.fetch_add(1) % coclassNumber);
    }
    return gFreshIndex;
}

static void BodyFreshBuild(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer seed)
{
    const char* scenario = "ReflectionConcurrentBuild";
    (void)seed;

    IMetaComponent* big = AcquireBigComponent(ctx);
    if (nullptr == big) {
        return;
    }

    Integer coclassNumber = 0;
    if (FAILED(big->GetCoclassNumber(coclassNumber)) || (coclassNumber <= 0)) {
        return;
    }

    Array<IMetaCoclass*> klasses(coclassNumber);
    if (FAILED(big->GetAllCoclasses(klasses))) {
        return;
    }

    Integer at = FreshCoclassForBurst(ctx.iterations, coclassNumber);
    IMetaCoclass* klass = klasses[at];
    if (nullptr == klass) {
        return;
    }

    Integer methodNumber = 0;
    if (FAILED(klass->GetMethodNumber(methodNumber)) || (methodNumber <= 0)) {
        return;
    }

    Array<IMetaMethod*> methods(methodNumber);
    ECode ec = klass->GetAllMethods(methods);
    VerifyCondition(ctx, Channel::Reflection, scenario, kBigComponent,
                    "IMetaCoclass", "GetAllMethods",
                    DescribeInteger("coclass", at), ec,
                    EveryPlaceFilled(methods), "a method in every place");

    for (Integer i = 0;  i < methods.GetLength();  i++) {
        IMetaMethod* method = methods[i];
        if (nullptr == method) {
            continue;
        }

        Integer number = 0;
        if (FAILED(method->GetParameterNumber(number)) || (number <= 0)) {
            continue;
        }

        Array<IMetaParameter*> params(number);
        ec = method->GetAllParameters(params);
        VerifyParametersWhole(ctx, scenario, "GetAllParameters", params, ec);

        for (Integer j = 0;  j < params.GetLength();  j++) {
            if (nullptr == params[j]) {
                continue;
            }
            String name;
            params[j]->GetName(name);
        }

        AutoPtr<IArgumentList> args;
        ec = method->CreateArgumentList(args);
        if (NOERROR == ec) {
            VerifyOk(ctx, Channel::Reflection, scenario, kBigComponent,
                     "IMetaMethod", "CreateArgumentList",
                     DescribeInteger("method", i), ec, nullptr != args);
        }
    }
}

void ReflectionConcurrentBuild(
    /* [in] */ WorkerContext& ctx)
{
    if (!ctx.reflectionReady) {
        return;
    }

    // It is a burst of threads asking about one coclass and not one thread
    // asking about several: what is contended over is the building, and the
    // building only happens when it is asked for. Two threads are the least
    // that can contend, and eight the most this run asks the scheduler for.
    RunBurst(ctx, BurstSize(ctx), &BodyFreshBuild, "ReflectionConcurrentBuild");
}

} // namespace stress
} // namespace como
