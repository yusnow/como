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

#ifndef __COMO_UTIL_UUIDFACTORY_H__
#define __COMO_UTIL_UUIDFACTORY_H__

#include "como.util.IUUID.h"

namespace como {
namespace util {

/**
 * The static factories of the UUID class, which are the counterparts of the
 * static methods of java.util.UUID.
 *
 * The class is provided because a COMO interface can only declare the member
 * methods of an object, the static methods of a class are exposed with such
 * a factory, which is usable by the clients of the component as well.
 */
class COM_PUBLIC UUIDFactory
{
public:
    /**
     * Static factory to retrieve a type 4 (pseudo randomly generated) UUID.
     */
    static ECode RandomUUID(
        /* [out] */ AutoPtr<IUUID>& uuid);

    /**
     * Static factory to retrieve a type 3 (name based) UUID based on the
     * specified byte array.
     */
    static ECode NameUUIDFromBytes(
        /* [in] */ const Array<Byte>& name,
        /* [out] */ AutoPtr<IUUID>& uuid);

    /**
     * Creates a UUID from the string standard representation as described in
     * the ToString() method of the UUID interface.
     */
    static ECode FromString(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IUUID>& uuid);

private:
    UUIDFactory();
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_UUIDFACTORY_H__
