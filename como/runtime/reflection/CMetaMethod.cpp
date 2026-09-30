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
#include "reflection/CMetaComponent.h"
#include "reflection/CMetaInterface.h"
#include "reflection/CMetaMethod.h"
#include "reflection/CMetaParameter.h"
#include "reflection/CMetaType.h"

namespace como {

EXTERN_C ECode invoke(
    /* [in] */ HANDLE func,
    /* [in] */ Byte *params,
    /* [in] */ Integer paramNum,
    /* [in] */ Integer stackParamNum,
    /* [in] */ struct ParameterInfo* paramInfos);

COMO_INTERFACE_IMPL_LIGHT_1(CMetaMethod, LightRefBase, IMetaMethod);

CMetaMethod::CMetaMethod()
    : mMetadata(nullptr)
    , mOwner(nullptr)
    , mIndex(0)
    , mHasOutArguments(0)
    , mOpaque(0)
    , mHotCode(0)
    , mArgListModels()
    , mReturnType(nullptr)
{}

CMetaMethod::CMetaMethod(
    /* [in] */ MetaComponent *mc,
    /* [in] */ CMetaInterface *miObj,
    /* [in] */ Integer index,
    /* [in] */ MetaMethod *mm)
    : mMetadata(mm)
    , mOwner(miObj)
    , mIndex(index)
    , mName(mm->mName)
    , mSignature(mm->mSignature)
    // Written once about every call somebody tells about: what its name and
    // its signature are. Same answer every time, so here it is, once.
    , mMethodInfo(String(mm->mName) + "(" + String(mm->mSignature) + ")")
    , mStrContractBlock(mm->mStrContractBlock)
    , mParameters(mMetadata->mParameterNumber)
    , mHasOutArguments(0)
    , mOpaque(0)
    , mHotCode(0)
    , mArgListModels()
{
#ifdef NOT_REFLECTION_TYPE_EXTERNAL
    // there is no metadata in this component for external method
    if (miObj->mMetadata->mProperties & TYPE_EXTERNAL) {
        mReturnType = nullptr;
    }
    else {
#endif
        if (-1 == mm->mReturnTypeIndex) {
            // ECode return, or the return type is not present in the metadata
            // type table (e.g. methods of external COMORuntime interfaces).
            // No CMetaType can be built; leave mReturnType null.
            mReturnType = nullptr;
        }
        else {
            mReturnType = new CMetaType(mc, mc->mTypes[mm->mReturnTypeIndex]);
            if (nullptr == mReturnType) {
                Logger::E("CMetaMethod::CMetaMethod",
                          "E_OUT_OF_MEMORY_ERROR, %s", mName.string());
            }

            /**
             * A type that was not made is not asked what its name is: there is
             * nobody to ask.
             */
            if ((nullptr == mReturnType) ||
                                  (nullptr == CMetaType::From(mReturnType)->mName)) {
                /**
                 * Letting go of it is what the AutoPtr is for. The type is
                 * counted - it is counted from the moment it is made - and
                 * deleting it here is a delete of something this member is
                 * still holding: the member would let go of it a second time
                 * when this method is let go of.
                 */
                mReturnType = nullptr;
            }
        }
#ifdef NOT_REFLECTION_TYPE_EXTERNAL
    }
#endif

#ifdef COMO_FUNCTION_SAFETY_RTOS
    /**
     * In the functional safety calculation of RTOS, there shall be no dynamic
     * memory call, and the metadata shall be handled well in advance.
     */
    ECode ec;
    ec = BuildAllParameters();
    if (FAILED(ec)) {
        /**
         * Use the variable mMetadata to identify whether the object was
         * successfully constructed.
         */
        mReturnType = nullptr;

        Logger::E("CMetaMethod", "BuildAll... failed.");
    }
#endif
}

ECode CMetaMethod::GetInterface(
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    intf = mOwner;
    return NOERROR;
}

ECode CMetaMethod::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode CMetaMethod::GetSignature(
    /* [out] */ String& signature)
{
    signature = mSignature;
    return NOERROR;
}

ECode CMetaMethod::GetStrContractBlock(
    /* [out] */ String& strContractBlock)
{
    strContractBlock = mStrContractBlock;
    return NOERROR;
}

ECode CMetaMethod::GetParameterNumber(
    /* [out] */ Integer& number)
{
    number = mParameters.GetLength();
    return NOERROR;
}

ECode CMetaMethod::GetAllParameters(
    /* [out] */ Array<IMetaParameter*>& params)
{
    FAIL_RETURN(BuildAllParameters());

    Integer N = MIN(mParameters.GetLength(), params.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        params.Set(i, mParameters[i]);
    }
    return NOERROR;
}

ECode CMetaMethod::GetParameter(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IMetaParameter>& param)
{
    /**
     * How many parameters there are is what the list says and not what the
     * metadata says: the four methods of como::IInterface are put together by
     * hand in CMetaComponent::BuildIInterface(), they have no metadata at all,
     * and asking one of them about a parameter it does not have has to be
     * answered rather than answered by dereferencing nothing. (The same is
     * true of a method whose metadata is there: its list is made the size the
     * metadata gives, so the two agree, and asking the list costs nothing.)
     */
    if ((index < 0) || (index >= mParameters.GetLength())) {
        param = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FAIL_RETURN(BuildAllParameters());

    param = mParameters[index];
    return NOERROR;
}

ECode CMetaMethod::GetParameter(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IMetaParameter>& param)
{
    if (name.IsEmpty() || mParameters.IsEmpty()) {
        param = nullptr;
        return NOERROR;
    }

    FAIL_RETURN(BuildAllParameters());

    for (Integer i = 0;  i < mParameters.GetLength();  i++) {
        IMetaParameter* mpObj = mParameters[i];
        String mpName;
        mpObj->GetName(mpName);
        if (name.Equals(mpName)) {
            param = mpObj;
            return NOERROR;
        }
    }
    param = nullptr;
    return NOERROR;
}

ECode CMetaMethod::GetOutArgumentsNumber(
    /* [out] */ Integer& outArgs)
{
    FAIL_RETURN(BuildAllParameters());

    outArgs = mHasOutArguments;
    return NOERROR;
}

ECode CMetaMethod::CreateArgumentList(
    /* [out] */ AutoPtr<IArgumentList>& argList)
{
    FAIL_RETURN(BuildAllParameters());

    // `SMALL_PARAM_BUFFER`
    /**
     * A model to make the list out of, taken out of the pool: nobody else is
     * given this one until it is given back, so nothing is asked of a list
     * that can be written to but is not made to be in two hands at once, and
     * no two callers of this method write to the same word to say that they
     * are here. See ArgumentListModelPool.
     */
    ArgumentListModelPool::Slot* slot = mArgListModels.TakeOut();
    if (nullptr == slot) {
        /**
         * Every model there is is in somebody's hands: there are as many
         * callers here at once as that. This one makes a model of its own and
         * leaves it in the pool, taken out, on the way in, so that the pool
         * comes to hold as many as ever came at once and stops there.
         */
        void* modelAddr = calloc(sizeof(CArgumentList) + sizeof(Long) * mHasOutArguments, 1);
        if (nullptr == modelAddr) {
            return E_OUT_OF_MEMORY_ERROR;
        }

        CArgumentList* model = new(modelAddr) CArgumentList(mParameters, mHasOutArguments);
        // In-place construction, model won't be nullptr
        if (nullptr == model->GetParameterBuffer()) {
            model->~CArgumentList();
            free(modelAddr);
            return E_OUT_OF_MEMORY_ERROR;
        }

        slot = mArgListModels.Add(model);
        if (nullptr == slot) {
            model->~CArgumentList();
            free(modelAddr);
            return E_OUT_OF_MEMORY_ERROR;
        }
    }
    ArgumentListModelPool::Holder model(&mArgListModels, slot);

    void* addr = calloc(sizeof(CArgumentList) + sizeof(Long) * mHasOutArguments, 1);
    if (nullptr == addr) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    CArgumentList* cArgList = new(addr) CArgumentList(model.Get());
    // In-place construction, cArgList won't be nullptr
    if (nullptr == cArgList->GetParameterBuffer()) {
        cArgList->~CArgumentList();
        free(addr);
        return E_OUT_OF_MEMORY_ERROR;
    }
    argList = cArgList;

    return NOERROR;
}

ECode CMetaMethod::InvokeImpl(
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

    /**
     * A method is called with the arguments its own argument list makes.
     * Called with the list of another method it reads arguments that were
     * never made: a place past the end of the list, which is neither the
     * object, nor the number, nor the text the method asks for. What is
     * called with the arguments of another method is not called at all.
     */
    if (nullptr != mMetadata) {
        if (args->GetParameterNumber() != mMetadata->mParameterNumber) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
    }

    Byte* params = args->GetParameterBuffer();
    Integer paramNum = args->GetParameterNumber();
    ParameterInfo* paramInfos = args->GetParameterInfos();

    /**
     * How the arguments are laid out: how many go into an integer register
     * and how many into a floating-point one. Both are counted where the
     * parameters themselves are read, which is once, and are the same for
     * every call of this method - every call used to go over its own copy of
     * the list once more only to count them again. One is added for the
     * object the method is called on: it is an argument like any other as
     * far as the layout is concerned, and an integer one.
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
    #if (__riscv_xlen == 64) {
        Integer stackParamNum = (intParamNum > 8 ? intParamNum - 8 : 0) +
                                (fpParamNum > 8 ? fpParamNum - 8 : 0);
    }
    #endif
#else
    #error Unknown Architecture
#endif
    // Resolve the target vtable from the ACTUAL caller every time.
    // CMetaMethod instances are shared at the interface level across every
    // coclass that implements the interface (and thus across all instances of
    // those classes), so caching thisObject/the address taken from it on the
    // first call would route every later invocation - of any instance, of
    // any class behind the same interface - to that first object's vtable
    // entry.
    VObject* vobj = reinterpret_cast<VObject*>(thisObject->Probe(mOwner->mIid));
    if (nullptr == vobj) {
        return E_RUNTIME_EXCEPTION;
    }
    /**
     * An address belongs to the call that asked for it, not to the method:
     * a method is shared by every object it is called on, and one thread
     * writing the address of its object where another is about to use the
     * address of its own sends the second call to the first object. The
     * object and the address are kept by the call that asked for them.
     *
     * In COMO, only the situation of virtual functions that must be implemented
     * for interfaces related to a coclass is specified. If a certain coclass
     * also inherits from other C++ classes, they are the same coclass, but not
     *  the same C++ class.
     */
    HANDLE vobjHandle = reinterpret_cast<HANDLE>(vobj);
    reinterpret_cast<HANDLE*>(params)[0] = vobjHandle;
    HANDLE methodAddr = vobj->mVtab->mMethods[mIndex];

    if (nullptr == invokeImpl) {
        return invoke(methodAddr, params, paramNum + 1, stackParamNum, paramInfos);
    }

    return invokeImpl(methodAddr, params, paramNum + 1, stackParamNum, paramInfos);
}

ECode CMetaMethod::Invoke(
    /* [in] */ IInterface* thisObject,
    /* [in] */ IArgumentList* argList)
{
#ifdef ENABLE_RUNTIME_LOGGER
    String methodName;
    GetName(methodName);
    Logger::V("CMetaMethod::Invoke", "%s", (const char*)methodName);
#endif

    // The way of calling that does not say what it thinks of what it was
    // given says the same thing as the two that do: a method with nothing
    // to call it on, or nothing to call it with, is not called - asking
    // one of them is not the same as asking the object it is asked of.
    if ((nullptr == thisObject) || (nullptr == argList)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return InvokeImpl(thisObject, argList, nullptr);
}

/*
 * call method from DSA(Domain Specific Architecture)
 */
ECode CMetaMethod::InvokeDsa(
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
ECode CMetaMethod::InvokeVm(
    /* [in] */ IInterface* thisObject,
    /* [in] */ IArgumentList* argList)
{
#ifdef ENABLE_RUNTIME_LOGGER
    String methodName;
    GetName(methodName);
    Logger::V("CMetaMethod::InvokeVm", "%s", (const char*)methodName);
#endif

    ECode ec = NOERROR;

    // check object
    if ((nullptr == thisObject) || (nullptr == argList)) {
        ec = E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (FAILED(ec)) {
        return ec;
    }

    return InvokeImpl(thisObject, argList, nullptr);
}

ECode CMetaMethod::SetOpaque(
    /* [in] */ HANDLE opaque)
{
    mOpaque = opaque;
    return NOERROR;
}

ECode CMetaMethod::GetOpaque(
    /* [out] */ HANDLE &opaque)
{
    opaque = mOpaque;
    return NOERROR;
}

ECode CMetaMethod::BuildAllParameters()
{
    if (mParameters.IsEmpty()) {
        return NOERROR;
    }

    if (! mParametersBuilt.load(std::memory_order_acquire)) {
        Mutex::AutoLock lock(mParametersLock);

        if (! mParametersBuilt.load(std::memory_order_relaxed)) {
            /**
             * A method that is not built from metadata - the four of
             * como::IInterface, put together by hand in
             * CMetaComponent::BuildIInterface() - has its parameters already:
             * there is no metadata to build them from, and a list that is
             * whole is left alone. (So does one whose metadata is there: the
             * two are told apart by mMetadata, not by whether a slot is
             * filled, which is the same for both.)
             */
            if (nullptr != mMetadata) {
                /**
                 * Whether every parameter came out of the metadata whole. One
                 * whose type is not in the metadata's type table - a parameter
                 * of an interface the runtime itself owns, say - is built
                 * without a type, and there is nothing to be done about that
                 * here; it is a reason to say so to whoever asks, and never a
                 * reason to leave the list with holes in it. A caller that
                 * reads the list without asking whether the build answered
                 * (the marshalling side does) then finds a parameter in every
                 * place instead of nothing.
                 */
                Boolean whole = true;
                /**
                 * Counted again from nothing: a build that says no is asked
                 * for again the next time somebody asks, and a count that grew
                 * by the out arguments of every attempt would answer a number
                 * nobody has.
                 */
                mHasOutArguments = 0;
                for (Integer i = 0;  i < mMetadata->mParameterNumber;  i++) {
                    /**
                     * A slot that is already filled is left alone: this list
                     * is asked for again every time when the answer was no,
                     * and making a second parameter for a place that has one
                     * would give the one that was there nowhere to go.
                     */
                    if (nullptr == mParameters[i]) {
                        AutoPtr<CMetaParameter> mpObj = new CMetaParameter(
                                                mOwner->mOwner->mMetadata, this,
                                                  mMetadata->mParameters[i], i);
                        if (nullptr == mpObj) {
                            return E_OUT_OF_MEMORY_ERROR;
                        }

                        mParameters.Set(i, mpObj);
                    }

                    CMetaParameter* mpObj =
                                    static_cast<CMetaParameter*>(mParameters[i]);
                    if ((nullptr == mpObj) || (nullptr == mpObj->mType)) {
                        whole = false;
                    }
                    else if ((mpObj->mIOAttr == IOAttribute::OUT) ||
                                      (mpObj->mIOAttr == IOAttribute::IN_OUT) ||
                                      (mpObj->mIOAttr == IOAttribute::OUT_CALLEE)) {
                        mHasOutArguments++;
                    }
                }

                if (! whole) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
            }

            /**
             * Only now is the list whole: every slot is filled, and it is this
             * that is asked of it, not whether the first of them is.
             */
            mParametersBuilt.store(true, std::memory_order_release);
        }
    }
    return NOERROR;
}

} // namespace como
