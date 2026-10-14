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

#include "mistring.h"
#include "como/core/StringUtils.h"
#include "comort/system/CPathClassLoader.h"

using como::core::StringUtils;

namespace comort {
namespace system {

/**
 * The expression of classPath is as follows: a.so:b.so:c.so
 */
ECode CPathClassLoader::Constructor(
    /* [in] */ const String& classPath,
    /* [in] */ IClassLoader* parent)
{
    /**
     * como::String is Utf8 encoded,  are very inefficient to split.
     * mClassPath = StringUtils::Split(classPath, String(":"));
     */
    FAIL_RETURN(MiString::SeperateStr((char*)classPath.string(), ':', 0, &mClassPath));

    FAIL_RETURN(ClassLoader::Constructor(parent));
    FAIL_RETURN(LoadComponentsInClassPath());
    return NOERROR;
}

ECode CPathClassLoader::FindCoclass(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaCoclass>& klass)
{
    for (Integer i = 0; i < mComponents.GetLength(); i++) {
        if (nullptr == mComponents[i]) {
            continue;
        }
        mComponents[i]->GetCoclass(fullName, klass);
        if (nullptr != klass) {
            return NOERROR;
        }
    }
    return E_CLASS_NOT_FOUND_EXCEPTION;
}

ECode CPathClassLoader::FindInterface(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    for (Integer i = 0; i < mComponents.GetLength(); i++) {
        if (nullptr == mComponents[i]) {
            continue;
        }
        mComponents[i]->GetInterface(fullName, intf);
        if (nullptr != intf) {
            return NOERROR;
        }
    }
    return E_INTERFACE_NOT_FOUND_EXCEPTION;
}

ECode CPathClassLoader::LoadComponentsInClassPath()
{
    AutoPtr<IClassLoader> parent;
    GetParent(parent);

    mComponents = Array<IMetaComponent*>(mClassPath.GetLength());
    if (mComponents.IsEmpty()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    for (Integer i = 0; i < mClassPath.GetLength(); i++) {
        AutoPtr<IMetaComponent> component;

        String path = mClassPath[i];
        /**
         * The parent may be nothing, which is what java means by the loader
         * that has none: it is not a thing asked amiss, and it is answered by
         * finding nothing along these paths - not by asking out of a null
         * pointer. A caller can bring it about through nothing but the
         * metadata, ClassLoader* being a parameter of this constructor, and
         * it was seen: this class made through its constructor with values
         * made from what the metadata says it asks for ended in a SEGV here,
         * at parent->LoadComponent with parent nothing and a path that was
         * not empty.
         */
        if (!path.IsEmpty() && nullptr != parent.Get()) {
            parent->LoadComponent(path, component);
        }
        mComponents.Set(i, component.Get());
    }

    return NOERROR;
}

}  // namespace system
}  // namespace comort
