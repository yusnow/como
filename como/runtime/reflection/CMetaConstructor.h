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

#ifndef __COMO_CMETACONSTRUCTOR_H__
#define __COMO_CMETACONSTRUCTOR_H__

#include "metadata/Component.h"
#include "reflection/CArgumentList.h"
#include "util/comoref.h"
#include "util/mutex.h"
#include "ComoConfig.h"
#include <atomic>

namespace como {

class CMetaCoclass;

class CMetaConstructor
    : public LightRefBase
    , public IMetaConstructor
{
public:
    /**
     * signature is what this constructor says of itself, and it is given only
     * where the method it wraps is not one the declaration wrote: a coclass
     * that declares no constructor has the default no-argument one, which is
     * the class object's own CreateObject, and what that method says of itself
     * - the interface id it is handed and the object it answers with - is not
     * what a caller asks a constructor by. An empty signature means the
     * method's own.
     */
    CMetaConstructor(
        /* [in] */ CMetaCoclass *mcObj,
        /* [in] */ MetaInterface *mi,
        /* [in] */ Integer index,
        /* [in] */ MetaMethod *mm,
        /* [in] */ const String& signature = String());

    COMO_INTERFACE_DECL();

    ECode GetInterface(
        /* [out] */ AutoPtr<IMetaInterface>& intf) override;

    ECode GetName(
        /* [out] */ String& name) override;

    ECode GetSignature(
        /* [out] */ String& signature) override;

    ECode GetStrContractBlock(
        /* [out] */ String& strContractBlock) override;

    ECode GetParameterNumber(
        /* [out] */ Integer& number) override;

    ECode GetAllParameters(
        /* [out] */ Array<IMetaParameter*>& params) override;

    ECode GetParameter(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IMetaParameter>& param) override;

    ECode GetParameter(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IMetaParameter>& param) override;

    ECode GetOutArgumentsNumber(
        /* [out] */ Integer& outArgs) override;

    ECode CreateArgumentList(
        /* [out] */ AutoPtr<IArgumentList>& argList) override;

    ECode Invoke(
        /* [in] */ IInterface* thisObject,
        /* [in] */ IArgumentList* argList) override;

    ECode InvokeDsa(
        /* [in] */ IInterface* thisObject,
        /* [in] */ Integer idxDsa,
        /* [in] */ IArgumentList* argList) override;

    ECode InvokeVm(
        /* [in] */ IInterface* thisObject,
        /* [in] */ IArgumentList* argList) override;

    ECode GetCoclass(
        /* [out] */ AutoPtr<IMetaCoclass>& klass) override;

    ECode IsDefault(
        /* [out] */ Boolean& isDefault) override;

    ECode CreateObject(
        /* [in] */ IArgumentList* argList,
        /* [out] */ AutoPtr<IInterface>& object) override;

    ECode SetOpaque(
        /* [in] */ HANDLE opaque) override;

    ECode GetOpaque(
        /* [out] */ HANDLE &opaque) override;

    inline static CMetaConstructor* From(IMetaConstructor* constr);

private:
    ECode BuildAllParameters();

    ECode InvokeImpl(
        /* [in] */ IInterface* thisObject,
        /* [in] */ IArgumentList* argList,
        /* [in] */ CpuInvokeDsa invokeImpl);

    HANDLE mOpaque;

public:
    MetaMethod     *mMetadata;
    CMetaCoclass   *mOwner;
    MetaInterface  *mClassObjectInterface;
    Integer         mIndex;
    String          mName;
    String          mSignature;
    String          mStrContractBlock;
    Boolean         mIsDefault;
    Array<IMetaParameter*> mParameters;
    Mutex           mParametersLock;

    /** All of the parameters, or none of them: see CMetaMethod's
     *  mParametersBuilt, which is the same question about the same shape of
     *  list - the first slot is filled first and says nothing about the rest.
     */
    std::atomic<bool> mParametersBuilt { false };

    /**
     * What every list of this constructor is made out of. See
     * CMetaMethod::mArgListModels, which is this same pool on a path that is
     * asked far more often.
     */
    ArgumentListModelPool mArgListModels;
};

CMetaConstructor* CMetaConstructor::From(IMetaConstructor* constr)
{
    return static_cast<CMetaConstructor*>(constr);
}

} // namespace como

#endif // __COMO_CMETACONSTRUCTOR_H__
