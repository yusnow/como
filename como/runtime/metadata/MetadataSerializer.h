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

#ifndef __COMO_METADATA_METADATASERIALIZER_H__
#define __COMO_METADATA_METADATASERIALIZER_H__

#include "Component.h"
#include <stddef.h>
#include <stdint.h>

namespace como {

class MetadataSerializer
{
public:
    MetadataSerializer() = default;

    MetadataSerializer(
        /* [in] */ MetaComponent* mc);

    void Serialize();

    void Deserialize(
        /* [in] */ uintptr_t basePtr);

    // Whether what was deserialized stayed inside the metadata: false when an
    // offset in it, or a count in it, is past the end.
    bool IsValid() const;

    inline uintptr_t GetSerializedMetadata();

    inline size_t GetSize();

private:
    void SerializeMetaNamespace(
        /* [in] */ MetaNamespace* mn);

    void SerializeMetaConstant(
        /* [in] */ MetaConstant* mc);

    void SerializeMetaCoclass(
        /* [in] */ MetaCoclass* mc);

    void SerializeMetaEnumeration(
        /* [in] */ MetaEnumeration* me);

    void SerializeMetaEnumerator(
        /* [in] */ MetaEnumerator* me);

    void SerializeMetaInterface(
        /* [in] */ MetaInterface* mi);

    void SerializeMetaMethod(
        /* [in] */ MetaMethod* mm);

    void SerializeMetaParameter(
        /* [in] */ MetaParameter* mp);

    void SerializeMetaValue(
        /* [in] */ MetaType* mt,
        /* [in] */ MetaValue* mv);

    void SerializeMetaType(
        /* [in] */ MetaType* mt);

    ptrdiff_t SerializeAdjust(
        /* [in] */ void* addr);

    void DeserializeMetaNamespace(
        /* [in] */ MetaNamespace* mn);

    void DeserializeMetaConstant(
        /* [in] */ MetaConstant* mc);

    void DeserializeMetaCoclass(
        /* [in] */ MetaCoclass* mc);

    void DeserializeMetaEnumeration(
        /* [in] */ MetaEnumeration* me);

    void DeserializeMetaEnumerator(
        /* [in] */ MetaEnumerator* mr);

    void DeserializeMetaInterface(
        /* [in] */ MetaInterface* mi);

    void DeserializeMetaMethod(
        /* [in] */ MetaMethod* mm);

    void DeserializeMetaParameter(
        /* [in] */ MetaParameter* mp);

    void DeserializeMetaValue(
        /* [in] */ MetaType* mt,
        /* [in] */ MetaValue* mv);

    void DeserializeMetaType(
        /* [in] */ MetaType* mt);

    uintptr_t DeserializeAdjust(
        /* [in] */ void* addr);

    // The same, but also asking that what the offset points at, `size` bytes
    // of it, is inside the metadata: metadata that has been changed, or that
    // is not metadata at all, carries offsets that run past the end, and
    // turning one of those into a pointer reads past the block.
    uintptr_t DeserializeAdjust(
        /* [in] */ void* addr,
        /* [in] */ size_t size);

    // How much room an array of `count` elements takes; a count that cannot
    // be, for the metadata as long as it is, marks the metadata as not one.
    size_t ArrayBytes(
        /* [in] */ int count,
        /* [in] */ size_t element);

    /**
     * Whether a number in the metadata is one of the things it is a number
     * of.
     *
     * Offsets and counts are asked about as they are turned into pointers,
     * but a number that says which of the things described here a thing is
     * is followed as it stands, and one that names nothing is a read of
     * whatever stands where that thing would have been - which is outside
     * everything that was handed over. Such a number is what a component
     * that was changed, or that is not one, looks like, and it is asked
     * about here, once, instead of at every place it is followed.
     *
     * A number of -1 is allowed when the caller says so: it is how the
     * metadata writes "there is none".
     */
    bool NamesSomethingThereIs(
        /* [in] */ int index,
        /* [in] */ int number,
        /* [in] */ const char* what,
        /* [in] */ bool noneIsAllowed);

    /**
     * Whether the chain of interfaces mi is built on ends: it ends at an
     * interface that is built on nothing, and it does not end when it comes
     * back to an interface it has stood at before - an interface that is its
     * own base, or the base of a base of itself.
     *
     * Every number in the chain is one of the interfaces of this component -
     * that is what NamesSomethingThereIs asks before this is called - and a
     * chain of interfaces that are all of them different from each other is
     * not longer than there are interfaces: one that has not ended by then
     * has come back to one of its own. A chain that does not end cannot be
     * walked: what asks how many methods an interface has, or which
     * interface it is built on, asks the interface before it, and asking the
     * interface before an interface that is its own base is asking for that
     * interface.
     */
    bool BaseInterfaceChainEnds(
        /* [in] */ MetaInterface* mi,
        /* [in] */ MetaComponent* mc);

    /**
     * Answers whether the chain of element types a type is made of ends.
     *
     * Only an array is made of another type, and the number it carries is
     * which type that is. A number that is one of this component's - that is
     * what NamesSomethingThereIs asks before this is called - can still name
     * the array itself, or one further up the chain: a chain of arrays that
     * are all of them different from each other is not longer than there are
     * types, so one that has not ended by then has come back to one of its
     * own. What walks it and cannot stop walking it takes the process with it:
     * an array of itself is a name that is worked out by working out its own
     * name, and the element type of an array of itself is an array of itself.
     */
    bool TypeChainEnds(
        /* [in] */ MetaType* mt,
        /* [in] */ MetaComponent* mc);

private:
    MetaComponent* mComponent = nullptr;
    uintptr_t mBasePtr = 0;
    size_t mMetadataSize = 0;
    bool mValid = true;
};

uintptr_t MetadataSerializer::GetSerializedMetadata()
{
    return mBasePtr;
}

size_t MetadataSerializer::GetSize()
{
    return mMetadataSize;
}

} // namespace como

#endif // __COMO_METADATA_METADATASERIALIZER_H__
