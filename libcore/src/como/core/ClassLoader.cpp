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

#include "como/core/ClassLoader.h"
#include "como/core/CoreUtils.h"
#include "como/core/System.h"
#include "como/io/CFileInputStream.h"
#include "como/util/CHashMap.h"
#include "comort/system/CPathClassLoader.h"
#include <comoapi.h>
#include <unistd.h>

using como::io::CFileInputStream;
using como::io::IID_IInputStream;
using como::util::CHashMap;
using como::util::IID_IHashMap;
using comort::system::CPathClassLoader;

namespace como {
namespace core {

namespace {

/** Whether a file stands at the path given. */
Boolean StandsAt(
    /* [in] */ const String& path)
{
    return 0 == ::access(path.string(), F_OK);
}

/** The directories a resource of the system is looked for in, the most
 * particular one first: the resources of the library where an installation
 * lays them out, the data of the machine, and last the directory the process
 * was started in, so that a name that stands for a file right there is
 * answered as well.
 */
Array<String> DirectoriesOfSystemResources()
{
    Array<String> directories(3);
    String root;
    System::GetEnv(String("COMO_ROOT"), &root);
    if (!root.IsNull() && !root.IsEmpty()) {
        directories[0] = root + String("/libcore/resources/");
    }
    String data;
    System::GetEnv(String("DATA_PATH"), &data);
    if (!data.IsNull() && !data.IsEmpty()) {
        directories[1] = data + String("/");
    }
    directories[2] = String("");
    return directories;
}

}  // namespace

COMO_INTERFACE_IMPL_1(ClassLoader, SyncObject, IClassLoader);

ECode ClassLoader::Constructor(
    /* [in] */ IClassLoader* parent)
{
    mLoadedCoclasses = nullptr;
    mLoadedInterfaces = nullptr;

    mParent = parent;
    ECode ec = CHashMap::New(IID_IHashMap, (IInterface**)&mLoadedCoclasses);
    if (FAILED(ec)) {
        return ec;
    }
    ec = CHashMap::New(IID_IHashMap, (IInterface**)&mLoadedInterfaces);
    if (FAILED(ec)) {
        // The loader is left with neither map rather than with one: a
        // half built loader answers a null map to whoever asks it for
        // the interfaces it has loaded, and that is a question no one
        // thinks to ask twice.
        mLoadedCoclasses = nullptr;
        return ec;
    }
    return NOERROR;
}

ECode ClassLoader::LoadCoclass(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaCoclass>& klass)
{
    klass = FindLoadedCoclass(fullName);
    if (nullptr == klass) {
        if (nullptr != mParent) {
            mParent->LoadCoclass(fullName, klass);
        }
        if (nullptr == klass) {
            FAIL_RETURN(FindCoclass(fullName, klass));
        }
        mLoadedCoclasses->Put(CoreUtils::Box(fullName), klass);
    }
    return NOERROR;
}

ECode ClassLoader::LoadCoclass(
    /* [in] */ const CoclassID& cid,
    /* [out] */ AutoPtr<IMetaCoclass>& klass)
{
    // A coclass is asked for by its id where the caller already has an object
    // and wants its class: making the proxy of a remote object asks that, and
    // what it does with "this loader does not have it" is to fetch the
    // metadata from the other side. Answering NOERROR without a coclass sent
    // it on to use one that was never found, which is how a run that had made
    // its first call fell over.
    if (nullptr != mParent) {
        return mParent->LoadCoclass(cid, klass);
    }

    klass = nullptr;
    return E_CLASS_NOT_FOUND_EXCEPTION;
}

AutoPtr<IClassLoader> ClassLoader::CreateSystemClassLoader()
{
    String classPath;
    System::GetProperty("como.class.path", "", classPath);

    AutoPtr<IClassLoader> bcl, cl;
    CoGetBootClassLoader(bcl);
    if (FAILED(CPathClassLoader::New(classPath, bcl, IID_IClassLoader, (IInterface**)&cl))) {
        return nullptr;
    }

    CHECK(nullptr != cl);
    return cl;
}

ECode ClassLoader::FindCoclass(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaCoclass>& klass)
{
    return E_CLASS_NOT_FOUND_EXCEPTION;
}

AutoPtr<IMetaCoclass> ClassLoader::FindLoadedCoclass(
    /* [in] */ const String& fullName)
{
    AutoPtr<IInterface> value;
    mLoadedCoclasses->Get(CoreUtils::Box(fullName), value);
    return IMetaCoclass::Probe(value);
}

ECode ClassLoader::GetParent(
    /* [out] */ AutoPtr<IClassLoader>& parent)
{
    parent = mParent;
    return NOERROR;
}

ECode ClassLoader::LoadInterface(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    intf = FindLoadedInterface(fullName);
    if (nullptr == intf) {
        if (nullptr != mParent) {
            mParent->LoadInterface(fullName, intf);
        }
        if (nullptr == intf) {
            FAIL_RETURN(FindInterface(fullName, intf));
            mLoadedInterfaces->Put(CoreUtils::Box(fullName), intf);
        }
    }
    return NOERROR;
}

ECode ClassLoader::FindInterface(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    return E_INTERFACE_NOT_FOUND_EXCEPTION;
}

AutoPtr<IMetaInterface> ClassLoader::FindLoadedInterface(
    /* [in] */ const String& fullName)
{
    AutoPtr<IInterface> value;
    mLoadedInterfaces->Get(CoreUtils::Box(fullName), value);
    return IMetaInterface::Probe(value);
}

ECode ClassLoader::LoadComponent(
    /* [in] */ const String& path,
    /* [out] */ AutoPtr<IMetaComponent>& component)
{
    if (nullptr != mParent) {
        return mParent->LoadComponent(path, component);
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ClassLoader::LoadComponent(
    /* [in] */ const ComponentID& compId,
    /* [out] */ AutoPtr<IMetaComponent>& component)
{
    if (nullptr != mParent) {
        return mParent->LoadComponent(compId, component);
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ClassLoader::UnloadComponent(
    /* [in] */ const ComponentID& compId)
{
    if (nullptr != mParent) {
        return mParent->UnloadComponent(compId);
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ClassLoader::LoadMetadata(
    /* [in] */ const Array<Byte>& metadata,
    /* [out] */ AutoPtr<IMetaComponent>& component)
{
    // The bytes are the metadata of a component that a peer sent over, and
    // turning them into a component is the boot class loader's work: whoever
    // asks for this asks the component it gets back for a coclass at once, so
    // answering success with nothing in it was answering with a crash.
    if (nullptr != mParent) {
        return mParent->LoadMetadata(metadata, component);
    }

    component = nullptr;
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

AutoPtr<IInputStream> ClassLoader::GetSystemResourceAsStream(
    /* [in] */ const String& name)
{
    if (name.IsNull() || name.IsEmpty()) {
        return nullptr;
    }

    Array<String> directories = DirectoriesOfSystemResources();
    for (Integer i = 0; i < directories.GetLength(); i++) {
        if (directories[i].IsNull()) {
            // A directory the machine does not name is no place to look in.
            continue;
        }
        String path = directories[i] + name;
        if (!StandsAt(path)) {
            continue;
        }
        AutoPtr<IInputStream> stream;
        if (SUCCEEDED(CFileInputStream::New(path, IID_IInputStream, (IInterface**)&stream))) {
            return stream;
        }
    }

    // A resource that stands nowhere is a resource that is not there: the
    // caller is told so by getting nothing, which is how java answers as well.
    return nullptr;
}

//-------------------------------------------------------------------------

AutoPtr<IClassLoader> ClassLoader::SystemClassLoader::GetInstance()
{
    static AutoPtr<IClassLoader> sLoader = CreateSystemClassLoader();
    return sLoader;
}

}  // namespace core
}  // namespace como
