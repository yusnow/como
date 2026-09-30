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

// Bug hunting on the protocol of a call: the bytes of a request, and what
// the stub does with them. A request is made here by hand - the magic
// number, the place of the interface in the stub, the place of the method
// in it, and whatever is put behind them as its arguments - and it is
// handed to the stub the way the channel hands over what came in over the
// wire.
//
// What is asked of the stub is what a caller can do to it: bytes that are
// not a request at all, a request that names an interface or a method that
// is not there, and above all a request whose header is whole but whose
// arguments are not - none of them, one byte of them, bytes that are not
// what the method is written to take.
//
// A stub that is given a request it cannot answer says so with its ECode.
// What it never does is call the method anyway and hand it what happens to
// be lying in the variables it did not read into.

#include "como.text.CChoiceFormat.h"
#include "como.text.IChoiceFormat.h"
#include "como.util.CStringTokenizer.h"
#include "como.util.IStringTokenizer.h"
#include <comoapi.h>
#include <comorpc.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <climits>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace como;
using como::text::CChoiceFormat;
using como::text::IID_IChoiceFormat;
using como::util::CStringTokenizer;
using como::util::IID_IStringTokenizer;
using como::util::IStringTokenizer;

namespace {

// What a request is made of: the magic number, the place of the interface
// in the stub, the place of the method in it, a clock, and then whatever
// the arguments come to.
std::vector<Byte> MakeRequest(
    /* [in] */ Integer interfaceIndex,
    /* [in] */ Integer methodIndex,
    /* [in] */ const std::vector<Byte>& args)
{
    std::vector<Byte> request;

    auto putInteger = [&](Integer value) {
        for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
            request.push_back((Byte)((value >> (i * 8)) & 0xFF));
        }
    };

    putInteger(RPC_MAGIC_NUMBER);
    putInteger(interfaceIndex);
    putInteger(methodIndex);

    /**
     * A Long is asked for on an 8-byte boundary, and what has been written
     * so far is three Integers - twelve bytes, which is four short of one:
     * the clock of a request does not start where the last Integer ended,
     * it starts at the next boundary, and the bytes in between are padding
     * that nobody reads.
     */
    while ((request.size() % 8) != 0) {
        request.push_back((Byte)0x00);
    }

    for (Integer i = 0; i < (Integer)sizeof(Long); i++) {
        request.push_back((Byte)0x5A);
    }

    request.insert(request.end(), args.begin(), args.end());
    return request;
}

// What the stub makes of a request, and what it answers with.
ECode Ask(
    /* [in] */ IStub* stub,
    /* [in] */ const std::vector<Byte>& request,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    AutoPtr<IParcel> argParcel;
    if (FAILED(CoCreateParcel(RPCType::Local, argParcel))) {
        return E_RUNTIME_EXCEPTION;
    }
    if (nullptr == argParcel) {
        return E_RUNTIME_EXCEPTION;
    }

    if (request.size() > 0) {
        ECode ec = argParcel->SetData(
                reinterpret_cast<HANDLE>(
                        const_cast<Byte*>(request.data())),
                (Long)request.size());
        if (FAILED(ec)) {
            return ec;
        }
    }

    /**
     * The parcel the results are written into is made here, the way the
     * channel makes it before it hands a request over: what the stub is
     * given is a place to write the answer into, and what it does with a
     * request that is not one is decided before it writes anything there.
     */
    if (FAILED(CoCreateParcel(RPCType::Local, resParcel))) {
        return E_RUNTIME_EXCEPTION;
    }

    return stub->Invoke(argParcel, resParcel);
}

// What a method of an object is, as the stub numbers it: the place of the
// interface in the list the stub makes from the coclass, and the place of
// the method in that interface. Both are counted here the way they are
// counted there, so what is asked for here is what is asked for there.
struct MethodRef
{
    Integer interfaceIndex = 0;
    Integer methodIndex = 0;
    String  name;
    Integer inArguments = 0;
    Boolean hasInString = false;
};

std::vector<MethodRef> ListMethods(
    /* [in] */ IInterface* object)
{
    std::vector<MethodRef> methods;

    AutoPtr<IObject> obj = IObject::Probe(object);
    if (nullptr == obj) {
        return methods;
    }

    AutoPtr<IMetaCoclass> klass;
    if (FAILED(obj->GetCoclass(klass)) || (nullptr == klass)) {
        return methods;
    }

    Integer interfaceNumber = 0;
    if (FAILED(klass->GetInterfaceNumber(interfaceNumber)) ||
                                                (interfaceNumber <= 0)) {
        return methods;
    }

    Array<IMetaInterface*> interfaces(interfaceNumber);
    if (interfaces.IsNull()) {
        return methods;
    }
    if (FAILED(klass->GetAllInterfaces(interfaces))) {
        return methods;
    }

    for (Integer i = 0; i < interfaceNumber; i++) {
        IMetaInterface* mintf = interfaces[i];
        if (nullptr == mintf) {
            continue;
        }

        Integer methodNumber = 0;
        if (FAILED(mintf->GetMethodNumber(methodNumber))) {
            continue;
        }

        for (Integer m = 0; m < methodNumber; m++) {
            AutoPtr<IMetaMethod> mm;
            if (FAILED(mintf->GetMethod(m, mm)) || (nullptr == mm)) {
                continue;
            }

            MethodRef ref;
            ref.interfaceIndex = i;
            ref.methodIndex = m;
            (void)mm->GetName(ref.name);

            Integer paramNumber = 0;
            if (SUCCEEDED(mm->GetParameterNumber(paramNumber)) &&
                                                    (paramNumber > 0)) {
                Array<IMetaParameter*> params(paramNumber);
                if (!params.IsNull() &&
                        SUCCEEDED(mm->GetAllParameters(params))) {
                    for (Integer p = 0; p < paramNumber; p++) {
                        if (nullptr == params[p]) {
                            continue;
                        }
                        IOAttribute ioAttr;
                        TypeKind kind;
                        if (FAILED(params[p]->GetIOAttribute(ioAttr))) {
                            continue;
                        }
                        (void)params[p]->GetTypeKind(kind);
                        if (ioAttr == IOAttribute::IN) {
                            ref.inArguments++;
                            if (kind == TypeKind::String) {
                                ref.hasInString = true;
                            }
                        }
                    }
                }
            }

            methods.push_back(ref);
        }
    }

    return methods;
}

// The object every request in here is made for: one that has a method that
// takes a String, and one that takes nothing at all.
AutoPtr<IInterface> MakeObject()
{
    AutoPtr<IStringTokenizer> tokenizer;
    if (FAILED(CStringTokenizer::New(String("a b c"), String(" "), false,
                            IID_IStringTokenizer, (IInterface**)&tokenizer))) {
        return nullptr;
    }
    return tokenizer;
}

Boolean IsWhole(
    /* [in] */ IStub* stub,
    /* [in] */ const MethodRef& method)
{
    AutoPtr<IParcel> res;
    return SUCCEEDED(Ask(stub, MakeRequest(method.interfaceIndex,
                                           method.methodIndex, {}), res));
}

// The arguments a method is written to take, written out the way whoever is
// asking it writes them - each one by the call the proxy itself makes for its
// kind - so that what comes out is a request the stub takes as a whole one.
//
// A request made this way reaches places a request of random bytes does not:
// random ones are turned away at the first length they are asked for, while
// one that is whole is read to the end of what it carries, past every length
// into the argument itself.
Boolean WriteGoodArguments(
    /* [in] */ IInterface* object,
    /* [in] */ const MethodRef& method,
    /* [in] */ IParcel* parcel)
{
    AutoPtr<IObject> obj = IObject::Probe(object);
    if (nullptr == obj) {
        return false;
    }

    AutoPtr<IMetaCoclass> klass;
    if (FAILED(obj->GetCoclass(klass)) || (nullptr == klass)) {
        return false;
    }

    Integer interfaceNumber = 0;
    if (FAILED(klass->GetInterfaceNumber(interfaceNumber)) ||
                                            (interfaceNumber <= 0)) {
        return false;
    }

    Array<IMetaInterface*> interfaces(interfaceNumber);
    if (interfaces.IsNull() || FAILED(klass->GetAllInterfaces(interfaces))) {
        return false;
    }
    if (method.interfaceIndex >= interfaceNumber) {
        return false;
    }

    IMetaInterface* mintf = interfaces[method.interfaceIndex];
    if (nullptr == mintf) {
        return false;
    }

    AutoPtr<IMetaMethod> mm;
    if (FAILED(mintf->GetMethod(method.methodIndex, mm)) || (nullptr == mm)) {
        return false;
    }

    Integer paramNumber = 0;
    if (FAILED(mm->GetParameterNumber(paramNumber)) || (paramNumber <= 0)) {
        return false;
    }

    Array<IMetaParameter*> params(paramNumber);
    if (params.IsNull() || FAILED(mm->GetAllParameters(params))) {
        return false;
    }

    /**
     * A method is left out when one of its arguments is of a kind this was not
     * written to write: a request with that one missing is not a whole request,
     * which is what the case below wants to change bytes of.
     */
    Boolean everyOneWritten = true;

    for (Integer p = 0;  p < paramNumber;  p++) {
        IMetaParameter* param = params[p];
        if (nullptr == param) {
            continue;
        }

        IOAttribute ioAttr;
        if (FAILED(param->GetIOAttribute(ioAttr)) ||
                                    (ioAttr != IOAttribute::IN)) {
            continue;    // what comes back is written by the object, not here
        }

        TypeKind kind;
        if (FAILED(param->GetTypeKind(kind))) {
            continue;
        }

        switch (kind) {
            case TypeKind::Char:
                (void)parcel->WriteChar('q');
                break;
            case TypeKind::Byte:
                (void)parcel->WriteByte(1);
                break;
            case TypeKind::Short:
                (void)parcel->WriteShort(1);
                break;
            case TypeKind::Integer:
                /** Zero rather than something else: an index of nothing is
                 *  what most of these arguments are, and an object asked for
                 *  the interface or the item numbered zero answers. */
                (void)parcel->WriteInteger(0);
                break;
            case TypeKind::Long:
                (void)parcel->WriteLong(1);
                break;
            case TypeKind::Float:
                (void)parcel->WriteFloat(1.0f);
                break;
            case TypeKind::Double:
                (void)parcel->WriteDouble(1.0);
                break;
            case TypeKind::Boolean:
                (void)parcel->WriteBoolean(true);
                break;
            case TypeKind::String:
                (void)parcel->WriteString(String("a string that is asked for"));
                break;
            case TypeKind::ECode:
                (void)parcel->WriteECode(NOERROR);
                break;
            case TypeKind::Enum:
                (void)parcel->WriteEnumeration(1);
                break;
            case TypeKind::Interface:
                (void)parcel->WriteInterface(nullptr);
                break;
            default:
                everyOneWritten = false;
                break;    // an argument nobody was asked for is written no way
        }
    }

    return everyOneWritten;
}

//-------------------------------------------------------------------------

/**
 * The header of a request is whole and the arguments are not there: a
 * method that is written to take an argument is not called without one.
 *
 * What was asked for is the whole of the method's parameters, and what is
 * behind the header is nothing at all - or one byte of it, which is not
 * enough for any of them either.
 */
TEST(RPCProto, AnArgumentThatIsNotSent)
{
    AutoPtr<IInterface> object = MakeObject();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty()) << "the object has no methods to call";

    Integer asked = 0;
    for (const MethodRef& method : methods) {
        if (method.inArguments <= 0) {
            continue;
        }
        asked++;

        for (Integer argBytes : { (Integer)0, (Integer)1, (Integer)2 }) {
            std::vector<Byte> args(argBytes, (Byte)0x00);
            AutoPtr<IParcel> res;
            ECode ec = Ask(stub, MakeRequest(method.interfaceIndex,
                                             method.methodIndex, args), res);

            EXPECT_TRUE(FAILED(ec))
                      << "\"" << method.name.string() << "\" is written to"
                      << " take " << (long long)method.inArguments
                      << " argument(s), and was called with " << (long long)argBytes
                      << " byte(s) of them";
        }
    }

    EXPECT_LT(0, asked) << "no method of the object takes an argument";
}

/**
 * Bytes that are not a request at all: they are turned away, and they are
 * turned away before anything is asked of the object.
 */
TEST(RPCProto, BytesThatAreNotARequest)
{
    AutoPtr<IInterface> object = MakeObject();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    // Nothing at all, and a byte or two of nothing.
    for (Integer size : { (Integer)0, (Integer)1, (Integer)3, (Integer)7 }) {
        AutoPtr<IParcel> res;
        std::vector<Byte> bytes(size, (Byte)0x00);
        EXPECT_TRUE(FAILED(Ask(stub, bytes, res)))
                  << (long long)size << " byte(s) were taken as a request";
    }

    // A magic number that is not the one, and everything else whole.
    std::vector<Byte> bad = MakeRequest(0, 4, {});
    ASSERT_GE((Integer)bad.size(), (Integer)sizeof(Integer));
    for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
        bad[i] = (Byte)0x00;
    }
    AutoPtr<IParcel> res;
    EXPECT_TRUE(FAILED(Ask(stub, bad, res)))
              << "a request with the wrong magic number was taken";

    // Random bytes, of every length up to a few hundred.
    std::mt19937 random(20260925);
    for (Integer round = 0; round < 200; round++) {
        Integer size = (Integer)(random() % 200);
        std::vector<Byte> bytes(size);
        for (Integer i = 0; i < size; i++) {
            bytes[i] = (Byte)(random() & 0xFF);
        }

        AutoPtr<IParcel> res2;
        ECode ec = Ask(stub, bytes, res2);

        // What is asked for is the magic number: bytes that do not carry it
        // are not a request, however many of them there are.
        Boolean carriesMagic = false;
        if (size >= (Integer)sizeof(Integer)) {
            Integer magic = 0;
            for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
                magic |= ((Integer)(bytes[i] & 0xFF)) << (i * 8);
            }
            carriesMagic = (magic == RPC_MAGIC_NUMBER);
        }
        if (!carriesMagic) {
            EXPECT_TRUE(FAILED(ec)) << "round " << (long long)round
                                    << ": " << (long long)size
                                    << " random byte(s) were taken";
        }
    }
}

/**
 * An interface or a method that is not there: the stub says so, and it says
 * so without asking the object anything.
 */
TEST(RPCProto, AnIndexThatIsNotInTheStub)
{
    AutoPtr<IInterface> object = MakeObject();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty());

    const MethodRef& method = methods[0];

    const Integer INTERFACES[] = { -1, INT_MIN, INT_MAX, 1000, 100000 };
    for (Integer i : INTERFACES) {
        AutoPtr<IParcel> res;
        EXPECT_TRUE(FAILED(Ask(stub, MakeRequest(i, method.methodIndex, {}), res)))
                  << "interface index " << (long long)i << " was taken";
    }

    const Integer METHODS[] = { -1, INT_MIN, INT_MAX, 1000, 100000 };
    for (Integer m : METHODS) {
        AutoPtr<IParcel> res;
        EXPECT_TRUE(FAILED(Ask(stub, MakeRequest(method.interfaceIndex, m, {}), res)))
                  << "method index " << (long long)m << " was taken";
    }
}

/**
 * Arguments that are bytes no method was written to take: whatever is made
 * of them, the object is not left in a state it cannot be called in again.
 */
TEST(RPCProto, ArgumentsThatAreNotWhatTheMethodTakes)
{
    AutoPtr<IInterface> object = MakeObject();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty());

    std::mt19937 random(20260926);

    for (const MethodRef& method : methods) {
        for (Integer round = 0; round < 20; round++) {
            Integer size = (Integer)(random() % 64);
            std::vector<Byte> args(size);
            for (Integer i = 0; i < size; i++) {
                args[i] = (Byte)(random() & 0xFF);
            }

            AutoPtr<IParcel> res;
            (void)Ask(stub, MakeRequest(method.interfaceIndex,
                                        method.methodIndex, args), res);
        }
    }

    // Whatever the object was asked for in between, a method that takes
    // nothing and does not move the object along is still answered. What
    // does move it along - the next token out of it - is left out of this:
    // a call that was answered takes its token, and asking for one that is
    // not there any more is the object answering for itself, not a stub
    // that was left unable to answer.
    for (const MethodRef& method : methods) {
        if (method.inArguments > 0) {
            continue;
        }
        String name = method.name;
        if (!name.StartsWith("Count") && !name.StartsWith("Get") &&
            !name.StartsWith("Has") && !name.StartsWith("Is")) {
            continue;
        }
        EXPECT_TRUE(IsWhole(stub, method))
                  << "\"" << name.string() << "\" stopped being"
                  << " answered after the bytes it was given";
    }
}

/**
 * The same request asked twice comes back the same way, and a request that
 * is not one in between does not change what a request that is one is
 * answered with.
 */
TEST(RPCProto, WhatIsAskedTwiceComesBackTheSame)
{
    AutoPtr<IInterface> object = MakeObject();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty());

    // A method that takes nothing: a whole request for it is only its header.
    MethodRef whole;
    Boolean found = false;
    for (const MethodRef& method : methods) {
        if (0 == method.inArguments) {
            whole = method;
            found = true;
            break;
        }
    }
    ASSERT_TRUE(found) << "no method of the object takes nothing";

    std::vector<Byte> request = MakeRequest(whole.interfaceIndex,
                                            whole.methodIndex, {});

    AutoPtr<IParcel> first, second;
    ECode ecFirst = Ask(stub, request, first);
    ECode ecSecond = Ask(stub, request, second);
    EXPECT_EQ(ecFirst, ecSecond);

    // Bytes that are not a request, and then the whole request again.
    for (Integer round = 0; round < 50; round++) {
        std::vector<Byte> junk(round, (Byte)0xFF);
        AutoPtr<IParcel> junkRes;
        (void)Ask(stub, junk, junkRes);
    }

    AutoPtr<IParcel> after;
    ECode ecAfter = Ask(stub, request, after);
    EXPECT_EQ(ecFirst, ecAfter) << "a whole request was answered differently"
                                << " after the bytes that were not one";

    // And the object still answers it the same way it did at first.
    AutoPtr<IParcel> again;
    EXPECT_EQ(ecFirst, Ask(stub, request, again));
}

}  // namespace

/**
 * A request that is whole, with bytes of it changed: whatever a method is
 * given, it is given as something the stub read out of a parcel, and it is
 * not asked for anything that is not there.
 *
 * This is the case the two above it do not reach. Random bytes are turned
 * away at once - the first length asked for is not one any parcel could have
 * held - so a whole request is made first, the way whoever calls the object
 * makes it, and it is that request whose bytes are changed: one of them, a
 * handful of them, or everything behind the header cut off at some place or
 * other. Those are requests the stub reads to the end of what they carry, and
 * where a length that is not one is left unanswered it is read as far as it
 * goes.
 */
TEST(RPCProto, AWholeRequestWithBytesOfItChanged)
{
    AutoPtr<IInterface> object = MakeObject();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty());

    std::mt19937 random(20260927);

    /**
     * Only the header is left alone: changing it changes which method is
     * being asked for, and that is another case's business.
     */
    const size_t HEADER = 24;

    /** How many of these methods were asked with the arguments they take: a
     *  request none of them was written to take would change bytes nobody
     *  reads. */
    Integer takenWhole = 0;

    for (const MethodRef& method : methods) {
        if (method.inArguments == 0) {
            continue;    // a request with no arguments to it has nothing here
        }

        AutoPtr<IParcel> writer;
        ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
        if (! WriteGoodArguments(object, method, writer)) {
            continue;    // an argument this cannot write out is another sort
        }

        HANDLE argsData = 0;
        Long argsSize = 0;
        ASSERT_EQ(NOERROR, writer->GetData(argsData));
        ASSERT_EQ(NOERROR, writer->GetDataSize(argsSize));
        ASSERT_GT(argsSize, 0) << method.name.string();

        std::vector<Byte> args(reinterpret_cast<Byte*>(argsData),
                    reinterpret_cast<Byte*>(argsData) + (size_t)argsSize);

        const std::vector<Byte> whole = MakeRequest(method.interfaceIndex,
                                                    method.methodIndex, args);
        ASSERT_GT(whole.size(), HEADER);

        /**
         * Whatever this method answers for these arguments - an answer it is
         * allowed to refuse them - it answers the same thing when it is asked
         * the same thing twice. Some of them do refuse: an index that is asked
         * for an interface that is not there is one of the arguments here, and
         * refusing an index of that sort is the method answering for itself.
         */
        AutoPtr<IParcel> once;
        AutoPtr<IParcel> twice;
        ECode first = Ask(stub, whole, once);
        ECode second = Ask(stub, whole, twice);
        EXPECT_EQ(first, second) << "\"" << method.name.string() << "\" was"
                    << " asked the whole request twice and answered 0x"
                    << std::hex << (long long)first << " then 0x"
                    << (long long)second << std::dec;
        if (SUCCEEDED(first)) {
            takenWhole++;
        }

        for (Integer round = 0;  round < 40;  round++) {
            std::vector<Byte> request = whole;

            if ((random() % 2) == 0) {
                Integer howMany = 1 + (Integer)(random() % 4);
                for (Integer i = 0;  i < howMany;  i++) {
                    size_t at = HEADER +
                            (size_t)(random() % (request.size() - HEADER));
                    request[at] = (Byte)(random() & 0xFF);
                }
            }
            else {
                /** A request that stops short somewhere behind the header. */
                request.resize(HEADER +
                        (size_t)(random() % (request.size() - HEADER + 1)));
            }

            AutoPtr<IParcel> answer;
            (void)Ask(stub, request, answer);
        }
    }

    EXPECT_GT(takenWhole, 0) << "no method was asked with the arguments it"
                             << " takes: there was nothing here to change the"
                             << " bytes of";

    /** And the object still answers a request that is whole. */
    for (const MethodRef& method : methods) {
        if (method.inArguments > 0) {
            continue;
        }
        String name = method.name;
        if (!name.StartsWith("Count") && !name.StartsWith("Get") &&
            !name.StartsWith("Has") && !name.StartsWith("Is")) {
            continue;
        }
        EXPECT_TRUE(IsWhole(stub, method))
                  << "the request for \"" << name.string() << " stopped"
                  << " being answered after the requests that were changed";
    }
}

//-------------------------------------------------------------------------

namespace {

/**
 * An object of a coclass of libcore whose method takes arrays: what the method
 * is written to take is a row of Doubles and a row of Strings, the two of them
 * of the same length.
 */
AutoPtr<IInterface> MakeChoiceFormat()
{
    AutoPtr<IInterface> object;
    if (FAILED(CChoiceFormat::New(String("0#are no files|1#is one file|1<are many files"),
                                    IID_IChoiceFormat, (IInterface**)&object))) {
        return nullptr;
    }
    return object;
}

/**
 * The two arguments of that method, written the way whoever asks for the call
 * writes them - an array by the one call the proxy makes for an array - so that
 * what comes out is bytes a caller could have sent.
 *
 * The first of the two is written as an array of the kind the method takes, or,
 * when it is asked to say otherwise, as an array of another kind of element: a
 * request is bytes, and what they say an array holds is what is believed of it.
 */
std::vector<Byte> MakeSetChoicesArguments(
    /* [in] */ Long length,
    /* [in] */ Boolean theKindTheMethodTakes)
{
    AutoPtr<IParcel> writer;
    if (FAILED(CoCreateParcel(RPCType::Local, writer)) || (nullptr == writer)) {
        return {};
    }

    if (theKindTheMethodTakes) {
        Array<Double> limits(length);
        for (Long i = 0;  i < length;  i++) {
            limits[i] = (Double)i;
        }
        if (FAILED(writer->WriteArray(limits))) {
            return {};
        }
    }
    else {
        /**
         * One byte to an element where the method reads eight: what is asked
         * for is an eighth of what is read.
         */
        Array<Char> limits(length);
        for (Long i = 0;  i < length;  i++) {
            limits[i] = 'a';
        }
        if (FAILED(writer->WriteArray(limits))) {
            return {};
        }
    }

    Array<String> formats(length);
    for (Long i = 0;  i < length;  i++) {
        formats[i] = String("a format");
    }
    if (FAILED(writer->WriteArray(formats))) {
        return {};
    }

    HANDLE argsData = 0;
    Long argsSize = 0;
    if (FAILED(writer->GetData(argsData)) ||
            FAILED(writer->GetDataSize(argsSize)) || (argsSize <= 0)) {
        return {};
    }

    return std::vector<Byte>(reinterpret_cast<Byte*>(argsData),
                reinterpret_cast<Byte*>(argsData) + (size_t)argsSize);
}

}  // namespace

/**
 * An array whose bytes say it holds one kind of element where the method was
 * written to take another.
 *
 * How many elements an array holds and what kind they are is said by the bytes
 * that came in, and the method it is given to was written to take one kind: it
 * reads the array as that kind, and as many of them as the bytes said there
 * were. So an array that says it holds Chars where the method takes Doubles is
 * read as eight bytes for every one that was brought, out of a buffer that was
 * asked for by the one.
 *
 * What the request is answered with is beside the point here - what matters is
 * that the method is not asked to read it.
 */
TEST(RPCProto, AnArrayThatSaysItHoldsAnotherKindThanTheMethodTakes)
{
    AutoPtr<IInterface> object = MakeChoiceFormat();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty());

    MethodRef setChoices;
    Boolean found = false;
    for (const MethodRef& method : methods) {
        if (method.name.Equals(String("SetChoices"))) {
            setChoices = method;
            found = true;
            break;
        }
    }
    ASSERT_TRUE(found) << "the object has no method that takes arrays";
    ASSERT_EQ(2, setChoices.inArguments);

    /** What the method takes is what it is given, and the request is answered. */
    {
        std::vector<Byte> args = MakeSetChoicesArguments(4, true);
        ASSERT_FALSE(args.empty());

        AutoPtr<IParcel> answer;
        EXPECT_TRUE(SUCCEEDED(Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, args), answer)))
                  << "a request that carries what the method takes was refused";
    }

    /**
     * And the request that says the row is of Chars is turned away: as Doubles
     * it is 512 bytes read out of the 64 there were.
     */
    for (Long length : { (Long)1, (Long)8, (Long)64, (Long)1024 }) {
        std::vector<Byte> args = MakeSetChoicesArguments(length, false);
        ASSERT_FALSE(args.empty());

        AutoPtr<IParcel> answer;
        ECode ec = Ask(stub, MakeRequest(setChoices.interfaceIndex,
                                        setChoices.methodIndex, args), answer);

        EXPECT_TRUE(FAILED(ec)) << "an array of " << (long long)length
                    << " Char(s) was taken as an array of " << (long long)length
                    << " Double(s): that reads " << (long long)(length * 8)
                    << " bytes out of the " << (long long)length
                    << " that came in";
    }
}

//-------------------------------------------------------------------------

namespace {

/**
 * One array of a given kind of element, written the way whoever asks for the
 * call writes one, with a row of Strings of the same length behind it - the
 * two arguments of the method above, whatever the first of them says it holds.
 */
template<typename T>
Boolean WriteArrays(
    /* [in] */ IParcel* writer,
    /* [in] */ Long length,
    /* [in] */ const T& element)
{
    Array<T> first(length);
    for (Long i = 0;  i < length;  i++) {
        first[i] = element;
    }
    if (FAILED(writer->WriteArray(first))) {
        return false;
    }

    Array<String> second(length);
    for (Long i = 0;  i < length;  i++) {
        second[i] = String("a format");
    }
    return SUCCEEDED(writer->WriteArray(second));
}

/**
 * The bytes of the two arguments, whatever the first of them was written as.
 */
std::vector<Byte> ArgumentsOfAParcel(
    /* [in] */ IParcel* writer)
{
    HANDLE argsData = 0;
    Long argsSize = 0;
    if (FAILED(writer->GetData(argsData)) ||
            FAILED(writer->GetDataSize(argsSize)) || (argsSize <= 0)) {
        return {};
    }
    return std::vector<Byte>(reinterpret_cast<Byte*>(argsData),
                reinterpret_cast<Byte*>(argsData) + (size_t)argsSize);
}

}  // namespace

/**
 * Every kind of array, asked of the one method that takes an array of Doubles,
 * in every length from nothing at all to a row of them: what is believed of an
 * array is what its bytes say, so what is tested here is what a caller can make
 * the object read.
 *
 * The seed is written down because the rounds are drawn from it: a round that
 * finds something is one that can be asked for again.
 */
TEST(RPCProto, EveryKindOfArrayAskedOfAMethodThatTakesOneKind)
{
    AutoPtr<IInterface> object = MakeChoiceFormat();
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<MethodRef> methods = ListMethods(object);
    ASSERT_FALSE(methods.empty());

    MethodRef setChoices;
    Boolean found = false;
    for (const MethodRef& method : methods) {
        if (method.name.Equals(String("SetChoices"))) {
            setChoices = method;
            found = true;
            break;
        }
    }
    ASSERT_TRUE(found) << "the object has no method that takes arrays";

    std::mt19937 random(20260929);

    /** One round for each kind of element an array can say it holds. */
    const Long lengths[] = { 0, 1, 2, 8, 64 };

    for (Long length : lengths) {
        /** Char: one byte to an element, where the method reads eight. */
        {
            AutoPtr<IParcel> writer;
            ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
            ASSERT_TRUE(WriteArrays<Char>(writer, length, 'a'));

            AutoPtr<IParcel> answer;
            ECode ec = Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, ArgumentsOfAParcel(writer)),
                           answer);
            EXPECT_EQ(NOERROR == ec, 0 == length)
                      << "an array of " << (long long)length << " Char(s) was"
                      << " read as the Double(s) the method takes";
        }

        /** Boolean: one byte as well. */
        {
            AutoPtr<IParcel> writer;
            ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
            ASSERT_TRUE(WriteArrays<Boolean>(writer, length, true));

            AutoPtr<IParcel> answer;
            ECode ec = Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, ArgumentsOfAParcel(writer)),
                           answer);
            EXPECT_EQ(NOERROR == ec, 0 == length)
                      << "an array of " << (long long)length << " Boolean(s)"
                      << " was read as the Double(s) the method takes";
        }

        /** Integer: four bytes where the method reads eight. */
        {
            AutoPtr<IParcel> writer;
            ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
            ASSERT_TRUE(WriteArrays<Integer>(writer, length, 7));

            AutoPtr<IParcel> answer;
            ECode ec = Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, ArgumentsOfAParcel(writer)),
                           answer);
            EXPECT_EQ(NOERROR == ec, 0 == length)
                      << "an array of " << (long long)length << " Integer(s)"
                      << " was read as the Double(s) the method takes";
        }

        /** String: an object, which is not eight bytes either. */
        {
            AutoPtr<IParcel> writer;
            ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
            ASSERT_TRUE(WriteArrays<String>(writer, length, String("a string")));

            AutoPtr<IParcel> answer;
            ECode ec = Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, ArgumentsOfAParcel(writer)),
                           answer);
            EXPECT_EQ(NOERROR == ec, 0 == length)
                      << "an array of " << (long long)length << " String(s)"
                      << " was read as the Double(s) the method takes";
        }

        /** Double: what the method takes, and what it is given here. */
        {
            AutoPtr<IParcel> writer;
            ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
            ASSERT_TRUE(WriteArrays<Double>(writer, length, 1.5));

            AutoPtr<IParcel> answer;
            ECode ec = Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, ArgumentsOfAParcel(writer)),
                           answer);
            EXPECT_TRUE(SUCCEEDED(ec)) << "an array of " << (long long)length
                      << " Double(s), which is what the method takes, was"
                      << " refused";
        }

        /**
         * And the same request with bytes of it changed, so that what is left
         * is an array that says one thing and holds another: none of them is
         * read as the Doubles the method takes.
         */
        for (Integer round = 0;  round < 10;  round++) {
            AutoPtr<IParcel> writer;
            ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, writer));
            ASSERT_TRUE(WriteArrays<Char>(writer, length, 'a'));

            std::vector<Byte> args = ArgumentsOfAParcel(writer);
            if (args.empty()) {
                continue;
            }
            for (Integer i = 0; i < 4; i++) {
                args[(size_t)(random() % args.size())] = (Byte)(random() & 0xFF);
            }

            AutoPtr<IParcel> answer;
            (void)Ask(stub, MakeRequest(setChoices.interfaceIndex,
                            setChoices.methodIndex, args), answer);
        }
    }
}
