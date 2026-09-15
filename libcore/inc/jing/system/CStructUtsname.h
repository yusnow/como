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

#ifndef JING_SYSTEM_CSTRUCTUTSNAME_H_
#define JING_SYSTEM_CSTRUCTUTSNAME_H_

#include "jing.system.IStructUtsname.h"
#include "_jing_system_CStructUtsname.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructUtsname), public Object, public IStructUtsname {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const String& sysname,
        /* [in] */ const String& nodename,
        /* [in] */ const String& release,
        /* [in] */ const String& version,
        /* [in] */ const String& machine);

    ECode GetSysname(
        /* [out] */ String* sysname) override;

    ECode GetNodename(
        /* [out] */ String* nodename) override;

    ECode GetRelease(
        /* [out] */ String* release) override;

    ECode GetVersion(
        /* [out] */ String* version) override;

    ECode GetMachine(
        /* [out] */ String* machine) override;

private:
    /** Name of this implementation of the operating system. */
    String mSysname;

    /** Name of this node within an implementation-defined communications network. */
    String mNodename;

    /** Current release level of this implementation. */
    String mRelease;

    /** Current version level of this release. */
    String mVersion;

    /** Name of the hardware type on which the system is running. */
    String mMachine;
};

}  // namespace system
}  // namespace jing

#endif  // JING_SYSTEM_CSTRUCTUTSNAME_H_
