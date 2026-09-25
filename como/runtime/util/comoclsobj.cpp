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

#include "comoclsobj.h"

namespace como {

COMO_INTERFACE_IMPL_1(ClassObject, Object, IClassObject);

ECode ClassObject::AttachMetadata(
    /* [in] */ IMetaComponent* component)
{
    /**
     * A class object is one per coclass and is asked for by every thread
     * that creates an object of it, so the component is handed to it as
     * many times as there are threads, and always the same one. It is
     * published, and read back, as one word: what reads it is the code of
     * the objects it makes, which is not written here.
     */
    mComponent.store(component, std::memory_order_release);
    return NOERROR;
}

ECode ClassObject::GetMetadata(
    /* [out] */ AutoPtr<IMetaComponent>& component)
{
    component = mComponent.load(std::memory_order_acquire);
    return NOERROR;
}

} // namespace como
