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

/*
 * What is being asked here is sun/security/jca/GetInstance.java: one working is
 * looked for by the kind it belongs to and by its name, among the suppliers on
 * the roll, and the caller is handed the working together with the supplier it
 * came from. The suppliers here are written by the test, each able to say what
 * it offers and - or not - to make the working it offers.
 *
 * The kind asked for is "CSecureRandom", which is what SecureRandom asks its
 * suppliers for (see SecureRandom.cpp: GetInstance and GetPrngAlgorithm);
 * java's java.security.Provider knows the same kind under the name
 * "SecureRandom", and COMO names the kinds after the classes that make them.
 *
 * Everything the roll holds is made by the test: the roll of a process starts
 * empty, and each case puts its own suppliers on it and takes them off again.
 */

#include "como.core.IInteger.h"
#include "como.security.IProvider.h"
#include "como.security.IProviderService.h"
#include "como.security.ISecureRandom.h"
#include "como.security.ISecureRandomSpi.h"
#include "como.security.cca.IInstance.h"
#include "como.util.CHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IList.h"
#include "como.util.IRandom.h"
#include "como.util.ISet.h"
#include "como/security/SecureRandom.h"
#include "como/security/cca/InstanceFactory.h"
#include "como/security/cca/ProviderList.h"
#include "como/security/cca/Providers.h"
#include <gtest/gtest.h>

using namespace como;
using namespace como::security;
using namespace como::security::cca;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::util::CHashSet;
using como::util::IID_ISet;
using como::util::IList;
using como::util::IRandom;
using como::util::ISet;

/* The kind the source of numbers asks its suppliers for. */
static const char* THE_KIND = "CSecureRandom";

/* What a made working answers with, so that a case can tell it was the one it
 * wants and that the call went all the way through. */
static const Byte THE_MARK = (Byte)0x5A;

/*
 * A working, made by a supplier. It says nothing of its own, only that it is a
 * source of numbers and which mark it writes.
 */
class Spi : public SyncObject, public ISecureRandomSpi
{
public:
    COMO_INTERFACE_DECL();

    ECode EngineGenerateSeed(
        /* [in] */ Integer numBytes,
        /* [out, callee] */ Array<Byte>** seed) override
    {
        *seed = new Array<Byte>(numBytes);
        return NOERROR;
    }

    ECode EngineNextBytes(
        /* [out] */ Array<Byte>& bytes) override
    {
        for (Long i = 0; i < bytes.GetLength(); i++) {
            bytes[i] = THE_MARK;
        }
        return NOERROR;
    }

    ECode EngineSetSeed(
        /* [in] */ const Array<Byte>& seed) override
    {
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(Spi, SyncObject, ISecureRandomSpi);

/*
 * Something a supplier can make that is not the working that was asked for: it
 * answers only with the face a service has. java checks the same thing with
 * GetInstance.checkSuperClass(), which refuses a working that is not one of the
 * class the caller named.
 */
class NotTheWorking : public SyncObject, public IProviderService
{
public:
    COMO_INTERFACE_DECL();

    ECode GetAlgorithm(
        /* [out] */ String& algorithm) override
    {
        algorithm = String("none");
        return NOERROR;
    }

    ECode GetType(
        /* [out] */ String& type) override
    {
        type = String("none");
        return NOERROR;
    }

    ECode NewInstance(
        /* [out] */ AutoPtr<IInterface>& instance) override
    {
        instance = (IInterface*)(IProviderService*)this;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(NotTheWorking, SyncObject, IProviderService);

/*
 * One working a supplier offers: the kind it belongs to, the name it is known
 * by, and whether the supplier can make it at all. A supplier that offers one
 * in name only answers E_UNSUPPORTED_OPERATION_EXCEPTION, the way java's
 * Service.newInstance() throws NoSuchAlgorithmException.
 */
class Service : public SyncObject, public IProviderService
{
public:
    COMO_INTERFACE_DECL();

    Service(
        /* [in] */ const char* type,
        /* [in] */ const char* algorithm,
        /* [in] */ Boolean makesTheWorking)
        : mType(type)
        , mAlgorithm(algorithm)
        , mMakesTheWorking(makesTheWorking)
    {
    }

    ECode GetAlgorithm(
        /* [out] */ String& algorithm) override
    {
        algorithm = mAlgorithm;
        return NOERROR;
    }

    ECode GetType(
        /* [out] */ String& type) override
    {
        type = mType;
        return NOERROR;
    }

    ECode NewInstance(
        /* [out] */ AutoPtr<IInterface>& instance) override
    {
        if (!mMakesTheWorking) {
            return E_UNSUPPORTED_OPERATION_EXCEPTION;
        }
        if (mMakesSomethingElse) {
            AutoPtr<NotTheWorking> other = new NotTheWorking();
            instance = (IInterface*)(IProviderService*)other.Get();
            return NOERROR;
        }
        AutoPtr<Spi> made = new Spi();
        instance = (IInterface*)(ISecureRandomSpi*)made.Get();
        return NOERROR;
    }

    /* Whether what it makes is not the working that was asked for. */
    Boolean mMakesSomethingElse = false;

private:
    String mType;
    String mAlgorithm;
    Boolean mMakesTheWorking;
};

COMO_INTERFACE_IMPL_1(Service, SyncObject, IProviderService);

/* A supplier: a name, and the workings it offers in the order it offers them. */
class Supplier : public SyncObject, public IProvider
{
public:
    COMO_INTERFACE_DECL();

    Supplier(
        /* [in] */ const char* name)
        : mName(name)
    {
    }

    ECode GetName(
        /* [out] */ String& name) override
    {
        name = mName;
        return NOERROR;
    }

    ECode GetServices(
        /* [out] */ AutoPtr<ISet>& services) override
    {
        ECode ec = CHashSet::New(IID_ISet, (IInterface**)&services);
        if (FAILED(ec)) {
            return ec;
        }
        for (size_t i = 0; i < mServices.size(); i++) {
            services->Add((IInterface*)(IProviderService*)mServices[i].Get());
        }
        return NOERROR;
    }

    void Offer(
        /* [in] */ Service* service)
    {
        mServices.push_back(AutoPtr<Service>(service));
    }

private:
    String mName;
    std::vector<AutoPtr<Service>> mServices;
};

COMO_INTERFACE_IMPL_1(Supplier, SyncObject, IProvider);

class InstanceFactoryTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        /* A roll of its own for every case: nothing that was put on the roll by
         * a case that ran before is in the way. */
        AutoPtr<ProviderList> fresh = new ProviderList();
        Providers::SetProviderList(fresh.Get());
    }

    void TearDown() override
    {
        AutoPtr<ProviderList> fresh = new ProviderList();
        Providers::SetProviderList(fresh.Get());
    }

    /* A supplier put on the roll, named by the caller. */
    AutoPtr<Supplier> PutOnTheRoll(
        /* [in] */ const char* name)
    {
        AutoPtr<Supplier> supplier = new Supplier(name);
        Boolean added = false;
        Providers::AddProvider((IProvider*)supplier.Get(), added);
        return supplier;
    }

    ECode Look(
        /* [in] */ const char* type,
        /* [in] */ const InterfaceID& iid,
        /* [in] */ const char* algorithm,
        /* [out] */ AutoPtr<IInstance>& instance)
    {
        return InstanceFactory::GetInstance(String(type), iid, String(algorithm),
                                            &instance);
    }

    /* The name of the supplier a made working came from, or an empty text. */
    String SupplierOf(
        /* [in] */ IInstance* instance)
    {
        if (nullptr == instance) {
            return String();
        }
        AutoPtr<IProvider> supplier;
        if (FAILED(instance->GetProvider(supplier)) || (nullptr == supplier)) {
            return String();
        }
        String name;
        supplier->GetName(name);
        return name;
    }

    std::vector<String> NamesOnTheRoll()
    {
        std::vector<String> names;
        AutoPtr<IProviderList> roll = Providers::GetProviderList();
        AutoPtr<IList> suppliers;
        roll->Providers(suppliers);
        Integer size = 0;
        suppliers->GetSize(size);
        for (Integer i = 0; i < size; i++) {
            AutoPtr<IInterface> object;
            suppliers->Get(i, object);
            AutoPtr<IProvider> supplier = IProvider::Probe(object);
            String name;
            if (nullptr != supplier) {
                supplier->GetName(name);
            }
            names.push_back(name);
        }
        return names;
    }
};

TEST_F(InstanceFactoryTest, AnEmptyRollOffersNothing)
{
    AutoPtr<IInstance> instance;

    ECode ec = Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_EQ(nullptr, instance);
}

TEST_F(InstanceFactoryTest, ASupplierThatOffersAWorkingInNameOnlyIsPassedOver)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("in name only");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", false));
    AutoPtr<IInstance> instance;

    ECode ec = Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_EQ(nullptr, instance);
}

TEST_F(InstanceFactoryTest, TheSupplierRegisteredFirstIsTheOneAskedFirst)
{
    AutoPtr<Supplier> first = PutOnTheRoll("first");
    first->Offer(new Service(THE_KIND, "SHA1PRNG", false));
    AutoPtr<Supplier> second = PutOnTheRoll("second");
    second->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<Supplier> third = PutOnTheRoll("third");
    third->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ECode ec = Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance);

    ASSERT_EQ(NOERROR, ec);
    /* The first one cannot make one, so the second is asked; the third was
     * registered later and is not asked at all. */
    EXPECT_TRUE(SupplierOf(instance).Equals(String("second")));
}

TEST_F(InstanceFactoryTest, WhatWasMadeSaysWhichSupplierOffersIt)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ASSERT_EQ(NOERROR, Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance));
    AutoPtr<IInterface> impl;
    instance->GetImpl(impl);

    EXPECT_FALSE(impl == nullptr);
    EXPECT_NE(nullptr, ISecureRandomSpi::Probe(impl));
    EXPECT_TRUE(SupplierOf(instance).Equals(String("mine")));
}

TEST_F(InstanceFactoryTest, EveryCallerIsHandedAWorkingOfItsOwn)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> one, another;

    ASSERT_EQ(NOERROR, Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", one));
    ASSERT_EQ(NOERROR, Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", another));
    AutoPtr<IInterface> first, second;
    one->GetImpl(first);
    another->GetImpl(second);

    /* A source of numbers keeps a state of its own, so two callers cannot be
     * handed one object: java's Service.newInstance() makes one every time. */
    EXPECT_NE(first.Get(), second.Get());
}

TEST_F(InstanceFactoryTest, TheNameOfTheWorkingIsMatchedWithoutRegardToCase)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ECode ec = Look(THE_KIND, IID_ISecureRandomSpi, "sha1prng", instance);

    ASSERT_EQ(NOERROR, ec);
    EXPECT_TRUE(SupplierOf(instance).Equals(String("mine")));
}

TEST_F(InstanceFactoryTest, TheKindOfWorkingIsMatchedAsItStands)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ECode ec = Look("csecurerandom", IID_ISecureRandomSpi, "SHA1PRNG", instance);

    /* java keeps the kinds as they are named and only the name of a working
     * without regard to case. */
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
}

TEST_F(InstanceFactoryTest, ASupplierNamedIsTheOneAsked)
{
    AutoPtr<Supplier> first = PutOnTheRoll("first");
    first->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<Supplier> second = PutOnTheRoll("second");
    second->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ECode ec = InstanceFactory::GetInstance(String(THE_KIND), IID_ISecureRandomSpi,
            String("SHA1PRNG"), String("second"), &instance);

    ASSERT_EQ(NOERROR, ec);
    EXPECT_TRUE(SupplierOf(instance).Equals(String("second")));
}

TEST_F(InstanceFactoryTest, ASupplierNamedThatOffersNothingIsNotAskedAgain)
{
    AutoPtr<Supplier> first = PutOnTheRoll("first");
    first->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<Supplier> second = PutOnTheRoll("second");
    second->Offer(new Service(THE_KIND, "SHA1PRNG", false));
    AutoPtr<IInstance> instance;

    /* The one named cannot make one, and the roll is not asked in its place. */
    ECode ec = InstanceFactory::GetInstance(String(THE_KIND), IID_ISecureRandomSpi,
            String("SHA1PRNG"), String("second"), &instance);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_EQ(nullptr, instance);
}

TEST_F(InstanceFactoryTest, ANameNoSupplierAnswersAndANameOfNothing)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ECode ec = InstanceFactory::GetInstance(String(THE_KIND), IID_ISecureRandomSpi,
            String("SHA1PRNG"), String("no such supplier"), &instance);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);

    ec = InstanceFactory::GetInstance(String(THE_KIND), IID_ISecureRandomSpi,
            String("SHA1PRNG"), String(""), &instance);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
}

TEST_F(InstanceFactoryTest, ASupplierHandedInIsTheOneAsked)
{
    AutoPtr<Supplier> first = PutOnTheRoll("first");
    first->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<Supplier> second = PutOnTheRoll("second");
    second->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<IInstance> instance;

    ECode ec = InstanceFactory::GetInstance(String(THE_KIND), IID_ISecureRandomSpi,
            String("SHA1PRNG"), (IProvider*)second.Get(), &instance);
    ASSERT_EQ(NOERROR, ec);
    EXPECT_TRUE(SupplierOf(instance).Equals(String("second")));

    ec = InstanceFactory::GetInstance(String(THE_KIND), IID_ISecureRandomSpi,
            String("SHA1PRNG"), (IProvider*)nullptr, &instance);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
}

TEST_F(InstanceFactoryTest, AWorkingThatDoesNotServeTheInterfaceAskedForIsPassedOver)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    Service* wrong = new Service(THE_KIND, "SHA1PRNG", true);
    wrong->mMakesSomethingElse = true;
    supplier->Offer(wrong);
    AutoPtr<IInstance> instance;

    ECode ec = Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_EQ(nullptr, instance);
}

TEST_F(InstanceFactoryTest, AskingForNoInterfaceTakesWhatTheSupplierMakes)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    Service* wrong = new Service(THE_KIND, "SHA1PRNG", true);
    wrong->mMakesSomethingElse = true;
    supplier->Offer(wrong);
    AutoPtr<IInstance> instance;

    /* IID_IInterface is java's null class: a caller that names no class is
     * handed whatever the supplier makes. */
    ECode ec = Look(THE_KIND, IID_IInterface, "SHA1PRNG", instance);

    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(instance == nullptr);
}

TEST_F(InstanceFactoryTest, TheRollKeepsTheOrderTheSuppliersWereRegisteredIn)
{
    PutOnTheRoll("first");
    PutOnTheRoll("second");
    PutOnTheRoll("third");

    std::vector<String> names = NamesOnTheRoll();

    ASSERT_EQ(3u, names.size());
    EXPECT_TRUE(names[0].Equals(String("first")));
    EXPECT_TRUE(names[1].Equals(String("second")));
    EXPECT_TRUE(names[2].Equals(String("third")));
}

TEST_F(InstanceFactoryTest, ASupplierOfANameAlreadyOnTheRollIsNotPutOnTwice)
{
    PutOnTheRoll("mine");
    AutoPtr<Supplier> another = new Supplier("mine");
    Boolean added = true;

    ECode ec = Providers::AddProvider((IProvider*)another.Get(), added);

    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(added);
    EXPECT_EQ(1u, NamesOnTheRoll().size());
}

TEST_F(InstanceFactoryTest, ASupplierMayBePutInAtAPlace)
{
    PutOnTheRoll("first");
    PutOnTheRoll("third");
    AutoPtr<Supplier> second = new Supplier("second");
    Boolean added = false;

    Providers::InsertProviderAt((IProvider*)second.Get(), 1, added);

    std::vector<String> names = NamesOnTheRoll();
    ASSERT_TRUE(added);
    ASSERT_EQ(3u, names.size());
    EXPECT_TRUE(names[0].Equals(String("first")));
    EXPECT_TRUE(names[1].Equals(String("second")));
    EXPECT_TRUE(names[2].Equals(String("third")));
}

TEST_F(InstanceFactoryTest, TakingASupplierOffTheRollHandsTheWorkingToTheNextOne)
{
    AutoPtr<Supplier> first = PutOnTheRoll("first");
    first->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<Supplier> second = PutOnTheRoll("second");
    second->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    Boolean removed = false;

    ECode ec = Providers::RemoveProvider(String("first"), removed);
    AutoPtr<IInstance> instance;
    ECode looked = Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance);

    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(removed);
    ASSERT_EQ(NOERROR, looked);
    EXPECT_TRUE(SupplierOf(instance).Equals(String("second")));
}

TEST_F(InstanceFactoryTest, ANameOfNothingIsNotASupplierToTakeOffTheRoll)
{
    PutOnTheRoll("mine");
    Boolean removed = true;

    ECode ec = Providers::RemoveProvider(String(), removed);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_FALSE(removed);
    EXPECT_EQ(1u, NamesOnTheRoll().size());
}

TEST_F(InstanceFactoryTest, ANameThatIsNotOnTheRollIsNothingToTakeOff)
{
    PutOnTheRoll("mine");
    Boolean removed = true;

    ECode ec = Providers::RemoveProvider(String("another"), removed);

    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(removed);
}

TEST_F(InstanceFactoryTest, ARollOfItsOwnMayBePutInForce)
{
    AutoPtr<Supplier> supplier = PutOnTheRoll("mine");
    supplier->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<ProviderList> empty = new ProviderList();
    AutoPtr<IInstance> instance;

    Providers::SetProviderList(empty.Get());
    ECode ec = Look(THE_KIND, IID_ISecureRandomSpi, "SHA1PRNG", instance);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_EQ(0u, NamesOnTheRoll().size());
}

TEST_F(InstanceFactoryTest, ASourceOfNumbersIsMadeFromTheWorkingASupplierOffers)
{
    PutOnTheRoll("mine")
        ->Offer(new Service(THE_KIND, "SHA1PRNG", true));
    AutoPtr<ISecureRandom> random;

    /* The whole way round: the class asks the suppliers, is handed the working
     * together with its supplier, and wraps the two into a source of numbers -
     * java's SecureRandom.getInstance(String). */
    ECode ec = SecureRandom::GetInstance(String("SHA1PRNG"), random);
    ASSERT_EQ(NOERROR, ec);
    ASSERT_FALSE(random == nullptr);

    String algorithm;
    random->GetAlgorithm(algorithm);
    EXPECT_TRUE(algorithm.Equals(String("SHA1PRNG")));

    AutoPtr<IProvider> supplier;
    random->GetProvider(supplier);
    ASSERT_FALSE(supplier == nullptr);
    String name;
    supplier->GetName(name);
    EXPECT_TRUE(name.Equals(String("mine")));

    /* And the numbers come from the working the supplier made. */
    AutoPtr<IRandom> source = IRandom::Probe(random);
    ASSERT_FALSE(source == nullptr);
    Array<Byte> bytes(4);
    ASSERT_EQ(NOERROR, source->NextBytes(bytes));
    for (Long i = 0; i < bytes.GetLength(); i++) {
        EXPECT_EQ(THE_MARK, bytes[i]);
    }
}

TEST_F(InstanceFactoryTest, ASourceOfNumbersWithoutASupplierIsNotMade)
{
    AutoPtr<ISecureRandom> random;

    ECode ec = SecureRandom::GetInstance(String("SHA1PRNG"), random);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ec);
    EXPECT_EQ(nullptr, random);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
