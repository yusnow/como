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

#include "component/comocomp.h"
#include "component/CBootClassLoader.h"
#include "metadata/Component.h"
#include "metadata/MetadataSerializer.h"
#include "util/comolog.h"
#include "reflection/comoreflapi.h"
#include "reflection/CMetaComponent.h"
#include "reflection/reflection.h"
#include <dlfcn.h>
#include <cerrno>

namespace como {

const char* NAMESPACE_GLOBAL = "__global__";

/**
 * Load component by the file name, if the file name does not have path
 * information, the component is loaded according to the collection of load
 * paths specified by environment variable LIB_PATH
 */
ECode CoGetComponentMetadataWithPath(
    /* [in] */ const String& path,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc)
{
    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    return loader->LoadComponent(path, mc);
}

ECode CoGetComponentMetadata(
    /* [in] */ const ComponentID& cid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc)
{
    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    return loader->LoadComponent(cid, mc);
}

ECode CoGetComponentMetadataFromFile(
    /* [in] */ HANDLE fd,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc)
{
    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    mc = nullptr;

    void* handle = reinterpret_cast<void*>(fd);
    if (nullptr == handle) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    GetClassObjectPtr getFunc = (GetClassObjectPtr)dlsym(handle, "soGetClassObject");
    if (nullptr == getFunc) {
        Logger::E("COMORT", "Dlsym \"soGetClassObject\" function from "
                "component failed. The reason is %s.", dlerror());
        return E_COMPONENT_IO_EXCEPTION;
    }

    GetAllClassObjectsPtr getAllFunc = (GetAllClassObjectsPtr)dlsym(handle,
                                                        "soGetAllClassObjects");
    if (nullptr == getAllFunc) {
        Logger::E("COMORT", "Dlsym \"soGetAllClassObjects\" function from "
                "component failed. The reason is %s.", dlerror());
        return E_COMPONENT_IO_EXCEPTION;
    }

    CanUnloadPtr canFunc = (CanUnloadPtr)dlsym(handle, "soCanUnload");
    if (nullptr == canFunc) {
        Logger::E("COMORT", "Dlsym \"soCanUnload\" function from "
                "component failed. The reason is %s.", dlerror());
        return E_COMPONENT_IO_EXCEPTION;
    }

    void* metadataSym = dlsym(handle, "soMetadataHandle");
    if (nullptr == metadataSym) {
        Logger::E("COMORT", "Dlsym \"soMetadataHandle\" variable from "
                "component failed. The reason is %s.", dlerror());
        return E_COMPONENT_IO_EXCEPTION;
    }
    MetadataWrapper* metadata = *(MetadataWrapper**)metadataSym;
    if (nullptr == metadata) {
        Logger::E("COMORT", "Dlsym \"soMetadataHandle\" variable from "
                "component failed. The reason is %s.", dlerror());
        return E_COMPONENT_IO_EXCEPTION;
    }

    ComoComponent* component = (ComoComponent*)malloc(sizeof(ComoComponent));
    if (nullptr == component) {
        Logger::E("COMORT", "Malloc ComoComponent failed.");
        return E_OUT_OF_MEMORY_ERROR;
    }
    component->mSoHandle = handle;
    component->mSoGetClassObject = getFunc;
    component->mSoGetAllClassObjects = getAllFunc;
    component->mSoCanUnload = canFunc;
    component->mMetadataWrapper = metadata;

    MetaComponent* mmc = reinterpret_cast<MetaComponent*>(
                                        component->mMetadataWrapper->mMetadata);

    if (mmc->mMagic != COMO_MAGIC) {
        Logger::E("COMORT", "Metadata info is bad.");
        free(component);
        return E_COMPONENT_IO_EXCEPTION;
    }

    /**
     * An external MetaType is followed by the name of the module the type lives
     * in, and the metadata does not always have room for the name of the last
     * one: the MetaType can be the thing that ends the block. Allocate one
     * pointer more than the metadata is long and zero it, so a name that is not
     * there reads as absent, and nobody has to read past the block to find out.
     */
    void* data = malloc(mmc->mSize + sizeof(char*));
    if (nullptr == data) {
        Logger::E("COMORT", "Malloc %lu size metadata failed.", mmc->mSize);
        free(component);
        return E_OUT_OF_MEMORY_ERROR;
    }
    memcpy(data, mmc, mmc->mSize);
    memset(reinterpret_cast<char*>(data) + mmc->mSize, 0, sizeof(char*));

    MetadataSerializer serializer;
    serializer.Deserialize(reinterpret_cast<uintptr_t>(data));
    if (! serializer.IsValid()) {
        // What the metadata says about itself does not agree with how long it
        // is: offsets in it run past the end, and following them would read
        // past the block. It is not metadata that can be read.
        Logger::E("COMORT", "Metadata does not agree with its own size.");
        free(component);
        free(data);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mc = new CMetaComponent(loader, component, (MetaComponent*)data);
    if ((nullptr == mc) || (nullptr == CMetaComponent::From(mc)->mIInterface)) {
        free(component);
        free(data);
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode CoGetComponentMetadataFromBytes(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc)
{
    mc = nullptr;

    if (bytes.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ComoComponent* component = (ComoComponent*)malloc(
            sizeof(ComoComponent) + sizeof(MetadataWrapper) + bytes.GetLength());
    if (nullptr == component) {
        Logger::E("COMORT", "Malloc ComoComponent failed.");
        return E_OUT_OF_MEMORY_ERROR;
    }

    component->mSoHandle = nullptr;
    component->mSoGetClassObject = nullptr;
    component->mSoGetAllClassObjects = nullptr;
    component->mSoCanUnload = nullptr;
    component->mMetadataWrapper = reinterpret_cast<MetadataWrapper*>(component + 1);
    component->mMetadataWrapper->mSize = bytes.GetLength();
    memcpy(&(component->mMetadataWrapper->mMetadata), bytes.GetPayload(),
                                                             bytes.GetLength());

    MetaComponent* mmc = reinterpret_cast<MetaComponent*>(
                                        component->mMetadataWrapper->mMetadata);

    if (bytes.GetLength() < sizeof(MetaComponent)) {
        Logger::E("COMORT", "Metadata payload is too small.");
        free(component);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (mmc->mMagic != COMO_MAGIC) {
        Logger::E("COMORT", "Metadata info is bad.");
        free(component);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if ((mmc->mSize < sizeof(MetaComponent)) || (mmc->mSize > bytes.GetLength())) {
        Logger::E("COMORT", "Metadata size %lu is invalid.", mmc->mSize);
        free(component);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * An external MetaType is followed by the name of the module the type lives
     * in, and the metadata does not always have room for the name of the last
     * one: the MetaType can be the thing that ends the block. Allocate one
     * pointer more than the metadata is long and zero it, so a name that is not
     * there reads as absent, and nobody has to read past the block to find out.
     */
    void* data = malloc(mmc->mSize + sizeof(char*));
    if (nullptr == data) {
        Logger::E("COMORT", "Malloc %lu size metadata failed.", mmc->mSize);
        free(component);
        return E_OUT_OF_MEMORY_ERROR;
    }
    memcpy(data, mmc, mmc->mSize);
    memset(reinterpret_cast<char*>(data) + mmc->mSize, 0, sizeof(char*));

    MetadataSerializer serializer;
    serializer.Deserialize(reinterpret_cast<uintptr_t>(data));
    if (! serializer.IsValid()) {
        // What the metadata says about itself does not agree with how long it
        // is: offsets in it run past the end, and following them would read
        // past the block. It is not metadata that can be read.
        Logger::E("COMORT", "Metadata does not agree with its own size.");
        free(component);
        free(data);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mc = new CMetaComponent(loader, component, (MetaComponent*)data);
    if ((nullptr == mc) || (nullptr == CMetaComponent::From(mc)->mIInterface)) {
        Logger::E("COMORT", "new CMetaComponent failed.");
        free(component);
        free(data);
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode CoGetCoclassMetadata(
    /* [in] */ const CoclassID& cid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaCoclass>& mc)
{
    /**
     * The metadata of a coclass lives in the metadata of its component, so a
     * CoclassID that names no component (CoclassID::Null) names no metadata
     * either. Saying so is better than reading through the component that is
     * not there, which is what this used to do.
     */
    if (nullptr == cid.mCid) {
        mc = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nullptr == loader) {
        loader = CBootClassLoader::GetSystemClassLoader();
    }

    AutoPtr<IMetaComponent> component;
    ECode ec = loader->LoadComponent(*cid.mCid, component);
    if (FAILED(ec)) {
        mc = nullptr;
        return ec;
    }
    return component->GetCoclass(cid, mc);
}

} // namespace como
