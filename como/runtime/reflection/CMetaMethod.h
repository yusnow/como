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

#ifndef __COMO_CMETAMETHOD_H__
#define __COMO_CMETAMETHOD_H__

#include "comotypes.h"
#include "metadata/Component.h"
#include <atomic>
#include "reflection/CArgumentList.h"
#include "util/comoref.h"
#include "util/mutex.h"
#include "ComoConfig.h"

namespace como {

class CMetaInterface;

class CMetaMethod
    : public LightRefBase
    , public IMetaMethod
{
public:
    CMetaMethod();

    CMetaMethod(
        /* [in] */ MetaComponent *mc,
        /* [in] */ CMetaInterface *miObj,
        /* [in] */ Integer index,
        /* [in] */ MetaMethod *mm);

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

    ECode SetOpaque(
        /* [in] */ HANDLE opaque) override;

    ECode GetOpaque(
        /* [out] */ HANDLE &opaque) override;

    /**
     * What this method is called when somebody tells about a call, put
     * together once already: the same answer every time, and asked for by
     * everybody who says anything about having made one.
     */
    inline const String& GetMethodInfo();

    inline static CMetaMethod *From(IMetaMethod *method);

    /**
     * Whether this method has been successfully invoked even once.
     *
     * Three questions are asked of an argument every time it is taken out of a
     * list or put into one: is the index one this method has, is it of the
     * kind this slot holds, and does it allow being read or written at all.
     * Every one of the three is answered from this method's own metadata,
     * which does not move for as long as the method is here - so once the
     * method has been through one whole invocation and nothing went wrong,
     * asking them again only asks the same thing again. A list made for this
     * method is told so (see CStub::UnmarshalArguments) and stops asking.
     *
     * It belongs to the method, not to any one request or any one list: that
     * is the point of it, and putting it on the list instead is asking every
     * caller the same three questions for the rest of time.
     */
    Integer mHotCode;

    /**
     * What a method is called when somebody tells about a call: its name, its
     * signature in brackets, nothing else. It is put together here, once,
     * when the method is made - it is the same every time after that, and a
     * stub that takes a million calls used to put it together a million
     * times.
     */
    String mMethodInfo;

private:
    ECode BuildAllParameters();

    ECode InvokeImpl(
        /* [in] */ IInterface* thisObject,
        /* [in] */ IArgumentList* argList,
        /* [in] */ CpuInvokeDsa invokeImpl);

    HANDLE mOpaque;

public:
    MetaMethod     *mMetadata;
    CMetaInterface *mOwner;
    Integer         mIndex;
    String          mName;
    String          mSignature;
    String          mStrContractBlock;
    Array<IMetaParameter*> mParameters;
    Mutex           mParametersLock;

    /**
     * All of the parameters, or none of them: another thread may be putting
     * them into mParameters right now, and a list that is only half filled in
     * must not be read from - the slot that is still empty is read as a
     * parameter, and a parameter that is not there is asked for its type.
     *
     * So what is asked is whether the list is whole, and the answer is this
     * flag, which is put up after the last of them is in place and is not put
     * up before. Asking whether the first slot is filled instead is asking a
     * different question: it is filled first, and says nothing about the rest.
     */
    std::atomic<bool> mParametersBuilt { false };
    Integer         mHasOutArguments;
    AutoPtr<IMetaType> mReturnType;

    HANDLE          mVobj;

    /**
     * What every list of this method is made out of.
     *
     * One model shared by every caller at once asked a list that can be
     * written to not to be written to, and asked every caller to add itself
     * to that one list's count and take itself off it again - two writes to
     * the same word, by every caller, on every call. A model here is taken
     * out and given back instead: it is in one pair of hands or in none, and
     * what it is made out of is asked of nobody. See ArgumentListModelPool.
     */
    ArgumentListModelPool mArgListModels;
};

const String& CMetaMethod::GetMethodInfo()
{
    return mMethodInfo;
}

CMetaMethod *CMetaMethod::From(IMetaMethod* method)
{
    return static_cast<CMetaMethod*>(method);
}

} // namespace como

#endif // __COMO_CMETAMETHOD_H__
