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

#include "reflection/CArgumentList.h"
#include "reflection/CMetaCoclass.h"
#include "reflection/CMetaComponent.h"
#include "reflection/CMetaConstructor.h"
#include "reflection/CMetaInterface.h"
#include "reflection/CMetaParameter.h"
#include "component/comoobjapi.h"

namespace como {

EXTERN_C ECode invoke(
    /* [in] */ HANDLE func,
    /* [in] */ Byte *params,
    /* [in] */ Integer paramNum,
    /* [in] */ Integer stackParamNum,
    /* [in] */ struct ParameterInfo* paramInfos);

COMO_INTERFACE_IMPL_LIGHT_1(CMetaConstructor, LightRefBase, IMetaConstructor);

CMetaConstructor::CMetaConstructor(
    /* [in] */ CMetaCoclass *mcObj,
    /* [in] */ MetaInterface *mi,
    /* [in] */ Integer index,
    /* [in] */ MetaMethod *mm)
    : mMetadata(mm)
    , mOwner(mcObj)
    , mClassObjectInterface(mi)
    , mIndex(index)
    , mName("Constructor")
    , mSignature(mm->mSignature)
    , mStrContractBlock(mm->mStrContractBlock)
    , mIsDefault(mcObj->mMetadata->mProperties & COCLASS_CONSTRUCTOR_DEFAULT)
    , mParameters(mm->mParameterNumber)
    , mOpaque(0)
    , mArgListMemory(nullptr)
    , mArgListMemoryLock()
{
#ifdef COMO_FUNCTION_SAFETY_RTOS
    /**
     * In the functional safety calculation of RTOS, there shall be no dynamic
     * memory call, and the metadata shall be handled well in advance.
     */
    ECode ec;
    ec = BuildAllParameters();
    if (FAILED(ec)) {
        /**
         * Use the variable mIndex to identify whether the object was
         * successfully constructed.
         */
        mIndex = -1;

        Logger::E("CMetaConstructor", "BuildAll... failed.");
    }
#endif
}

ECode CMetaConstructor::GetInterface(
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    intf = nullptr;
    return NOERROR;
}

ECode CMetaConstructor::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode CMetaConstructor::GetSignature(
    /* [out] */ String& signature)
{
    signature = mSignature;
    return NOERROR;
}

ECode CMetaConstructor::GetStrContractBlock(
    /* [out] */ String& strContractBlock)
{
    strContractBlock = mStrContractBlock;
    return NOERROR;
}

ECode CMetaConstructor::GetParameterNumber(
    /* [out] */ Integer& number)
{
    number = mParameters.GetLength();
    return NOERROR;
}

ECode CMetaConstructor::GetAllParameters(
    /* [out] */ Array<IMetaParameter*>& params)
{
    FAIL_RETURN(BuildAllParameters());

    Integer N = MIN(mParameters.GetLength(), params.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        params.Set(i, mParameters[i]);
    }
    return NOERROR;
}

ECode CMetaConstructor::GetParameter(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IMetaParameter>& param)
{
    if ((index < 0) || (index >= mParameters.GetLength())) {
        param = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FAIL_RETURN(BuildAllParameters());

    param = mParameters[index];
    return NOERROR;
}

ECode CMetaConstructor::GetParameter(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IMetaParameter>& param)
{
    if (name.IsEmpty()) {
        param = nullptr;
        return NOERROR;
    }

    FAIL_RETURN(BuildAllParameters());

    for (Integer i = 0;  i < mParameters.GetLength();  i++) {
        String mpName;
        mParameters[i]->GetName(mpName);
        if (mpName.Equals(name)) {
            param = mParameters[i];
            return NOERROR;
        }
    }
    param = nullptr;
    return NOERROR;
}

ECode CMetaConstructor::GetOutArgumentsNumber(
    /* [out] */ Integer& outArgs)
{
    outArgs = 0;
    return NOERROR;
}

ECode CMetaConstructor::CreateArgumentList(
    /* [out] */ AutoPtr<IArgumentList>& argList)
{
    FAIL_RETURN(BuildAllParameters());

    // Serialized first-call initialization. See CMetaMethod::CreateArgumentList
    // for the matching fix and the UAF it prevents: two threads observing
    // mArgListMemory == nullptr simultaneously would both publish their own
    // copy through mArgListMemory = argList, the AutoPtr assignment would
    // Release the prior value, and a thread still in Invoke() on the
    // now-freed argument list would dereference its freed mParameterInfos.
    AutoPtr<IArgumentList> cached;
    {
        Mutex::AutoLock lock(mArgListMemoryLock);
        cached = mArgListMemory;
        if (nullptr == cached) {
            CArgumentList* args = new CArgumentList(mParameters);
            if ((nullptr == args) || (nullptr == args->GetParameterBuffer())) {
                return E_OUT_OF_MEMORY_ERROR;
            }
            cached = args;
            mArgListMemory = args;
        }
    }

    CArgumentList* args = new CArgumentList(cached);
    if ((nullptr == args) || (nullptr == args->GetParameterBuffer())) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    argList = args;
    return NOERROR;
}

ECode CMetaConstructor::InvokeImpl(
    /* [in] */ IInterface* thisObject,
    /* [in] */ IArgumentList* argList,
    /* [in] */ CpuInvokeDsa invokeImpl)
{
    struct VTable
    {
        HANDLE mMethods[0];
    };

    struct VObject
    {
        VTable* mVtab;
    };

    CArgumentList* args = (CArgumentList*)argList;

    Byte* params = args->GetParameterBuffer();
    Integer paramNum = args->GetParameterNumber();
    ParameterInfo* paramInfos = args->GetParameterInfos();

    /**
     * Counted with the parameters, once - see CMetaMethod::InvokeImpl. One is
     * added for the class object the constructor is called on.
     */
    Integer intParamNum = args->GetIntegerParameterNumber() + 1;
    Integer fpParamNum = args->GetFloatingPointParameterNumber();
#if defined(__aarch64__)

#if defined(ARM_FP_SUPPORT)
    Integer stackParamNum = (intParamNum > 8 ? intParamNum - 8 : 0) +
                            (fpParamNum > 8 ? fpParamNum - 8 : 0);
#else
    Integer stackParamNum = (intParamNum > 8 ? intParamNum - 8 : 0) + fpParamNum;
#endif

#elif defined(__arm__)

#if defined(ARM_FP_SUPPORT)
    Integer stackParamNum = (intParamNum > 8 ? intParamNum - 8 : 0) +
                            (fpParamNum > 8 ? fpParamNum - 8 : 0);
#else
    Integer stackParamNum = (intParamNum > 8 ? intParamNum - 8 : 0) + fpParamNum;
#endif

#elif defined(__x86_64__)
    Integer stackParamNum = (intParamNum > 6 ? intParamNum - 6 : 0) +
                            (fpParamNum > 8 ? fpParamNum - 8 : 0);
#elif defined(__i386__)
    Integer stackParamNum = (intParamNum > 6 ? intParamNum - 6 : 0) +
                            (fpParamNum > 8 ? fpParamNum - 8 : 0);
#elif defined(__riscv)
    #if (__riscv_xlen == 64)
        Integer stackParamNum = (intParamNum > 8 ? intParamNum - 8 : 0) +
                                (fpParamNum > 8 ? fpParamNum - 8 : 0);
    #endif
#else
    #error Unknown Architecture
#endif
    VObject* vobj = reinterpret_cast<VObject*>(thisObject->Probe(
            *reinterpret_cast<InterfaceID*>(&mClassObjectInterface->mUuid)));
    if (nullptr == vobj) {
        return E_RUNTIME_EXCEPTION;
    }
    reinterpret_cast<HANDLE*>(params)[0] = reinterpret_cast<HANDLE>(vobj);
    /**
     * Every COMO interface has at least four methods occupying the first
     * vtable slots: AddRef, Release, Probe, GetInterfaceID (see
     * CMetaCoclass::BuildInterfaceMethodLocked).  mIndex here is the index
     * among the *declared* methods of the class object interface, so the
     * real vtable slot is mIndex + 4.
     */
    HANDLE methodAddr = vobj->mVtab->mMethods[mIndex + 4];

    ECode ret;
    if (nullptr == invokeImpl) {
        ret = invoke(methodAddr, params, paramNum + 1, stackParamNum, paramInfos);
    }
    else {
        ret = invokeImpl(methodAddr, params, paramNum + 1, stackParamNum, paramInfos);
    }
    return ret;
}

ECode CMetaConstructor::Invoke(
    /* [in] */ IInterface* thisObject,
    /* [in] */ IArgumentList* argList)
{
#ifdef ENABLE_RUNTIME_LOGGER
    String methodName;
    GetName(methodName);
    Logger::V("CMetaMethod::Invoke", "%s", (const char*)methodName);
#endif

    return InvokeImpl(thisObject, argList, nullptr);
}

/*
 * call method from DSA(Domain Specific Architecture)
 */
ECode CMetaConstructor::InvokeDsa(
    /* [in] */ IInterface* thisObject,
    /* [in] */ Integer idxDsa,
    /* [in] */ IArgumentList* argList)
{
#ifdef ENABLE_RUNTIME_LOGGER
    String methodName;
    GetName(methodName);
    Logger::V("CMetaMethod::InvokeDsa", "%s", (const char*)methodName);
#endif

    return InvokeImpl(thisObject, argList, ComoConfig::cpuInvokeDsa[idxDsa]);
}

/*
 * check object, then call a method
 */
ECode CMetaConstructor::InvokeVm(
    /* [in] */ IInterface* thisObject,
    /* [in] */ IArgumentList* argList)
{
#ifdef ENABLE_RUNTIME_LOGGER
    String methodName;
    GetName(methodName);
    Logger::V("CMetaMethod::InvokeVm", "%s", (const char*)methodName);
#endif

    // check object
    ECode ec = 0;
    if (FAILED(ec)) {
        return ec;
    }

    return InvokeImpl(thisObject, argList, nullptr);
}

ECode CMetaConstructor::GetCoclass(
    /* [out] */ AutoPtr<IMetaCoclass>& klass)
{
    klass = (IMetaCoclass*)mOwner;
    return NOERROR;
}

ECode CMetaConstructor::IsDefault(
    /* [out] */ Boolean& isDefault)
{
    isDefault = mIsDefault;
    return NOERROR;
}

ECode CMetaConstructor::CreateObject(
    /* [in] */ IArgumentList* argList,
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;
    AutoPtr<IClassObject> clsObj;
    ECode ec = CoAcquireClassFactory(mOwner->mCid, mOwner->mOwner->mLoader, clsObj);
    if (FAILED(ec)) {
        object = nullptr;
        return ec;
    }

    ec = argList->SetInputArgumentOfInterfaceID(
                                  mParameters.GetLength() - 2, IID_IInterface);
    if (FAILED(ec)) {
        return ec;
    }
    ec = argList->SetOutputArgumentOfInterface(
               mParameters.GetLength() - 1, reinterpret_cast<HANDLE>(&object));
    if (FAILED(ec)) {
        return ec;
    }

    ec = Invoke(clsObj, argList);
    return ec;
}

ECode CMetaConstructor::SetOpaque(
    /* [in] */ HANDLE opaque)
{
    mOpaque = opaque;
    return NOERROR;
}

ECode CMetaConstructor::GetOpaque(
    /* [out] */ HANDLE &opaque)
{
    opaque = mOpaque;
    return NOERROR;
}

ECode CMetaConstructor::BuildAllParameters()
{
    if (mParameters.IsEmpty()) {
        return NOERROR;
    }

    if (nullptr == mParameters[0]) {
        Mutex::AutoLock lock(mParametersLock);

        if (nullptr == mParameters[0]) {
            for (Integer i = 0;  i < mMetadata->mParameterNumber;  i++) {
                MetaParameter* mp = mMetadata->mParameters[i];
                AutoPtr<CMetaParameter> mpObj = new CMetaParameter(
                                        mOwner->mOwner->mMetadata, this, mp, i);
                if ((nullptr == mpObj) || (nullptr == mpObj->mType)) {
                    for (Integer j = 0;  j < i;  j++) {
                        delete CMetaParameter::From(mParameters[j]);
                    }
                    return E_OUT_OF_MEMORY_ERROR;
                }
                mParameters.Set(i, mpObj);
            }
        }
    }

    return NOERROR;
}

} // namespace como
