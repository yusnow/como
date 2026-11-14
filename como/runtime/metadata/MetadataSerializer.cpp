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

#include "MetadataSerializer.h"
#include "comodef.h"
#include "util/comolog.h"

namespace como {

MetadataSerializer::MetadataSerializer(
    /* [in] */ MetaComponent* mc)
    : mComponent(mc)
    , mBasePtr(reinterpret_cast<uintptr_t>(mc))
    , mMetadataSize(mc->mSize)
{}

void MetadataSerializer::Serialize()
{
    MetaComponent* mc = mComponent;

    mc->mName = reinterpret_cast<char*>(SerializeAdjust(mc->mName));
    mc->mUri = reinterpret_cast<char*>(SerializeAdjust(mc->mUri));
    mc->mStrContractBlock = reinterpret_cast<char*>(SerializeAdjust(mc->mStrContractBlock));

    for (int i = 0;  i < mc->mTypeNumber;  i++) {
        MetaType* mt = mc->mTypes[i];
        SerializeMetaType(mt);
    }

    SerializeMetaNamespace(mc->mGlobalNamespace);
    mc->mGlobalNamespace = reinterpret_cast<MetaNamespace*>(SerializeAdjust(mc->mGlobalNamespace));

    for (int i = 0;  i < mc->mConstantNumber;  i++) {
        MetaConstant* mk = mc->mConstants[i];
        SerializeMetaConstant(mk);
        mc->mConstants[i] = reinterpret_cast<MetaConstant*>(SerializeAdjust(mk));
    }
    mc->mConstants = reinterpret_cast<MetaConstant**>(SerializeAdjust(mc->mConstants));

    for (int i = 0;  i < mc->mCoclassNumber;  i++) {
        MetaCoclass* mk = mc->mCoclasses[i];
        SerializeMetaCoclass(mk);
        mc->mCoclasses[i] = reinterpret_cast<MetaCoclass*>(SerializeAdjust(mk));
    }
    mc->mCoclasses = reinterpret_cast<MetaCoclass**>(SerializeAdjust(mc->mCoclasses));

    for (int i = 0;  i < mc->mEnumerationNumber;  i++) {
        MetaEnumeration* me = mc->mEnumerations[i];
        SerializeMetaEnumeration(me);
        mc->mEnumerations[i] = reinterpret_cast<MetaEnumeration*>(SerializeAdjust(me));
    }
    mc->mEnumerations = reinterpret_cast<MetaEnumeration**>(SerializeAdjust(mc->mEnumerations));

    for (int i = 0;  i < mc->mInterfaceNumber;  i++) {
        MetaInterface* mi = mc->mInterfaces[i];
        SerializeMetaInterface(mi);
        mc->mInterfaces[i] = reinterpret_cast<MetaInterface*>(SerializeAdjust(mi));
    }
    mc->mInterfaces = reinterpret_cast<MetaInterface**>(SerializeAdjust(mc->mInterfaces));

    for (int i = 0;  i < mc->mTypeNumber;  i++) {
        MetaType* mt = mc->mTypes[i];
        mc->mTypes[i] = reinterpret_cast<MetaType*>(SerializeAdjust(mt));
    }
    mc->mTypes = reinterpret_cast<MetaType**>(SerializeAdjust(mc->mTypes));

    mc->mStringPool = reinterpret_cast<char*>(SerializeAdjust(mc->mStringPool));
}

void MetadataSerializer::SerializeMetaNamespace(
    /* [in] */ MetaNamespace* mn)
{
    mn->mName = reinterpret_cast<char*>(SerializeAdjust(mn->mName));

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        MetaNamespace* innerMn = mn->mNamespaces[i];
        SerializeMetaNamespace(innerMn);
        mn->mNamespaces[i] = reinterpret_cast<MetaNamespace*>(SerializeAdjust(innerMn));
    }
    mn->mNamespaces = reinterpret_cast<MetaNamespace**>(SerializeAdjust(mn->mNamespaces));

    mn->mConstantIndexes = reinterpret_cast<int*>(SerializeAdjust(mn->mConstantIndexes));
    mn->mCoclassIndexes = reinterpret_cast<int*>(SerializeAdjust(mn->mCoclassIndexes));
    mn->mEnumerationIndexes = reinterpret_cast<int*>(SerializeAdjust(mn->mEnumerationIndexes));
    mn->mInterfaceIndexes = reinterpret_cast<int*>(SerializeAdjust(mn->mInterfaceIndexes));
}

void MetadataSerializer::SerializeMetaConstant(
    /* [in] */ MetaConstant* mc)
{
    mc->mName = reinterpret_cast<char*>(SerializeAdjust(mc->mName));
    mc->mNamespace = reinterpret_cast<char*>(SerializeAdjust(mc->mNamespace));
    if (-1 == mc->mTypeIndex) {
        // no type info; nothing of the value is to be relocated
        return;
    }
    TypeKind kind = mComponent->mTypes[mc->mTypeIndex]->mKind;
    if ((kind == TypeKind::String) || (kind == TypeKind::Enum)) {
        mc->mValue.mStringValue = reinterpret_cast<char*>(SerializeAdjust(mc->mValue.mStringValue));
    }
}

void MetadataSerializer::SerializeMetaCoclass(
    /* [in] */ MetaCoclass* mc)
{
    mc->mName = reinterpret_cast<char*>(SerializeAdjust(mc->mName));
    mc->mNamespace = reinterpret_cast<char*>(SerializeAdjust(mc->mNamespace));
    mc->mFuncSafetySetting = reinterpret_cast<char*>(SerializeAdjust(mc->mFuncSafetySetting));
    mc->mStrContractBlock = reinterpret_cast<char*>(SerializeAdjust(mc->mStrContractBlock));
    mc->mInterfaceIndexes = reinterpret_cast<int*>(SerializeAdjust(mc->mInterfaceIndexes));

    for (int i = 0;  i < mc->mConstantNumber;  i++) {
        MetaConstant* mconst = mc->mConstants[i];
        SerializeMetaConstant(mconst);
        mc->mConstants[i] = reinterpret_cast<MetaConstant*>(SerializeAdjust(mconst));
    }
    mc->mConstants = reinterpret_cast<MetaConstant**>(SerializeAdjust(mc->mConstants));
}

void MetadataSerializer::SerializeMetaEnumeration(
    /* [in] */ MetaEnumeration* me)
{
    me->mName = reinterpret_cast<char*>(SerializeAdjust(me->mName));
    me->mNamespace = reinterpret_cast<char*>(SerializeAdjust(me->mNamespace));
    for (int i = 0;  i < me->mEnumeratorNumber;  i++) {
        MetaEnumerator* mr = me->mEnumerators[i];
        SerializeMetaEnumerator(mr);
        me->mEnumerators[i] = reinterpret_cast<MetaEnumerator*>(SerializeAdjust(mr));
    }
    me->mEnumerators = reinterpret_cast<MetaEnumerator**>(SerializeAdjust(me->mEnumerators));

    if (me->mProperties & TYPE_EXTERNAL) {
        char** externalPtr = reinterpret_cast<char**>(ALIGN((uintptr_t)me + sizeof(como::MetaEnumeration)));
        *externalPtr = reinterpret_cast<char*>(SerializeAdjust(*externalPtr));
    }
}

void MetadataSerializer::SerializeMetaEnumerator(
    /* [in] */ MetaEnumerator* me)
{
    me->mName = reinterpret_cast<char*>(SerializeAdjust(me->mName));
}

void MetadataSerializer::SerializeMetaInterface(
    /* [in] */ MetaInterface* mi)
{
    mi->mName = reinterpret_cast<char*>(SerializeAdjust(mi->mName));
    mi->mNamespace = reinterpret_cast<char*>(SerializeAdjust(mi->mNamespace));
    mi->mStrContractBlock = reinterpret_cast<char*>(SerializeAdjust(mi->mStrContractBlock));
    mi->mNestedInterfaceIndexes = reinterpret_cast<int*>(SerializeAdjust(mi->mNestedInterfaceIndexes));

    for (int i = 0;  i < mi->mConstantNumber;  i++) {
        MetaConstant* mc = mi->mConstants[i];
        SerializeMetaConstant(mc);
        mi->mConstants[i] = reinterpret_cast<MetaConstant*>(SerializeAdjust(mc));
    }
    mi->mConstants = reinterpret_cast<MetaConstant**>(SerializeAdjust(mi->mConstants));

    for (int i = 0;  i < mi->mMethodNumber;  i++) {
        MetaMethod* mm = mi->mMethods[i];
        SerializeMetaMethod(mm);
        mi->mMethods[i] = reinterpret_cast<MetaMethod*>(SerializeAdjust(mm));
    }
    mi->mMethods = reinterpret_cast<MetaMethod**>(SerializeAdjust(mi->mMethods));

    if (mi->mProperties & TYPE_EXTERNAL) {
        char** externalPtr = reinterpret_cast<char**>(ALIGN((uintptr_t)mi + sizeof(como::MetaInterface)));
        *externalPtr = reinterpret_cast<char*>(SerializeAdjust(*externalPtr));
    }
}

void MetadataSerializer::SerializeMetaMethod(
    /* [in] */ MetaMethod* mm)
{
    mm->mName = reinterpret_cast<char*>(SerializeAdjust(mm->mName));
    mm->mSignature = reinterpret_cast<char*>(SerializeAdjust(mm->mSignature));
    mm->mStrContractBlock = reinterpret_cast<char*>(SerializeAdjust(mm->mStrContractBlock));

    for (int i = 0;  i < mm->mParameterNumber;  i++) {
        MetaParameter* mp = mm->mParameters[i];
        SerializeMetaParameter(mp);
        mm->mParameters[i] = reinterpret_cast<MetaParameter*>(SerializeAdjust(mp));
    }
    mm->mParameters = reinterpret_cast<MetaParameter**>(SerializeAdjust(mm->mParameters));
}

void MetadataSerializer::SerializeMetaParameter(
    /* [in] */ MetaParameter* mp)
{
    mp->mName = reinterpret_cast<char*>(SerializeAdjust(mp->mName));
    if (mp->mProperties & PARAMETER_VALUE_DEFAULT) {
        if (-1 == mp->mTypeIndex) {
            // no type info; cannot relocate the default value payload
            return;
        }
        // The index is into the types of the component: one that is past the
        // end of them is not a type that can be asked about.
        if ((mp->mTypeIndex < 0) || (mp->mTypeIndex >= mComponent->mTypeNumber)) {
            if (mValid) {
                Logger_E("MetadataSerializer",
                          "Metadata names a type %d that is not one of the %d there are.",
                          mp->mTypeIndex, mComponent->mTypeNumber);
                mValid = false;
            }
            return;
        }
        MetaType* mt = mComponent->mTypes[mp->mTypeIndex];
        MetaValue* mv = reinterpret_cast<MetaValue*>(ALIGN((uintptr_t)mp + sizeof(MetaParameter)));
        SerializeMetaValue(mt, mv);
    }
}

void MetadataSerializer::SerializeMetaValue(
    /* [in] */ MetaType* mt,
    /* [in] */ MetaValue* mv)
{
    if ((mt->mKind == TypeKind::String) || (mt->mKind == TypeKind::Enum)) {
        mv->mStringValue = reinterpret_cast<char*>(SerializeAdjust(mv->mStringValue));
    }
}

void MetadataSerializer::SerializeMetaType(
    /* [in] */ MetaType* mt)
{
    if (mt->mProperties & TYPE_EXTERNAL) {
        char** externalPtr = reinterpret_cast<char**>(ALIGN((uintptr_t)mt + sizeof(como::MetaType)));
        *externalPtr = reinterpret_cast<char*>(SerializeAdjust(*externalPtr));
    }
}

ptrdiff_t MetadataSerializer::SerializeAdjust(
    /* [in] */ void* addr)
{
    return (addr != nullptr) ? reinterpret_cast<uintptr_t>(addr) - mBasePtr : 0;
}

void MetadataSerializer::Deserialize(
    /* [in] */ uintptr_t basePtr)
{
    mBasePtr = basePtr;
    MetaComponent* mc = reinterpret_cast<MetaComponent*>(mBasePtr);
    mComponent = mc;
    mMetadataSize = mc->mSize;
    mc->mName = reinterpret_cast<char*>(DeserializeAdjust(mc->mName));
    mc->mUri = reinterpret_cast<char*>(DeserializeAdjust(mc->mUri));
    mc->mStrContractBlock = reinterpret_cast<char*>(DeserializeAdjust(mc->mStrContractBlock));
    mc->mTypes = reinterpret_cast<MetaType**>(DeserializeAdjust(mc->mTypes, ArrayBytes(mc->mTypeNumber, sizeof(MetaType*))));
    if (! mValid) {
        return;
    }
    if ((mc->mTypeNumber > 0) && (nullptr == mc->mTypes)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mc->mTypeNumber;  i++) {
        mc->mTypes[i] = reinterpret_cast<MetaType*>(DeserializeAdjust(mc->mTypes[i], sizeof(MetaType)));
        if (! mValid) {
            return;
        }
        if (nullptr == mc->mTypes[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaType(mc->mTypes[i]);
        if (! mValid) {
            return;
        }
    }

    /**
     * What is asked of every type now that they are all of them here: the
     * chain of element types it is made of ends. It is asked here, while the
     * metadata is being taken in, for the same reason the chain of base
     * interfaces is: an array of itself is a name that is worked out by
     * working out its own name, and an element type that is the array itself
     * is an element type that is never reached - nowhere that walks it can
     * stop walking it.
     */
    for (int i = 0;  i < mc->mTypeNumber;  i++) {
        if (! TypeChainEnds(mc->mTypes[i], mc)) {
            return;
        }
    }

    mc->mGlobalNamespace = reinterpret_cast<MetaNamespace*>(DeserializeAdjust(mc->mGlobalNamespace, sizeof(MetaNamespace)));
    if (! mValid) {
        return;
    }
    DeserializeMetaNamespace(mc->mGlobalNamespace);
    if (! mValid) {
        return;
    }
    mc->mConstants = reinterpret_cast<MetaConstant**>(DeserializeAdjust(mc->mConstants, ArrayBytes(mc->mConstantNumber, sizeof(MetaConstant*))));
    if (! mValid) {
        return;
    }
    if ((mc->mConstantNumber > 0) && (nullptr == mc->mConstants)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mc->mConstantNumber;  i++) {
        mc->mConstants[i] = reinterpret_cast<MetaConstant*>(DeserializeAdjust(mc->mConstants[i], sizeof(MetaConstant)));
        if (! mValid) {
            return;
        }
        if (nullptr == mc->mConstants[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaConstant(mc->mConstants[i]);
        if (! mValid) {
            return;
        }
    }
    mc->mCoclasses = reinterpret_cast<MetaCoclass**>(DeserializeAdjust(mc->mCoclasses, ArrayBytes(mc->mCoclassNumber, sizeof(MetaCoclass*))));
    if (! mValid) {
        return;
    }
    if ((mc->mCoclassNumber > 0) && (nullptr == mc->mCoclasses)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mc->mCoclassNumber;  i++) {
        mc->mCoclasses[i] = reinterpret_cast<MetaCoclass*>(DeserializeAdjust(mc->mCoclasses[i], sizeof(MetaCoclass)));
        if (! mValid) {
            return;
        }
        if (nullptr == mc->mCoclasses[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaCoclass(mc->mCoclasses[i]);
        if (! mValid) {
            return;
        }
    }
    mc->mEnumerations = reinterpret_cast<MetaEnumeration**>(DeserializeAdjust(mc->mEnumerations, ArrayBytes(mc->mEnumerationNumber, sizeof(MetaEnumeration*))));
    if (! mValid) {
        return;
    }
    if ((mc->mEnumerationNumber > 0) && (nullptr == mc->mEnumerations)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mc->mEnumerationNumber;  i++) {
        mc->mEnumerations[i] = reinterpret_cast<MetaEnumeration*>(DeserializeAdjust(mc->mEnumerations[i], sizeof(MetaEnumeration)));
        if (! mValid) {
            return;
        }
        if (nullptr == mc->mEnumerations[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaEnumeration(mc->mEnumerations[i]);
        if (! mValid) {
            return;
        }
    }
    mc->mInterfaces = reinterpret_cast<MetaInterface**>(DeserializeAdjust(mc->mInterfaces, ArrayBytes(mc->mInterfaceNumber, sizeof(MetaInterface*))));
    if (! mValid) {
        return;
    }
    if ((mc->mInterfaceNumber > 0) && (nullptr == mc->mInterfaces)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mc->mInterfaceNumber;  i++) {
        mc->mInterfaces[i] = reinterpret_cast<MetaInterface*>(DeserializeAdjust(mc->mInterfaces[i], sizeof(MetaInterface)));
        if (! mValid) {
            return;
        }
        if (nullptr == mc->mInterfaces[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaInterface(mc->mInterfaces[i]);
        if (! mValid) {
            return;
        }
    }

    /**
     * What is asked of every interface now that they are all of them here:
     * the chain it is built on ends. It is asked here, while the metadata is
     * being taken in, because a chain that comes back to one of its own is
     * something the metadata says and not something that can be walked
     * around later: nowhere that walks it can stop walking it.
     */
    for (int i = 0;  i < mc->mInterfaceNumber;  i++) {
        if (! BaseInterfaceChainEnds(mc->mInterfaces[i], mc)) {
            return;
        }
    }

    mc->mStringPool = reinterpret_cast<char*>(DeserializeAdjust(mc->mStringPool));
}
void MetadataSerializer::DeserializeMetaNamespace(
    /* [in] */ MetaNamespace* mn)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mn) {
        return;
    }

    mn->mName = reinterpret_cast<char*>(DeserializeAdjust(mn->mName));
    mn->mNamespaces = reinterpret_cast<MetaNamespace**>(DeserializeAdjust(mn->mNamespaces, ArrayBytes(mn->mNamespaceNumber, sizeof(MetaNamespace*))));
    if (! mValid) {
        return;
    }
    if ((mn->mNamespaceNumber > 0) && (nullptr == mn->mNamespaces)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        mn->mNamespaces[i] = reinterpret_cast<MetaNamespace*>(DeserializeAdjust(mn->mNamespaces[i], sizeof(MetaNamespace)));
        if (! mValid) {
            return;
        }
        if (nullptr == mn->mNamespaces[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaNamespace(mn->mNamespaces[i]);
        if (! mValid) {
            return;
        }
    }
    mn->mConstantIndexes = reinterpret_cast<int*>(DeserializeAdjust(mn->mConstantIndexes));
    mn->mCoclassIndexes = reinterpret_cast<int*>(DeserializeAdjust(mn->mCoclassIndexes));
    mn->mEnumerationIndexes = reinterpret_cast<int*>(DeserializeAdjust(mn->mEnumerationIndexes));
    mn->mInterfaceIndexes = reinterpret_cast<int*>(DeserializeAdjust(mn->mInterfaceIndexes));
}
void MetadataSerializer::DeserializeMetaConstant(
    /* [in] */ MetaConstant* mc)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mc) return;

    mc->mName = reinterpret_cast<char*>(DeserializeAdjust(mc->mName));
    mc->mNamespace = reinterpret_cast<char*>(DeserializeAdjust(mc->mNamespace));
    if (mc->mTypeIndex != -1) {
        // The index is into the types of the component: one that is past the
        // end of them is not a type that can be asked about.
        if ((mc->mTypeIndex < 0) || (mc->mTypeIndex >= mComponent->mTypeNumber)) {
            if (mValid) {
                Logger_E("MetadataSerializer",
                          "Metadata names a type %d that is not one of the %d there are.",
                          mc->mTypeIndex, mComponent->mTypeNumber);
                mValid = false;
            }
            return;
        }
        TypeKind kind = mComponent->mTypes[mc->mTypeIndex]->mKind;
        if ((kind == TypeKind::String) || (kind == TypeKind::Enum)) {
            mc->mValue.mStringValue = reinterpret_cast<char*>(DeserializeAdjust(mc->mValue.mStringValue));
        }
    }
}
void MetadataSerializer::DeserializeMetaCoclass(
    /* [in] */ MetaCoclass* mc)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mc) return;

    mc->mName = reinterpret_cast<char*>(DeserializeAdjust(mc->mName));
    mc->mNamespace = reinterpret_cast<char*>(DeserializeAdjust(mc->mNamespace));
    mc->mFuncSafetySetting = reinterpret_cast<char*>(DeserializeAdjust(mc->mFuncSafetySetting));
    mc->mStrContractBlock = reinterpret_cast<char*>(DeserializeAdjust(mc->mStrContractBlock));
    mc->mInterfaceIndexes = reinterpret_cast<int*>(DeserializeAdjust(mc->mInterfaceIndexes));

    /**
     * Which interfaces this coclass implements is a list of numbers of
     * interfaces of this component, and the last of them is the interface of
     * its class object: they are followed as they stand, the first of them
     * while the coclass is being made.
     *
     * It is the last one that is taken, so a coclass that says it implements
     * none of them has no last one to take, and the number before the first
     * is what gets read instead. A coclass always has the interface of its
     * class object, so metadata that says otherwise is not describing one.
     */
    if (mc->mInterfaceNumber <= 0) {
        if (mValid) {
            Logger_E("MetadataSerializer", "Metadata says a coclass implements"
                     " %d interfaces: the last of them is the interface of its"
                     " class object, and there is none to take.",
                     mc->mInterfaceNumber);
            mValid = false;
        }
        return;
    }
    if (nullptr == mc->mInterfaceIndexes) {
        if (mValid) {
            Logger_E("MetadataSerializer", "Metadata says a coclass implements"
                     " %d interfaces and names none of them.",
                     mc->mInterfaceNumber);
            mValid = false;
        }
        return;
    }

    {
        for (int i = 0;  i < mc->mInterfaceNumber;  i++) {
            if (! NamesSomethingThereIs(mc->mInterfaceIndexes[i],
                        mComponent->mInterfaceNumber, "interface", false)) {
                return;
            }
        }
    }

    mc->mConstants = reinterpret_cast<MetaConstant**>(DeserializeAdjust(mc->mConstants, ArrayBytes(mc->mConstantNumber, sizeof(MetaConstant*))));
    if (! mValid) {
        return;
    }
    if ((mc->mConstantNumber > 0) && (nullptr == mc->mConstants)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mc->mConstantNumber;  i++) {
        mc->mConstants[i] = reinterpret_cast<MetaConstant*>(DeserializeAdjust(mc->mConstants[i], sizeof(MetaConstant)));
        if (! mValid) {
            return;
        }
        if (nullptr == mc->mConstants[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaConstant(mc->mConstants[i]);
        if (! mValid) {
            return;
        }
    }
}
void MetadataSerializer::DeserializeMetaEnumeration(
    /* [in] */ MetaEnumeration* me)
{
    if (! mValid) {
        return;
    }
    if (nullptr == me) return;

    me->mName = reinterpret_cast<char*>(DeserializeAdjust(me->mName));
    me->mNamespace = reinterpret_cast<char*>(DeserializeAdjust(me->mNamespace));
    me->mEnumerators = reinterpret_cast<MetaEnumerator**>(DeserializeAdjust(me->mEnumerators, ArrayBytes(me->mEnumeratorNumber, sizeof(MetaEnumerator*))));
    if (! mValid) {
        return;
    }
    if ((me->mEnumeratorNumber > 0) && (nullptr == me->mEnumerators)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < me->mEnumeratorNumber;  i++) {
        me->mEnumerators[i] = reinterpret_cast<MetaEnumerator*>(DeserializeAdjust(me->mEnumerators[i], sizeof(MetaEnumerator)));
        if (! mValid) {
            return;
        }
        if (nullptr == me->mEnumerators[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaEnumerator(me->mEnumerators[i]);
        if (! mValid) {
            return;
        }
    }
    if (me->mProperties & TYPE_EXTERNAL) {
        char** externalPtr = reinterpret_cast<char**>(ALIGN((uintptr_t)me + sizeof(como::MetaEnumeration)));
        *externalPtr = reinterpret_cast<char*>(DeserializeAdjust(*externalPtr));
    }
}
void MetadataSerializer::DeserializeMetaEnumerator(
    /* [in] */ MetaEnumerator* mr)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mr) {
        return;
    }

    mr->mName = reinterpret_cast<char*>(DeserializeAdjust(mr->mName));
}
void MetadataSerializer::DeserializeMetaInterface(
    /* [in] */ MetaInterface* mi)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mi) return;

    /**
     * Which interface this one is built on, and which one it is inside, are
     * numbers of interfaces of this component, and they are followed as they
     * stand by whoever asks how many methods there are: -1 is how the
     * metadata writes "there is none".
     */
    (void)NamesSomethingThereIs(mi->mBaseInterfaceIndex,
                        mComponent->mInterfaceNumber, "interface", true);
    (void)NamesSomethingThereIs(mi->mOuterInterfaceIndex,
                        mComponent->mInterfaceNumber, "interface", true);
    if (! mValid) {
        return;
    }

    mi->mName = reinterpret_cast<char*>(DeserializeAdjust(mi->mName));
    mi->mNamespace = reinterpret_cast<char*>(DeserializeAdjust(mi->mNamespace));
    mi->mStrContractBlock = reinterpret_cast<char*>(DeserializeAdjust(mi->mStrContractBlock));
    mi->mNestedInterfaceIndexes = reinterpret_cast<int*>(DeserializeAdjust(mi->mNestedInterfaceIndexes));
    mi->mConstants = reinterpret_cast<MetaConstant**>(DeserializeAdjust(mi->mConstants, ArrayBytes(mi->mConstantNumber, sizeof(MetaConstant*))));
    if (! mValid) {
        return;
    }
    if ((mi->mConstantNumber > 0) && (nullptr == mi->mConstants)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mi->mConstantNumber;  i++) {
        mi->mConstants[i] = reinterpret_cast<MetaConstant*>(DeserializeAdjust(mi->mConstants[i], sizeof(MetaConstant)));
        if (! mValid) {
            return;
        }
        if (nullptr == mi->mConstants[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaConstant(mi->mConstants[i]);
        if (! mValid) {
            return;
        }
    }
    mi->mMethods = reinterpret_cast<MetaMethod**>(DeserializeAdjust(mi->mMethods, ArrayBytes(mi->mMethodNumber, sizeof(MetaMethod*))));
    if (! mValid) {
        return;
    }
    if ((mi->mMethodNumber > 0) && (nullptr == mi->mMethods)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mi->mMethodNumber;  i++) {
        mi->mMethods[i] = reinterpret_cast<MetaMethod*>(DeserializeAdjust(mi->mMethods[i], sizeof(MetaMethod)));
        if (! mValid) {
            return;
        }
        if (nullptr == mi->mMethods[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaMethod(mi->mMethods[i]);
        if (! mValid) {
            return;
        }
    }
    if (mi->mProperties & TYPE_EXTERNAL) {
        char** externalPtr = reinterpret_cast<char**>(ALIGN((uintptr_t)mi + sizeof(como::MetaInterface)));
        *externalPtr = reinterpret_cast<char*>(DeserializeAdjust(*externalPtr));
    }
}
void MetadataSerializer::DeserializeMetaMethod(
    /* [in] */ MetaMethod* mm)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mm) return;

    mm->mName = reinterpret_cast<char*>(DeserializeAdjust(mm->mName));
    mm->mSignature = reinterpret_cast<char*>(DeserializeAdjust(mm->mSignature));
    mm->mStrContractBlock = reinterpret_cast<char*>(DeserializeAdjust(mm->mStrContractBlock));

    /**
     * Which of the types of the component this method returns, followed as it
     * stands while the method is being made. -1 is a method that returns an
     * ECode, or one of an interface the runtime itself owns.
     */
    if (! NamesSomethingThereIs(mm->mReturnTypeIndex, mComponent->mTypeNumber,
                                                        "type", true)) {
        return;
    }
    mm->mParameters = reinterpret_cast<MetaParameter**>(DeserializeAdjust(mm->mParameters, ArrayBytes(mm->mParameterNumber, sizeof(MetaParameter*))));
    if (! mValid) {
        return;
    }
    if ((mm->mParameterNumber > 0) && (nullptr == mm->mParameters)) {
        mValid = false;
        return;
    }
    for (int i = 0;  i < mm->mParameterNumber;  i++) {
        mm->mParameters[i] = reinterpret_cast<MetaParameter*>(DeserializeAdjust(mm->mParameters[i], sizeof(MetaParameter)));
        if (! mValid) {
            return;
        }
        if (nullptr == mm->mParameters[i]) {
            mValid = false;
            return;
        }
        DeserializeMetaParameter(mm->mParameters[i]);
        if (! mValid) {
            return;
        }
    }
}
void MetadataSerializer::DeserializeMetaParameter(
    /* [in] */ MetaParameter* mp)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mp) {
        return;
    }

    mp->mName = reinterpret_cast<char*>(DeserializeAdjust(mp->mName));

    /**
     * Which of the types of the component this parameter is: it is followed
     * as it stands by whoever asks the parameter what it is, and it is asked
     * about here whether or not the parameter carries a default value - the
     * value only decides whether there is a payload to relocate. -1 is a
     * parameter of an interface the runtime itself owns, which has no type
     * here at all.
     */
    if (! NamesSomethingThereIs(mp->mTypeIndex, mComponent->mTypeNumber,
                                                        "type", true)) {
        return;
    }

    if (mp->mProperties & PARAMETER_VALUE_DEFAULT) {
        if (-1 == mp->mTypeIndex) {
            // no type info; cannot relocate the default value payload
            return;
        }
        // The index is into the types of the component: one that is past the
        // end of them is not a type that can be asked about.
        if ((mp->mTypeIndex < 0) || (mp->mTypeIndex >= mComponent->mTypeNumber)) {
            if (mValid) {
                Logger_E("MetadataSerializer",
                          "Metadata names a type %d that is not one of the %d there are.",
                          mp->mTypeIndex, mComponent->mTypeNumber);
                mValid = false;
            }
            return;
        }
        MetaType* mt = mComponent->mTypes[mp->mTypeIndex];
        MetaValue* mv = reinterpret_cast<MetaValue*>(ALIGN((uintptr_t)mp + sizeof(MetaParameter)));
        DeserializeMetaValue(mt, mv);
        if (! mValid) {
            return;
        }
    }
}
void MetadataSerializer::DeserializeMetaValue(
    /* [in] */ MetaType* mt,
    /* [in] */ MetaValue* mv)
{
    if (! mValid) {
        return;
    }
    if ((mt->mKind == TypeKind::String) || (mt->mKind == TypeKind::Enum)) {
        mv->mStringValue = reinterpret_cast<char*>(DeserializeAdjust(mv->mStringValue));
    }
}
void MetadataSerializer::DeserializeMetaType(
    /* [in] */ MetaType* mt)
{
    if (! mValid) {
        return;
    }
    if (nullptr == mt) {
        return;
    }

    /**
     * The number a type carries is which of the things described here it is
     * made of - the enumeration, the type of the elements, the interface -
     * and it is followed as it stands by whoever asks the type what its name
     * is. For a kind that is not made of another thing, the number means
     * nothing at all and is left alone.
     */
    switch (mt->mKind) {
        case TypeKind::Array:
            (void)NamesSomethingThereIs(mt->mIndex, mComponent->mTypeNumber,
                                                            "type", false);
            break;
        case TypeKind::Enum:
            (void)NamesSomethingThereIs(mt->mIndex,
                            mComponent->mEnumerationNumber, "enumeration",
                                                                    false);
            break;
        case TypeKind::Interface:
            (void)NamesSomethingThereIs(mt->mIndex,
                        mComponent->mInterfaceNumber, "interface", false);
            break;
        default:
            break;
    }
    if (! mValid) {
        return;
    }

    if (! (mt->mProperties & TYPE_EXTERNAL)) {
        return;
    }
    uintptr_t addr = ALIGN((uintptr_t)mt + sizeof(como::MetaType));
    /**
     * The name of the module the type lives in is meant to follow the MetaType
     * (see MetaType in Component.h), and the offset that is kept there is
     * turned into a pointer here, like every other offset in the metadata.
     *
     * The metadata is not always long enough for the name of the last type of a
     * component: the MetaType can be the thing that ends the block, and the
     * offset runs past it. The block is allocated with one pointer of slack,
     * zeroed, so reading the offset stays inside the block, and what is read is
     * the offset the metadata does carry - which is what it has always read as.
     */
    if (addr + sizeof(char*) > mBasePtr + mMetadataSize) {
        Logger_D("MetadataSerializer", "The name of the module the type lives "
                  "in runs past the end of the metadata.");
    }
    char** externalPtr = reinterpret_cast<char**>(addr);
    *externalPtr = reinterpret_cast<char*>(DeserializeAdjust(*externalPtr));
}
uintptr_t MetadataSerializer::DeserializeAdjust(
    /* [in] */ void* addr)
{
    /**
     * A text in the block: a name of characters, which may stand anywhere, so
     * this one asks nothing of the alignment (see the other overload, which
     * reaches a structure or an array of pointers). The answer is the same
     * one it gives for a byte: the place, if it is inside the block.
     */
    if (addr == nullptr) {
        return 0;
    }
    size_t room = mMetadataSize + sizeof(char*);
    ptrdiff_t off = reinterpret_cast<ptrdiff_t>(addr);
    if ((off < 0) || ((size_t)off > room)) {
        if (mValid) {
            Logger_E("MetadataSerializer",
                      "Metadata is not the size it says: an offset of %td is past "
                      "the %zu bytes there are.", off, mMetadataSize);
            mValid = false;
        }
        return 0;
    }
    return static_cast<uintptr_t>(off) + mBasePtr;
}
uintptr_t MetadataSerializer::DeserializeAdjust(
    /* [in] */ void* addr,
    /* [in] */ size_t size)
{
    if (addr == nullptr) {
        return 0;
    }
    // One pointer more than the metadata is long is handed out for it, and
    // zeroed: the name of the module an external type lives in can run past
    // the end of the block, and reading it has to stay inside what was
    // allocated for it.
    size_t room = mMetadataSize + sizeof(char*);
    ptrdiff_t off = reinterpret_cast<ptrdiff_t>(addr);
    if ((off < 0) || ((size_t)off > room) || (size > room - (size_t)off)) {
        if (mValid) {
            Logger_E("MetadataSerializer",
                      "Metadata is not the size it says: an offset of %td, %zu bytes of it, "
                      "is past the %zu bytes there are.", off, size, mMetadataSize);
            mValid = false;
        }
        return 0;
    }

    /**
     * What is reached through this one is a structure or an array of pointers,
     * and both are read through a pointer of their own type. The place they
     * stand at is a number taken from the block itself, so metadata that has
     * been changed can name a place where such a thing may not stand - and
     * reading one there is undefined behaviour on the architectures that mind
     * the alignment (B317). A byte offset that is not a multiple of the width
     * of a pointer is not the start of either, and the block is refused rather
     * than read. (A text is put together through the other overload, which
     * asks for no alignment: a name of characters may stand anywhere.)
     */
    uintptr_t adjusted = static_cast<uintptr_t>(off) + mBasePtr;
    if (0 != (adjusted & (alignof(void*) - 1))) {
        if (mValid) {
            Logger_E("MetadataSerializer",
                      "Metadata names a place %lu that is not where a structure may stand.",
                      (unsigned long)off);
            mValid = false;
        }
        return 0;
    }
    return adjusted;
}
size_t MetadataSerializer::ArrayBytes(
    /* [in] */ int count,
    /* [in] */ size_t element)
{
    if (count < 0) {
        mValid = false;
        return 0;
    }
    return (size_t)count * element;
}

bool MetadataSerializer::BaseInterfaceChainEnds(
    /* [in] */ MetaInterface* mi,
    /* [in] */ MetaComponent* mc)
{
    MetaInterface* at = mi;

    /**
     * One more step than there are interfaces: a chain of that many of them
     * that are all different from each other is a chain that is not there.
     */
    for (int step = 0;  step <= mc->mInterfaceNumber;  step++) {
        if (-1 == at->mBaseInterfaceIndex) {
            return true;
        }
        at = mc->mInterfaces[at->mBaseInterfaceIndex];
    }

    if (mValid) {
        Logger_E("MetadataSerializer",
                  "Metadata builds the interface \"%s::%s\" on an interface"
                  " that is built on it: the chain of interfaces it is built"
                  " on comes back to one of its own.",
                  mi->mNamespace, mi->mName);
        mValid = false;
    }
    return false;
}

bool MetadataSerializer::TypeChainEnds(
    /* [in] */ MetaType* mt,
    /* [in] */ MetaComponent* mc)
{
    MetaType* at = mt;

    /**
     * One more step than there are types: a chain of that many of them that
     * are all different from each other is a chain that is not there. Only an
     * array names another type, and the number it carries is the element
     * type; a number of nothing is an array of nothing in particular, which
     * is where the walk stops.
     */
    for (int step = 0;  step <= mc->mTypeNumber;  step++) {
        if (TypeKind::Array != at->mKind) {
            return true;
        }
        if (at->mIndex <= 0) {
            return true;
        }
        at = mc->mTypes[at->mIndex];
    }

    if (mValid) {
        Logger_E("MetadataSerializer",
                  "Metadata makes a type of kind %d an array of the type %d of"
                  " the same component, and the chain of element types that"
                  " starts there comes back to one of its own.",
                  mt->mKind, mt->mIndex);
        mValid = false;
    }
    return false;
}

bool MetadataSerializer::NamesSomethingThereIs(
    /* [in] */ int index,
    /* [in] */ int number,
    /* [in] */ const char* what,
    /* [in] */ bool noneIsAllowed)
{
    if ((noneIsAllowed && (-1 == index)) ||
                                ((index >= 0) && (index < number))) {
        return true;
    }

    if (mValid) {
        Logger_E("MetadataSerializer",
                  "Metadata names the %s %d, which is not one of the %d there"
                  " are.", what, index, number);
        mValid = false;
    }
    return false;
}
bool MetadataSerializer::IsValid() const
{
    return mValid;
}
} // namespace como
