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

#ifndef __JING_SERVICEMANAGER_H__
#define __JING_SERVICEMANAGER_H__

#include <vector>
#include <mutex>
#include <comoapi.h>
#include <comosp.h>
#include <comoref.h>

namespace jing {

class COM_PUBLIC ServiceManager
    : public LightRefBase
{
public:
    static AutoPtr<ServiceManager> GetInstance();

    ECode AddService(
        /* [in] */ const String& name,
        /* [in] */ IInterface* object);

    ECode AddRemoteService(
        /* [in] */ const String& thisServerName,
        /* [in] */ const String& snServiceManager,
        /* [in] */ const String& name,
        /* [in] */ IInterface* object);

    ECode GetService(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IInterface>& object);

    ECode GetRemoteService(
        /* [in] */ const String& snServiceManager,
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IInterface>& object);

    ECode RemoveService(
        /* [in] */ const String& name);

    ECode RemoveRemoteService(
        /* [in] */ const String& snServiceManager,
        /* [in] */ const String& name);

    ECode WaitForRuntimeToEnd();

    /**
     * Stop the runtime instead of waiting for it: the services this process
     * registered are taken off the remote registry first, then the dbus
     * dispatchers leave their loops and close their connections, and the
     * thread pool that runs them joins every worker. After this no thread of
     * the runtime is running, so the process can go on to destroy its static
     * objects and return from main() without racing with them.
     */
    ECode Shutdown();

private:
    ServiceManager() {}
    ServiceManager(
        /* [in] */ ServiceManager&) {}

private:
    static constexpr const char* DBUS_NAME = "jing.servicemanager";
    static constexpr const char* OBJECT_PATH = "/jing/servicemanager";
    static constexpr const char* INTERFACE_PATH = "jing.servicemanager.IServiceManager";

    static AutoPtr<ServiceManager> sInstance;

    /**
     * The names this process has put on the remote registry with AddService().
     * Shutdown() takes them off again: a service that stops without doing so
     * leaves an entry behind that points at a connection nobody answers on any
     * more, and a client asking for that name gets a stub it can only fail on.
     */
    std::vector<String> mLocalServices;
    std::mutex mLocalServicesLock;
};

} // namespace jing

#endif // __JING_SERVICEMANAGER_H__
