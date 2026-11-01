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

#include "como/core/SyncObject.h"
#include "como/util/ServiceLoader.h"
#include "como.core.IIterable.h"
#include "como.util.IIterator.h"
#include <mutex>
#include <vector>

using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::SyncObject;
using como::util::IID_IServiceLoader;
using como::core::IID_IIterable;
using como::core::IIterable;
using como::util::IIterator;
using como::util::IServiceLoader;

namespace como {
namespace util {

/** One implementation offered for one service. */
struct AnOffering
{
    InterfaceID mService;
    AutoPtr<IInterface> mImplementation;
};

/**
 * What has been offered, in the order it was offered. The list itself is
 * never given back: it outlives every user of the tree, so that nothing is
 * released while the loaders that read it are being taken apart.
 */
static std::vector<AnOffering>* TheOfferings()
{
    static std::vector<AnOffering>* sOfferings = new std::vector<AnOffering>();
    return sOfferings;
}

static std::mutex& TheOfferingsLock()
{
    static std::mutex sLock;
    return sLock;
}

/** An iterator over the implementations found when the loader was asked. */
class OfferingsIterator
    : public LightRefBase
    , public IIterator
{
public:
    OfferingsIterator(
        /* [in] */ std::vector<AutoPtr<IInterface>> offerings)
        : mOfferings(std::move(offerings))
        , mAt(0)
    {}

    Integer AddRef(
        /* [in] */ HANDLE id) override
    {
        return LightRefBase::AddRef(id);
    }

    Integer Release(
        /* [in] */ HANDLE id) override
    {
        return LightRefBase::Release(id);
    }

    IInterface* Probe(
        /* [in] */ const InterfaceID& iid) override
    {
        if (iid == IID_IInterface) {
            return (IInterface*)(IIterator*)this;
        }
        else if (iid == IID_IIterator) {
            return (IIterator*)this;
        }
        return nullptr;
    }

    ECode GetInterfaceID(
        /* [in] */ IInterface* object,
        /* [out] */ InterfaceID& iid) override
    {
        if (object == (IInterface*)(IIterator*)this) {
            iid = IID_IIterator;
            return NOERROR;
        }
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode HasNext(
        /* [out] */ Boolean& hasNext) override
    {
        hasNext = mAt < (Integer)mOfferings.size();
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& item) override
    {
        if (mAt >= (Integer)mOfferings.size()) {
            item = nullptr;
            return E_NO_SUCH_ELEMENT_EXCEPTION;
        }
        item = mOfferings[mAt++];
        return NOERROR;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

private:
    std::vector<AutoPtr<IInterface>> mOfferings;
    Integer mAt;
};

/** The loader a caller enumerates with. */
class ServiceLoaderImpl
    : public SyncObject
    , public IServiceLoader
    , public IIterable
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const InterfaceID& iface)
    {
        mService = iface;
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        std::vector<AutoPtr<IInterface>> found;
        {
            std::lock_guard<std::mutex> guard(TheOfferingsLock());
            for (const AnOffering& one : *TheOfferings()) {
                if (one.mService == mService || nullptr != one.mImplementation->Probe(mService)) {
                    found.push_back(one.mImplementation);
                }
            }
        }
        it = new OfferingsIterator(std::move(found));
        return NOERROR;
    }

    ECode Reload() override
    {
        // Nothing is held between calls: every question walks what is
        // offered at that moment, which is what java's reload leads to as
        // well, without the caching java keeps.
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        // java answers the name of the service interface; an InterfaceID of
        // this tree carries no name, so what is answered is what there is.
        str = "ServiceLoader";
        return NOERROR;
    }

private:
    InterfaceID mService;
};

COMO_INTERFACE_IMPL_2(ServiceLoaderImpl, SyncObject, IServiceLoader, IIterable);

AutoPtr<IServiceLoader> ServiceLoader::Load(
    /* [in] */ const InterfaceID& iface)
{
    AutoPtr<ServiceLoaderImpl> loader = new ServiceLoaderImpl();
    loader->Constructor(iface);
    return loader;
}

ECode ServiceLoader::AddService(
    /* [in] */ const InterfaceID& iface,
    /* [in] */ IInterface* impl)
{
    if (nullptr == impl) {
        return E_NULL_POINTER_EXCEPTION;
    }
    std::lock_guard<std::mutex> guard(TheOfferingsLock());
    for (const AnOffering& one : *TheOfferings()) {
        if (one.mService == iface && one.mImplementation.Get() == impl) {
            return NOERROR;
        }
    }
    AnOffering one;
    one.mService = iface;
    one.mImplementation = impl;
    TheOfferings()->push_back(one);
    return NOERROR;
}

ECode ServiceLoader::RemoveService(
    /* [in] */ const InterfaceID& iface,
    /* [in] */ IInterface* impl)
{
    std::lock_guard<std::mutex> guard(TheOfferingsLock());
    std::vector<AnOffering>& offerings = *TheOfferings();
    for (auto it = offerings.begin(); it != offerings.end(); ++it) {
        if (it->mService == iface && it->mImplementation.Get() == impl) {
            offerings.erase(it);
            return NOERROR;
        }
    }
    return NOERROR;
}

}  // namespace util
}  // namespace como
