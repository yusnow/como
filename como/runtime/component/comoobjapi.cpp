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

#include "comocomp.h"
#include "comoobjapi.h"
#include "CBootClassLoader.h"
#include "reflection/CMetaComponent.h"
#include "util/comosp.h"

namespace como {

/**
 * COMO runtime ID, which uniquely identifies the COMO runtime. This ID is used
 * to distinguish the COMO running instances when there are multiple COMO running
 * instances, especially those running on the same operating system.
 */
Short g_iRuntimeID = 0;

ECode CoCreateObjectInstance(
    /* [in] */ const CoclassID& cid,
    /* [in] */ const InterfaceID& iid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    AutoPtr<IClassObject> factory;
    ECode ec = CoAcquireClassFactory(cid, loader, factory);
    if (FAILED(ec)) {
        *object = nullptr;
        return ec;
    }

    return factory->CreateObject(iid, object);
}

ECode CoAcquireClassFactory(
    /* [in] */ const CoclassID& cid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IClassObject>& object)
{
    /**
     * A CoclassID says which component the coclass lives in as well as which
     * coclass it is, and the one that says neither (CoclassID::Null) carries
     * no component at all: asking for it here used to dereference nothing and
     * take the process with it. What there is to load is what a coclass that
     * is not in any component has, which is nothing.
     */
    if (nullptr == cid.mCid) {
        object = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    AutoPtr<IMetaComponent> component;
    ECode ec = loader->LoadComponent(*cid.mCid, component);
    if (FAILED(ec)) {
        object = nullptr;
        return ec;
    }

    CMetaComponent* mcObj = static_cast<CMetaComponent*>(component.Get());
    ec = mcObj->GetClassObject(cid, object);
    if (SUCCEEDED(ec)) {
        /**
         * What a component is asked for here is a class object of one of its
         * coclasses, and a generated soGetClassObject() answers NOERROR with
         * nothing in hand when it has no such coclass (see the end of any
         * RPCTestUnitPub.cpp): "carried out" and "there was nothing to hand
         * over" are one and the same answer there, and whoever asks cannot tell
         * them apart by the code alone.
         *
         * Asking nothing to carry metadata is what happened next, and the
         * process went with it - a caller that asked for a coclass this
         * component does not have was answered with a crash instead of with
         * the truth. The coclass is named in the log, because which one it is
         * is the whole question: a component that does not have it is a
         * different thing from a component that could not be read.
         */
        if (nullptr == object) {
            Logger::E("CoAcquireClassFactory",
                      "The component of \"%s\" has no class object for the"
                      " coclass %04X-%04X",
                      (nullptr == cid.mCid) ? "(nothing)" : cid.mCid->mUri,
                      (unsigned)cid.mUuid.mData1, (unsigned)cid.mUuid.mData2);
            return E_CLASS_NOT_FOUND_EXCEPTION;
        }
        object->AttachMetadata(component);
    }
    return ec;
}

ECode CoGetBootClassLoader(
    /* [out] */ AutoPtr<IClassLoader>& loader)
{
    loader = CBootClassLoader::GetInstance();
    return NOERROR;
}

ECode CoSetSystemClassLoader(
    /* [out] */ IClassLoader* loader)
{
    if (loader != nullptr) {
        CBootClassLoader::SetSystemClassLoader(loader);
    }
    return NOERROR;
}

/**
 * Find coclass in the components already cached by LoadComponent().
 *
 * The lookup is by the name the component knows the coclass by, and not by a
 * uuid made out of it: CityHash128 of the name is the uuid of a coclass the
 * .cdl gave no uuid of its own, so a coclass that carries one was never found
 * this way - every CoClassForName on it answered "no such coclass", however
 * plainly the name was in the component.
 */
ECode CoClassForName(
    /* [in] */ String& namespaceAndName,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaCoclass>& mc)
{
    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    return loader->LoadCoclass(namespaceAndName, mc);
}

ECode CoSetRuntimeID(Short iRuntimeID)
{
    g_iRuntimeID = iRuntimeID;
    return NOERROR;
}

ECode CoGetRuntimeID(Short* iRuntimeID)
{
    if (nullptr == iRuntimeID) {
        return E_POINTER_NULL_EXCEPTION;
    }

    *iRuntimeID = g_iRuntimeID;
    return NOERROR;
}

} // namespace como
