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

//=========================================================================
// Copyright (C) 2012 The Elastos Open Source Project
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

#ifndef __COMO_CSTUB_H__
#define __COMO_CSTUB_H__

#include "reflection/comoreflapi.h"
#include "type/comoarray.h"
#include "util/comoobj.h"

namespace como {

class CStub;

class InterfaceStub
{
public:
    Integer AddRef(
        /* [in] */ HANDLE id = 0);

    Integer Release(
        /* [in] */ HANDLE id = 0);

    ECode Invoke(
        /* [in] */ IParcel* argParcel,
        /* [out] */ AutoPtr<IParcel>& resParcel);

private:
    ECode UnmarshalArguments(
        /* [in] */ IMetaMethod* method,
        /* [in] */ IParcel* argParcel,
        /* [out] */ AutoPtr<IArgumentList>& argList);

    ECode MarshalResults(
        /* [in] */ IMetaMethod* method,
        /* [in] */ IArgumentList* argList,
        /* [out] */ AutoPtr<IParcel>& resParcel);

private:
    friend class CStub;

    InterfaceID     mIid;
    IMetaInterface *mTargetMetadata;
    IInterface     *mObject;
    CStub          *mOwner;

    /**
     * What this stub's object answers about itself: which coclass it is an
     * object of. Asked for once here, when the stub is made, because it is
     * told about every call this stub makes and it never changes - and
     * because asking the coclass for its name and its namespace and putting
     * the two back together, before every one of those calls, costs more
     * than most of what the rest of a call costs.
     */
    String          mTargetInfo;

    /**
     * The methods of the interface this stub stands for: how many there are,
     * and what each one is. Asked for once here, when the stub is made,
     * because what a method is does not change and every call used to ask the
     * metadata again for the one it was about - two virtual calls into the
     * interface's metadata, a look at whether its list of methods is whole
     * yet, and two writes to the method's own reference count, on every
     * single request this stub ever took.
     *
     * What is kept is what the metadata keeps: a pointer to each method, and
     * nothing of its own. The stub holds no count on them, which is what it
     * already does with the interface itself (mTargetMetadata) - the two are
     * given out by the same hand and are taken back by it.
     */
    Integer             mMethodNumber;
    Array<IMetaMethod*> mMethods;
};

extern const CoclassID CID_CStub;

COCLASS_ID(52068014-e347-453f-87a9-0becfb69d8ed)
class CStub
    : public Object
    , public IStub
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    /**
     * What a stub is made of, one InterfaceStub for every interface of the
     * object it stands for, is asked for in CreateObject() and is nobody's to
     * give back but its own: InterfaceStub counts no references - its AddRef()
     * and Release() answer 1 and let go of nothing - so the array that holds
     * them going away is not enough, and a stub that is destroyed leaves one
     * behind for every interface unless this takes them.
     *
     * An object that is handed out by a remote call makes a stub of its own,
     * so a service that hands one out per call grows by these for as long as
     * it runs.
     */
    ~CStub();

    void OnLastStrongRef(
        /* [in] */ const void* id) override;

    ECode Match(
        /* [in] */ IInterfacePack* ipack,
        /* [out] */ Boolean& matched) override;

    ECode Invoke(
        /* [in] */ IParcel* argParcel,
        /* [out] */ AutoPtr<IParcel>& resParcel) override;

    AutoPtr<IObject> GetTarget();

    AutoPtr<IRPCChannel> GetChannel();

    CoclassID GetTargetCoclassID();

    static ECode CreateObject(
        /* [in] */ IInterface* object,
        /* [in] */ IRPCChannel* channel,
        /* [out] */ AutoPtr<IStub>& stub);

    inline static CStub* From(
        /* [in] */ IStub* istub);

    bool mMonitorInvokeMethod;

private:
    friend class InterfaceStub;

    AutoPtr<IObject>      mTarget;
    CoclassID             mCid;
    IMetaCoclass         *mTargetMetadata;
    Array<InterfaceStub*> mInterfaces;
    AutoPtr<IRPCChannel>  mChannel;
};

CStub* CStub::From(
    /* [in] */ IStub* istub)
{
    return static_cast<CStub*>(istub);
}

} // namespace como

#endif // __COMO_CSTUB_H__
