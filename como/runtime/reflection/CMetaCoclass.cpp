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

#include "component/comoobjapi.h"
#include "reflection/CMetaCoclass.h"
#include "reflection/CMetaComponent.h"
#include "reflection/CMetaConstructor.h"
#include "reflection/CMetaConstant.h"
#include "reflection/reflection.h"

namespace como {

COMO_INTERFACE_IMPL_LIGHT_1(CMetaCoclass, LightRefBase, IMetaCoclass);

CMetaCoclass::CMetaCoclass(
    /* [in] */ CMetaComponent *mcObj,
    /* [in] */ MetaComponent *mc,
    /* [in] */ MetaCoclass *mk)
    : mMetadata(mk)
    , mOwner(mcObj)
    , mName(mk->mName)
    , mNamespace(mk->mNamespace)
    , mFuncSafetySetting(mk->mFuncSafetySetting)
    , mStrContractBlock(mk->mStrContractBlock)
    , mInterfaces(mk->mInterfaceNumber - 1)
    , mConstants(mk->mConstantNumber)
    , mOpaque(0)
{
    mCid.mUuid = mk->mUuid;
    mCid.mCid = &mcObj->mCid;

    MetaInterface *mi = mOwner->mMetadata->mInterfaces[
                 mMetadata->mInterfaceIndexes[mMetadata->mInterfaceNumber - 1]];
    mConstructors = Array<IMetaConstructor*>(mi->mMethodNumber);

#ifdef COMO_FUNCTION_SAFETY_RTOS
    /**
     * In the functional safety calculation of RTOS, there shall be no dynamic
     * memory call, and the metadata shall be handled well in advance.
     */
    ECode ec;
    ec = BuildAllConstructors();
    ec |= BuildAllInterfaces();
    ec |= BuildAllMethods();
    ec |= BuildAllConstants();
    if (FAILED(ec)) {
        /**
         * Use the variable mInterfaces to identify whether the object was
         * successfully constructed.
         */
        mInterfaces->->FreeData();

        Logger::E("CMetaCoclass", "BuildAll... failed.");
    }
#endif
}

ECode CMetaCoclass::GetComponent(
    /* [out] */ AutoPtr<IMetaComponent>& comp)
{
    comp = mOwner;
    return NOERROR;
}

ECode CMetaCoclass::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode CMetaCoclass::GetNamespace(
    /* [out] */ String& ns)
{
    ns = (mNamespace.Equals(NAMESPACE_GLOBAL) ? "" : mNamespace);
    return NOERROR;
}

ECode CMetaCoclass::GetFuncSafetySetting(
    /* [out] */ String& funcSafetySetting)
{
    funcSafetySetting = mFuncSafetySetting;
    return NOERROR;
}

ECode CMetaCoclass::GetStrContractBlock(
    /* [out] */ String& strContractBlock)
{
    strContractBlock = mStrContractBlock;
    return NOERROR;
}

ECode CMetaCoclass::GetCoclassID(
    /* [out] */ CoclassID& cid)
{
    cid = mCid;
    return NOERROR;
}

ECode CMetaCoclass::GetClassLoader(
    /* [out] */ AutoPtr<IClassLoader>& loader)
{
    loader = mOwner->mLoader;
    return NOERROR;
}

ECode CMetaCoclass::GetConstructorNumber(
    /* [out] */ Integer& number)
{
    /**
     * How many there are is a question about the list once it is built: a
     * coclass that declares no constructor has one all the same, and the room
     * the list was given for the methods of the interface it is read out of is
     * not how many of them are constructors. Asked before the list is built,
     * this answered the room.
     */
    FAIL_RETURN(BuildAllConstructors());

    number = mConstructors.GetLength();
    return NOERROR;
}

ECode CMetaCoclass::GetAllConstructors(
    /* [out] */ Array<IMetaConstructor*>& constrs)
{
    if (mConstructors.IsEmpty()) {
        return NOERROR;
    }

    FAIL_RETURN(BuildAllConstructors());

    Integer N = MIN(mConstructors.GetLength(), constrs.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        constrs.Set(i, mConstructors[i]);
    }
    return NOERROR;
}

ECode CMetaCoclass::GetConstructor(
    /* [in] */ const String& signature,
    /* [out] */ AutoPtr<IMetaConstructor>& constr)
{
    constr = nullptr;

    if (mConstructors.IsEmpty()) {
        return NOERROR;
    }

    FAIL_RETURN(BuildAllConstructors());

    if (signature.IsEmpty() && (mConstructors.GetLength() == 1)) {
        constr = mConstructors[0];
        return NOERROR;
    }

    for (Integer i = 0;  i < mConstructors.GetLength();  i++) {
        IMetaConstructor* mc = mConstructors[i];
        String mcSig;
        (void)mc->GetSignature(mcSig);
        if (signature.Equals(mcSig)) {
            constr = mc;
            return NOERROR;
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::GetInterfaceNumber(
    /* [out] */ Integer& number)
{
    number = mInterfaces.GetLength();
    return NOERROR;
}

ECode CMetaCoclass::GetAllInterfaces(
    /* [out] */ Array<IMetaInterface*>& intfs)
{
    if (mInterfaces.IsEmpty()) {
        return NOERROR;
    }

    FAIL_RETURN(BuildAllInterfaces());

    Integer N = MIN(mInterfaces.GetLength(), intfs.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        IMetaInterface* miObj = mInterfaces[i];
        intfs.Set(i, miObj);
    }

    return NOERROR;
}

ECode CMetaCoclass::GetInterface(
    /* [in] */ const String& fullName,
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    intf = nullptr;

    if (fullName.IsEmpty() || mInterfaces.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FAIL_RETURN(BuildAllInterfaces());

    for (Integer i = 0;  i < mInterfaces.GetLength();  i++) {
        IMetaInterface* miObj = mInterfaces[i];
        String name, ns;
        (void)miObj->GetName(name);
        (void)miObj->GetNamespace(ns);
        if (fullName.Equals(ns + "::" + name)) {
            intf = miObj;
            return NOERROR;
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::GetInterface(
    /* [in] */ const InterfaceID& iid,
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    intf = nullptr;

    FAIL_RETURN(BuildAllInterfaces());

    for (Integer i = 0;  i < mInterfaces.GetLength();  i++) {
        IMetaInterface* miObj = mInterfaces[i];
        InterfaceID iidTmp;
        miObj->GetInterfaceID(iidTmp);
        if (iid == iidTmp) {
            intf = miObj;
            return NOERROR;
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::ContainsInterface(
    /* [in] */ const String& fullName,
    /* [out] */ Boolean& result)
{
    result = false;

    if (fullName.IsEmpty() || mInterfaces.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FAIL_RETURN(BuildAllInterfaces());

    for (Integer i = 0;  i < mInterfaces.GetLength();  i++) {
        IMetaInterface* miObj = mInterfaces[i];
        String name, ns;
        (void)miObj->GetName(name);
        (void)miObj->GetNamespace(ns);
        if (fullName.Equals(ns + "::" + name)) {
            result = true;
            return NOERROR;
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::GetMethodNumber(
    /* [out] */ Integer& number)
{
    if (mMethods.IsEmpty()) {
        Mutex::AutoLock lock(mMethodsLock);

        if (mMethods.IsEmpty()) {

            /**
             * The number 4 comes from: Every COMO Interface has at least four
             * of the following methods: AddRef, Release, Probe, GetInterfaceID.
             *
             */
            Integer num = 4;

            for (Integer i = 0;  i < mMetadata->mInterfaceNumber - 1;  i++) {
                MetaInterface *mi = mOwner->mMetadata->mInterfaces[
                                                    mMetadata->mInterfaceIndexes[i]];
                String fullName = String::Format("%s::%s", mi->mNamespace, mi->mName);
                if (fullName.Equals("como::IInterface")) {
                    continue;
                }
#ifdef NOT_REFLECTION_TYPE_EXTERNAL
                // keep this in sync with the same #ifdef block in
                // BuildAllMethods(), otherwise the method number counted
                // here diverges from the methods actually built there
                if (mOwner->ChkExternalInterface(mMetadata->mInterfaceIndexes[i])) {
                    continue;
                }
#endif
                AutoPtr<IMetaInterface> miObj;
                GetInterface(fullName, miObj);
                Integer methodNum;

                if (nullptr == miObj) {
                    return E_RUNTIME_EXCEPTION;
                }

                miObj->GetMethodNumber(methodNum);

                // The number 4 comes from: (see above)
                num += (methodNum - 4);
            }
            mMethods = Array<IMetaMethod*>(num);
        }
    }

    number = mMethods.GetLength();
    return NOERROR;
}

ECode CMetaCoclass::GetAllMethods(
    /* [out] */ Array<IMetaMethod*>& methods)
{
    ECode ec = BuildAllMethods();
    if (FAILED(ec)) {
        return ec;
    }

    Integer N = MIN(mMethods.GetLength(), methods.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        methods.Set(i, mMethods[i]);
    }

    return NOERROR;
}

ECode CMetaCoclass::GetAllMethodsOverrideInfo(
    /* [out] */ Array<Boolean>& overridesInfo)
{
    ECode ec = BuildAllMethods();
    if (FAILED(ec)) {
        return ec;
    }

    Integer N = MIN(mOverridesInfo.GetLength(), overridesInfo.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        overridesInfo.Set(i, mOverridesInfo[i]);
    }

    return NOERROR;
}

ECode CMetaCoclass::GetMethod(
    /* [in] */ const String& fullName,
    /* [in] */ const String& signature,
    /* [out] */ AutoPtr<IMetaMethod>& method)
{
    method = nullptr;

    if (fullName.IsEmpty() || mInterfaces.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode ec = BuildAllMethods();
    if (FAILED(ec)) {
        return ec;
    }

    // fullName style: nameSpace.methodName
    Integer pos = fullName.IndexOf('.');
    Integer i;
    if (pos != -1) {
        IMetaInterface* miObj = nullptr;
        String nameSpace = fullName.Substring(0, pos);
        String methodName = fullName.Substring(pos+1);
        for (i = 0;  i < mInterfaces.GetLength();  i++) {
            miObj = mInterfaces[i];
            String name, ns;
            (void)miObj->GetName(name);
            (void)miObj->GetNamespace(ns);
            if (nameSpace.Equals(ns + "::" + name)) {
                break;
            }
        }

        if (i < mInterfaces.GetLength()) {
            return miObj->GetMethod(methodName, signature, method);
        }

        return NOERROR;
    }

    // mOverridesInfo covers the first mOverridesInfo.GetLength() entries of
    // mMethods only. The trailing entries of mMethods (if any, see the comment
    // in BuildAllMethods()) hold nullptr and must not be visited here.
    Integer methodNumber = MIN(mMethods.GetLength(), mOverridesInfo.GetLength());
    for (i = 0;  i < methodNumber;  i++) {
        IMetaMethod* mmObj = mMethods[i];
        String mmName, mmSignature;
        (void)mmObj->GetName(mmName);
        if (mmName.Equals(fullName)) {
            if (! mOverridesInfo[i]) {
                if (signature.IsEmpty()) {
                    method = mmObj;
                    return NOERROR;
                }
                (void)mmObj->GetSignature(mmSignature);
                if (mmSignature.Equals(signature)) {
                    method = mmObj;
                    return NOERROR;
                }
                break;
            }

            (void)mmObj->GetSignature(mmSignature);
            if (mmSignature.Equals(signature)) {
                method = mmObj;
                return NOERROR;
            }
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::CreateObject(
    /* [out] */ IInterface** object)
{
    return CreateObject(IID_IInterface, object);
}

ECode CMetaCoclass::CreateObject(
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);
    *object = nullptr;

    AutoPtr<IClassObject> factory;
    ECode ec = mOwner->GetClassObject(mCid, factory);
    if (FAILED(ec)) {
        return ec;
    }

    factory->AttachMetadata(mOwner);
    return factory->CreateObject(iid, object);
}

ECode CMetaCoclass::BuildAllConstructors()
{
    // As with the interfaces: the array is not the place to ask whether it
    // has been filled in.
    if (! mConstructorsBuilt.load(std::memory_order_acquire)) {
        Mutex::AutoLock lock(mConstructorsLock);

        if (! mConstructorsBuilt.load(std::memory_order_relaxed)) {
            MetaInterface* mi = mOwner->mMetadata->mInterfaces[
                 mMetadata->mInterfaceIndexes[mMetadata->mInterfaceNumber - 1]];

            /**
             * A coclass that declares no constructor has one all the same: the
             * default one, which asks for nothing, and which the class object
             * carries as its own CreateObject - that is how an object of such a
             * coclass is made, and what CDL says by marking the coclass with
             * COCLASS_CONSTRUCTOR_DEFAULT. The rest of what stands on that
             * interface - the metadata being attached to it, the metadata being
             * asked for - is not something anyone makes an object with, and
             * reporting those as ways of making one answers three constructors
             * where there is one.
             */
            String interfaceName(mi->mName);
            if (interfaceName.Equals("IClassObject")) {
                for (Integer i = 0;  i < mi->mMethodNumber;  i++) {
                    if (! String(mi->mMethods[i]->mName).Equals("CreateObject")) {
                        continue;
                    }

                    AutoPtr<IMetaConstructor> mcObj = new CMetaConstructor(
                            this, mi, i, mi->mMethods[i], String("()E"));
                    if ((nullptr == mcObj) ||
                            (CMetaConstructor::From(mcObj)->mIndex < 0)) {
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    mConstructors = Array<IMetaConstructor*>(1);
                    if (mConstructors.IsNull()) {
                        return E_OUT_OF_MEMORY_ERROR;
                    }
                    mConstructors.Set(0, mcObj);

                    mConstructorsBuilt.store(true, std::memory_order_release);
                    return NOERROR;
                }

                return NOERROR;
            }

            for (Integer i = 0;  i < mi->mMethodNumber;  i++) {
                MetaMethod* mm = mi->mMethods[i];
                AutoPtr<IMetaConstructor> mcObj = new CMetaConstructor(
                                                               this, mi, i, mm);
                if ((nullptr == mcObj) || (CMetaConstructor::From(mcObj)->mIndex < 0)) {
                    return E_OUT_OF_MEMORY_ERROR;
                }

                mConstructors.Set(i, mcObj);
            }

            mConstructorsBuilt.store(true, std::memory_order_release);
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::BuildAllInterfaces()
{
    // Whether it is already built is asked of a flag that is published
    // after the last of it is written: asking it of mInterfaces[0] is
    // asking the array itself, which another thread may be in the middle
    // of filling in.
    if (! mInterfacesBuilt.load(std::memory_order_acquire)) {
        Mutex::AutoLock lock(mInterfacesLock);

        if (! mInterfacesBuilt.load(std::memory_order_relaxed)) {
            for (Integer i = 0;  i < mMetadata->mInterfaceNumber - 1;  i++) {
                Integer intfIndex = mMetadata->mInterfaceIndexes[i];
                AutoPtr<IMetaInterface> miObj = mOwner->BuildInterface(intfIndex);
                if (nullptr == miObj) {
                    return E_OUT_OF_MEMORY_ERROR;
                }

                mInterfaces.Set(i, miObj);
            }

            mInterfacesBuilt.store(true, std::memory_order_release);
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::BuildAllMethods()
{
    Integer number;
    FAIL_RETURN(GetMethodNumber(number));

    if (!mMethodsBuilt.load(std::memory_order_acquire)) {
        Mutex::AutoLock lock(mMethodsLock);

        if (!mMethodsBuilt.load(std::memory_order_relaxed)) {
            Integer index = 0;
            FAIL_RETURN(BuildInterfaceMethodLocked(mOwner->mIInterface, index));
            for (Integer i = 0;  i < mMetadata->mInterfaceNumber - 1;  i++) {
                AutoPtr<IMetaInterface> miObj = mOwner->BuildInterface(
                                                mMetadata->mInterfaceIndexes[i]);
                if (nullptr == miObj) {
                    return E_OUT_OF_MEMORY_ERROR;
                }

                String name, ns, nsName;
                (void)miObj->GetName(name);
                (void)miObj->GetNamespace(ns);
                nsName = ns + "::" + name;

#ifdef NOT_REFLECTION_TYPE_EXTERNAL
                if (mOwner->ChkExternalInterface(mMetadata->mInterfaceIndexes[i])) {
                    continue;
                }
#endif
                static String nsName_interface = String("como::IInterface");
                if (nsName_interface.Equals(nsName)) {
                    continue;
                }

                FAIL_RETURN(BuildInterfaceMethodLocked(miObj, index));
            }

            /**
             * The loop above skips some interfaces (currently como::IInterface,
             * plus external interfaces when NOT_REFLECTION_TYPE_EXTERNAL is
             * defined), so index — the number of methods actually built — may
             * be smaller than mMethods.GetLength().
             *
             * So in this case the statement is wrong:
             * Integer methodNumber = mMethods.GetLength();
             */
            Integer methodNumber = index;

            mOverridesInfo = Array<Boolean>(methodNumber);

            /**
             * A method is "overridden" when another method of this coclass has
             * the same name, i.e. the name alone can not tell them apart. Both
             * methods of such a pair are marked, and marking goes on until no
             * later method shares the name, so the outcome does not depend on
             * the order in which the methods are visited.
             *
             * GetName() hands out a copy of the name, so the names are read
             * once here instead of once per comparison.
             */
            Array<String> names(methodNumber);
            for (Integer i = 0;  i < methodNumber;  i++) {
                (void)mMethods[i]->GetName(names[i]);
                mOverridesInfo[i] = false;
            }

            for (Integer i = 0;  i < methodNumber;  i++) {
                if (mOverridesInfo[i]) {
                    continue;
                }

                for (Integer j = i + 1;  j < methodNumber;  j++) {
                    // no break: every later method with the same name has to
                    // be marked, not only the first one
                    if (names[i].Equals(names[j])) {
                        mOverridesInfo[i] = true;
                        mOverridesInfo[j] = true;
                    }
                }
            }

            mMethodsBuilt.store(true, std::memory_order_release);
        }
    }

    return NOERROR;
}

ECode CMetaCoclass::BuildInterfaceMethodLocked(
    /* [in] */ IMetaInterface* miObj,
    /* [in, out] */ Integer& index)
{
    Integer N;
    Integer i;
    miObj->GetMethodNumber(N);

    /**
     * The number 4 comes from: Every COMO Interface has at least four of the
     * following methods: AddRef, Release, Probe, GetInterfaceID.
     *
     */
    if (miObj == mOwner->mIInterface) {
        i = 0;
    }
    else {
        i = 4;
    }
    for (;  i < N;  i++) {
        AutoPtr<IMetaMethod> mmObj;
        ECode ec_ = miObj->GetMethod(i, mmObj);
        if (FAILED(ec_)) {
            return ec_;
        }
        if (nullptr == (IMetaMethod *)mmObj) {
            return E_RUNTIME_EXCEPTION;
        }

        /**
         * Whether there is a place to put it in is asked before it is put in:
         * how many methods this list was made to hold is counted in
         * GetMethodNumber() as four, plus one less than four for every
         * interface - and an interface that is answered for fewer than four
         * methods is counted as giving back a place it does not give back, so
         * the number counted there can come out smaller than the number of
         * places this loop walks.
         *
         * Not asking is what used to let index walk past the end of the list:
         * the walk that follows in BuildAllMethods() asks every method it
         * counts, and a place past the end of the list holds nothing to ask a
         * name of. Array<T>::Set answers nothing and says nothing but a word
         * in the log, so the place is asked about here.
         */
        if ((index < 0) || (index >= mMethods.GetLength())) {
            Logger::E("CMetaCoclass",
                      "A coclass whose methods do not fit the list they were"
                      " counted into: index %d of %d.",
                      index, mMethods.GetLength());
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }

        mMethods.Set(index, mmObj);
        index++;
    }

    return NOERROR;
}

ECode CMetaCoclass::SetOpaque(
    /* [in] */ HANDLE opaque)
{
    mOpaque = opaque;
    return NOERROR;
}

ECode CMetaCoclass::GetOpaque(
    /* [out] */ HANDLE &opaque)
{
    opaque = mOpaque;
    return NOERROR;
}

ECode CMetaCoclass::GetConstantNumber(
    /* [out] */ Integer& number)
{
    number = mConstants.GetLength();
    return NOERROR;
}

ECode CMetaCoclass::GetAllConstants(
    /* [out] */ Array<IMetaConstant*>& consts)
{
    FAIL_RETURN(BuildAllConstants());

    Integer N = MIN(mConstants.GetLength(), consts.GetLength());
    for (Integer i = 0;  i < N;  i++) {
        consts.Set(i, mConstants[i]);
    }
    return NOERROR;
}

ECode CMetaCoclass::GetConstant(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IMetaConstant>& constt)
{
    if (name.IsEmpty() || mConstants.IsEmpty()) {
        constt = nullptr;
        return E_CONST_NOT_FOUND_EXCEPTION;
    }

    FAIL_RETURN(BuildAllConstants());

    for (Integer i = 0;  i < mConstants.GetLength();  i++) {
        String mcName;
        (void)mConstants[i]->GetName(mcName);
        if (mcName.Equals(name)) {
            constt = mConstants[i];
            return NOERROR;
        }
    }
    constt = nullptr;
    return E_CONST_NOT_FOUND_EXCEPTION;
}

ECode CMetaCoclass::GetConstant(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IMetaConstant>& constt)
{
    if ((index < 0) || (index >= mConstants.GetLength())) {
        constt = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FAIL_RETURN(BuildAllConstants());

    constt = mConstants[index];
    return NOERROR;
}

ECode CMetaCoclass::BuildAllConstants()
{
    if (!mConstantsBuilt.load(std::memory_order_acquire)) {
        Mutex::AutoLock lock(mConstantsLock);

        if (!mConstantsBuilt.load(std::memory_order_relaxed)) {
            for (Integer i = 0;  i < mMetadata->mConstantNumber;  i++) {
                AutoPtr<CMetaConstant> mcObj = new CMetaConstant(
                                   mOwner->mMetadata, mMetadata->mConstants[i]);
                if ((nullptr != mcObj) && (nullptr != mcObj->mValue)) {
                    mConstants.Set(i, mcObj);
                }
                else {
                    /**
                     * The place that was not filled is not one of the places
                     * that were, so it is left alone, and the ones before it
                     * are let go of rather than deleted: a constant is
                     * counted, and this list is what holds it. See
                     * CMetaInterface::BuildInterfaceMethod.
                     */
                    for (Integer j = i - 1;  j >= 0;  j--) {
                        mConstants.Set(j, nullptr);
                    }
                    return E_OUT_OF_MEMORY_ERROR;
                }
            }

            mConstantsBuilt.store(true, std::memory_order_release);
        }
    }

    return NOERROR;
}

} // namespace como
