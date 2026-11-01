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

#ifndef COMO_UTIL_SERVICELOADER_H_
#define COMO_UTIL_SERVICELOADER_H_

#include "como.util.IServiceLoader.h"

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.ServiceLoader, see libcore/luni
 * java.util.ServiceLoader.java: the locator of the implementations of a
 * service interface that a caller enumerates without naming any of them.
 *
 * Which implementations a load finds: the ones a component, or the program
 * that embeds this tree, has offered with AddService. java finds them by
 * reading the META-INF/services entries of the class path, a convention this
 * tree has no file layout for; offering them here is what that convention
 * stands for, and a name offered may be taken back with RemoveService.
 */
class COM_PUBLIC ServiceLoader
{
public:
    /**
     * Answers a loader over the implementations of the service iface that are
     * offered now and of those offered later, each built as it is asked for.
     */
    static AutoPtr<IServiceLoader> Load(
        /* [in] */ const InterfaceID& iface);

    /**
     * Offers impl as one implementation of the service iface, so that every
     * loader over that service answers it from now on. An implementation
     * that is already offered is not offered twice.
     *
     * Returns E_NULL_POINTER_EXCEPTION when impl is not there.
     */
    static ECode AddService(
        /* [in] */ const InterfaceID& iface,
        /* [in] */ IInterface* impl);

    /**
     * Takes back one offering made by AddService; an offering that is not
     * there is left alone.
     *
     * Always answers NOERROR.
     */
    static ECode RemoveService(
        /* [in] */ const InterfaceID& iface,
        /* [in] */ IInterface* impl);
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_SERVICELOADER_H_
