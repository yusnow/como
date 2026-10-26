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
    /* [in] */ MetaMethod *mm,
    /* [in] */ const String& signature)
    : mMetadata(mm)
    , mOwner(mcObj)
    , mClassObjectInterface(mi)
    , mIndex(index)
    , mName("Constructor")
    , mSignature(signature.IsEmpty() ? String(mm->mSignature) : signature)
    , mStrContractBlock(mm->mStrContractBlock)
    , mIsDefault(mcObj->mMetadata->mProperties & COCLASS_CONSTRUCTOR_DEFAULT)
    , mParameters(mm->mParameterNumber)
    , mOpaque(0)
    , mArgListModels()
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

    /**
     * A model taken out of the pool, and given back when this is done with it.
     * See CMetaMethod::CreateArgumentList, which is this same pool on a path
     * that is asked far more often.
     */
    ArgumentListModelPool::Slot* slot = mArgListModels.TakeOut();
    if (nullptr == slot) {
        CArgumentList* model = new CArgumentList(mParameters);
        if (nullptr == model) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        /**
         * A list whose arguments have nowhere to stand is no list: what it was
         * made for is the buffer, and the constructor says so by leaving it
         * empty. It is let go of here and not left for the caller, which would
         * be told of the failure and nothing else.
         */
        if (nullptr == model->GetParameterBuffer()) {
            delete model;
            return E_OUT_OF_MEMORY_ERROR;
        }

        slot = mArgListModels.Add(model);
        if (nullptr == slot) {
            delete model;
            return E_OUT_OF_MEMORY_ERROR;
        }
    }
    ArgumentListModelPool::Holder model(&mArgListModels, slot);

    CArgumentList* args = new CArgumentList(model.Get());
    if (nullptr == args) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    if (nullptr == args->GetParameterBuffer()) {
        delete args;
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

    // check object
    if ((nullptr == thisObject) || (nullptr == argList)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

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

    ECode ec = NOERROR;

    // check object
    if ((nullptr == thisObject) || (nullptr == argList)) {
        ec = E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /*
     * There are only MAX_DSA_IN_ONE_SYSTEM entries in cpuInvokeDsa: an index
     * outside that range reads a function pointer from whatever follows the
     * array, and InvokeImpl() then jumps to it.  CMetaMethod::InvokeDsa asks
     * the same question.
     */
    if ((idxDsa < 0) || (idxDsa >=
        (sizeof(ComoConfig::cpuInvokeDsa) / sizeof(ComoConfig::cpuInvokeDsa[0])))) {
        ec = E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (FAILED(ec)) {
        return ec;
    }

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
    ECode ec = NOERROR;
    if ((nullptr == thisObject) || (nullptr == argList)) {
        ec = E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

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

    /**
     * A constructor that asks for nothing is made with no argument list at
     * all: the contract of IConstructor::NewInstance says a null one is taken
     * for such a constructor, and what it is handed then is a list of its own,
     * which is what the two arguments below the declaration - the interface id
     * and the object - are written into.
     */
    AutoPtr<IArgumentList> arguments = argList;
    if (nullptr == arguments) {
        FAIL_RETURN(CreateArgumentList(arguments));
        if (nullptr == arguments) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }

    ec = arguments->SetInputArgumentOfInterfaceID(
                                  mParameters.GetLength() - 2, IID_IInterface);
    if (FAILED(ec)) {
        return ec;
    }
    ec = arguments->SetOutputArgumentOfInterface(
               mParameters.GetLength() - 1, reinterpret_cast<HANDLE>(&object));
    if (FAILED(ec)) {
        return ec;
    }

    ec = Invoke(clsObj, arguments);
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

    if (! mParametersBuilt.load(std::memory_order_acquire)) {
        Mutex::AutoLock lock(mParametersLock);

        if (! mParametersBuilt.load(std::memory_order_relaxed)) {
            /**
             * Whether every parameter came out of the metadata whole. One
             * whose type is not in the metadata's type table - a parameter of
             * an interface the runtime itself owns, say - is built without a
             * type, and there is nothing to be done about that here; it is a
             * reason to say so to whoever asks, and never a reason to let go
             * of the ones that were built: they are counted, and the array
             * below is what holds them. It lets go of them when this is let
             * go of, and letting go of them here as well is letting go of
             * what is already nobody's.
             *
             * Nor is it a reason to leave the list with holes in it: a caller
             * that reads the list without asking whether the build answered
             * (the marshalling side does) then finds a parameter in every
             * place instead of nothing.
             */
            Boolean whole = true;
            for (Integer i = 0;  i < mMetadata->mParameterNumber;  i++) {
                MetaParameter* mp = mMetadata->mParameters[i];

                // A place that is already filled is left alone: the list is
                // asked for again every time when the answer was no, and
                // making a second parameter for a place that has one would
                // give the one that was there nowhere to go.
                if (nullptr == mParameters[i]) {
                    AutoPtr<CMetaParameter> mpObj = new CMetaParameter(
                                        mOwner->mOwner->mMetadata, this, mp, i);
                    if (nullptr == mpObj) {
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    mParameters.Set(i, mpObj);
                }

                if (nullptr == CMetaParameter::From(mParameters[i])->mType) {
                    whole = false;
                }
            }

            if (! whole) {
                return E_OUT_OF_MEMORY_ERROR;
            }

            /** The list is whole only now: see CMetaMethod::BuildAllParameters. */
            mParametersBuilt.store(true, std::memory_order_release);
        }
    }

    return NOERROR;
}

} // namespace como
