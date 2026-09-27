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

#include "comouuid.h"
#include "comotypes.h"

namespace como {

COM_PUBLIC extern const UUID UUID_ZERO =
        {0x00000000,0x0000,0x0000,0x0000,{0x00,0x00,0x00,0x00,0x00,0x00}};

String DumpUUID(
    /* [in] */ const UUID& id)
{
    String uuidStr = String::Format("%08x-%04x-%04x-%04x-%02x%02x%02x%02x%02x%02x",
            id.mData1, id.mData2, id.mData3, id.mData4,
            id.mData5[0], id.mData5[1], id.mData5[2], id.mData5[3], id.mData5[4], id.mData5[5]);
    return uuidStr;
}

Long HashUUID(
    /* [in] */ const UUID& key)
{
    /**
     * Take the lower 8 bytes (a Long) of UUID
     *
     * struct UUID
     * {
     *     unsigned int        mData1;
     *     unsigned short      mData2;
     *     unsigned short      mData3;
     *     unsigned short      mData4;      2 bytes
     *     unsigned char       mData5[6];   6 bytes
     * };
     *
     * Those eight used to be read by pointing a Long* at mData4, and a UUID is
     * not aligned the way a Long has to be: it is built out of an int, shorts
     * and bytes, so its alignment is 4, and mData4 stands eight bytes into it -
     * which is eight-aligned only where the UUID itself happens to begin on an
     * eight byte boundary. Where it does not, that read asks for a long out of
     * a misaligned address, and it asks as well for an unsigned short and six
     * unsigned chars to be a Long, which is not a thing any of them is.
     *
     * memcpy asks for the eight bytes and for nothing else, and comes out with
     * the same eight, in the order they stand in.
     */
    Long hash;
    memcpy(&hash, &key.mData4, sizeof(hash));
    return hash;

// old algorithm
#if 0
    // BKDR Hash Function
    int seed = 31; // 31 131 1313 13131 131313 etc..
    unsigned int hash = 0;

    const char* string = reinterpret_cast<const char*>(&key);
    for (int i = 0; i < sizeof(UUID); i++) {
        hash = hash * seed + string[i];
    }
    return (hash & 0x7FFFFFFF);
#endif
}

CoclassID CloneCoclassID(
    /* [in] */ const CoclassID& kid)
{
    CoclassID value;

    value = kid;
    if (kid.mCid != nullptr) {
        value.mCid = (const ComponentID*)malloc(sizeof(ComponentID));
        if (value.mCid != nullptr) {
            *const_cast<ComponentID*>(value.mCid) = CloneComponentID(*kid.mCid);
        }
    }

    return value;
}

InterfaceID CloneInterfaceID(
    /* [in] */ const InterfaceID& iid)
{
    InterfaceID value;

    value = iid;
    if (iid.mCid != nullptr) {
        value.mCid = (const ComponentID*)malloc(sizeof(ComponentID));
        if (value.mCid != nullptr) {
            *const_cast<ComponentID*>(value.mCid) = CloneComponentID(*iid.mCid);
        }
    }

    return value;
}

ComponentID CloneComponentID(
    /* [in] */ const ComponentID& cid)
{
    ComponentID value;

    value = cid;
    if (cid.mUri != nullptr) {
        value.mUri = strdup(cid.mUri);
    }

    return value;
}

void ReleaseCoclassID(
    /* [in] */ const CoclassID& kid)
{
    ComponentID* cid = const_cast<ComponentID*>(kid.mCid);
    if (cid != nullptr) {
        if (cid->mUri != nullptr) {
            free(const_cast<char*>(cid->mUri));
        }
        free(const_cast<ComponentID*>(cid));
        const_cast<CoclassID*>(&kid)->mCid = nullptr;
    }
}

void ReleaseInterfaceID(
    /* [in] */ const InterfaceID& iid)
{
    ComponentID* cid = const_cast<ComponentID*>(iid.mCid);
    if (cid != nullptr) {
        if (cid->mUri != nullptr) {
            free(const_cast<char*>(cid->mUri));
        }
        free(const_cast<ComponentID*>(cid));
        const_cast<InterfaceID*>(&iid)->mCid = nullptr;
    }
}

void ReleaseComponentID(
    /* [in] */ const ComponentID& cid)
{
    if (cid.mUri != nullptr) {
        free(const_cast<char*>(cid.mUri));
        const_cast<ComponentID*>(&cid)->mUri = nullptr;
    }
}

} // namespace como
