//=========================================================================
// Copyright (C) 2021 The C++ Component Model(COMO) Open Source Project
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

//
// when building environment has $ENV{COMO_FUNCTION_SAFETY}, it will define
// -DCOMO_FUNCTION_SAFETY=$ENV{COMO_FUNCTION_SAFETY}

#ifdef COMO_FUNCTION_SAFETY
#endif

#include <time.h>
#include <vector>
#include <algorithm>
#include <pthread.h>
#include "comoobj.h"
#include "comoapi.h"
#include "comolog.h"
#include "mistring.h"
#include "ini.h"
#include "ComoFunctionSafetyObject.h"

using namespace std;

namespace como {

static pthread_mutex_t funSafetyLock;

class SoelfComoFunctionSafetyObject
{
public:
    SoelfComoFunctionSafetyObject();
    ~SoelfComoFunctionSafetyObject();
};
static SoelfComoFunctionSafetyObject soelfComoFunctionSafetyObject;

// define an instance of CFSO_VECTOR, Class Function Safety Object management VECTOR
// All the objects for overdue management are in this variable
static CFSO_VECTOR objsLifeCycleExpires;

//
// class SoelfComoFunctionSafetyObject
//
SoelfComoFunctionSafetyObject::SoelfComoFunctionSafetyObject()
{
    pthread_mutex_init(&funSafetyLock, nullptr);
}

SoelfComoFunctionSafetyObject::~SoelfComoFunctionSafetyObject()
{
    pthread_mutex_destroy(&funSafetyLock);
}

//
// class ComoFunctionSafetyObject
//
ComoFunctionSafetyObject::ComoFunctionSafetyObject()
    : mIsValid(0)
    , mChecksum(0)
    , mExpires(0)
{}

static int handler(void* user, const char* section, const char* name, const char* value)
{
    if (/*strcmp(section, "") == 0 && */strcmp(name, "expires") == 0) {
        (*(Long*)user) = atol(value);
    }

    return 1;
}

ECode ComoFunctionSafetyObject::AfterConstruction()
{
    AutoPtr<IMetaCoclass> klass;
    FAIL_RETURN(IObject::Probe(this)->GetCoclass(klass));

    String funcSafetySetting;
    FAIL_RETURN(klass->GetFuncSafetySetting(funcSafetySetting));

    if (funcSafetySetting.IsEmpty()) {
        mExpires = CFSO_ExpireVALID;
    }
    else {
        // parse funcSafetySetting
        if (ini_parse_string(funcSafetySetting.string(), handler, &mExpires) < 0) {
            mExpires = CFSO_ExpireVALID;
        }
    }

    (void)clock_gettime(CLOCK_MONOTONIC, &mLastModifiedTime);

    /**
     * Only what has an expiry is kept in the list: a pointer that is kept
     * there is one that is looked for when this object is gone, so what is
     * put in it has to be what is taken out of it - and an object whose
     * mExpires is none is never taken out, its destructor asking no more
     * than that. Putting such an one in leaves a pointer to a dead object
     * behind for good, and that is what every object of no setting used to
     * do, none of them being of any other kind.
     */
    if (mExpires <= 0) {
        return NOERROR;
    }

    (void)pthread_mutex_lock(&funSafetyLock);
    if (objsLifeCycleExpires.cfso_push(this) < 0) {
        pthread_mutex_unlock(&funSafetyLock);
        Logger::E("ComoFunctionSafetyObject", "Construct Object error");
        return E_OUT_OF_MEMORY_ERROR;
    }
    pthread_mutex_unlock(&funSafetyLock);

    return NOERROR;
}

ComoFunctionSafetyObject::~ComoFunctionSafetyObject()
{
    if (mExpires > 0) {
        (void)pthread_mutex_lock(&funSafetyLock);
        int index = objsLifeCycleExpires.cfso_find(this);
        if (index >= 0) {
            (void)objsLifeCycleExpires.cfso_del(index);
        }
        else {
            Logger::E("ComoFunctionSafetyObject", "lost object: %lx", this);
        }
        (void)pthread_mutex_unlock(&funSafetyLock);
    }
}

Long ComoFunctionSafetyObject::GetExpires()
{
    return mExpires;
}

ECode ComoFunctionSafetyObject::SetExpires(
    /* [out] */ Long expires)
{
    /**
     * The list is one every object of an expiry is put in and taken out of,
     * whoever the thread is that does it, so it is walked under the same
     * lock as in AfterConstruction and in the destructor - an object being
     * born on one thread while another is putting itself in used to be two
     * of them writing the same slots.
     *
     * And what it is asked to be is what decides whether it belongs in the
     * list: asked for no expiry, it is taken out, which is the other half
     * of the destructor's question.
     */
    (void)pthread_mutex_lock(&funSafetyLock);

    mExpires = expires;

    int index = objsLifeCycleExpires.cfso_find(this);
    if (expires <= 0) {
        if (index >= 0) {
            (void)objsLifeCycleExpires.cfso_del(index);
        }
    }
    else if (index < 0) {
        if (objsLifeCycleExpires.cfso_push(this) < 0) {
            pthread_mutex_unlock(&funSafetyLock);
            Logger::E("ComoFunctionSafetyObject", "SetExpires error");
            return E_OUT_OF_MEMORY_ERROR;
        }
    }
    pthread_mutex_unlock(&funSafetyLock);

    return NOERROR;
}

ECode ComoFunctionSafetyObject::SetLastModifiedInfo()
{
    (void)clock_gettime(CLOCK_MONOTONIC, &mLastModifiedTime);

    return NOERROR;
}

/**
 * default function for checking ComoFunctionSafetyObject
 */
ECode ComoFunctionSafetyObject::IsValid(
    /* [out] */ Integer& isValid)
{
    struct timespec time;
    (void)clock_gettime(CLOCK_MONOTONIC, &time);

    if (1000000000LL * (time.tv_sec  - mLastModifiedTime.tv_sec) +
       /*987654321*/    time.tv_nsec - mLastModifiedTime.tv_nsec > mExpires) {

        isValid = CFSO_ExpireTime;
        return NOERROR;
    }

    isValid = mIsValid;
    return NOERROR;
}

/**
 * default function for setting property isValid of ComoFunctionSafetyObject
 * if parameter isValid is 0, means set Object valid
 */
ECode ComoFunctionSafetyObject::InvalidObject(
        /* [out] */ Integer isValid)
{
    mIsValid = isValid;
    return NOERROR;
}

/**
 * Take out the last checksum and the current Object's checksum
 */
ECode ComoFunctionSafetyObject::GetChecksum(
        /* [out] */ Long& lastChecksum,
        /* [out] */ Long& currentChecksum)
{
    lastChecksum = mChecksum;

    // During CRC calculation, mCheckSum should be temporarily cleared to 0,
    // because mCheckSum is also a part of the object, and CRC calculation result
    // will be stored in mCheckSum, resulting in inconsistency between the object
    // and before CRC calculation
    mChecksum = 0L;

    mChecksum = Object::GetCRC64((IInterface*)this);
    currentChecksum = mChecksum;

    return NOERROR;
}

//
// class CFSO_VECTOR, Class Function Safety Object management VECTOR
//-------------------------------------------------------------------------

CFSO_VECTOR::CFSO_VECTOR()
    : _data(nullptr)
{
    _size = 0;
    _extra = 0;
    extra = CFSO_VECTOR_Size_ONCE_ALLOC;
    numNullArray = 0;
    if (cfso_allocate() <= 0) {
        Logger::D("CFSO_VECTOR::CFSO_VECTOR", "cfso_allocate error");
    }
}

CFSO_VECTOR::~CFSO_VECTOR()
{
    free(_data);
}

unsigned int CFSO_VECTOR::cfso_allocate()
{
    ComoFunctionSafetyObject **newData = (ComoFunctionSafetyObject **)realloc(_data,
                                        sizeof(ComoFunctionSafetyObject*) * (_size + extra));

    /**
     * A realloc that answered for nothing has left what it was given exactly
     * as it was, and that is still the array in use: the entries in it are
     * not to be thrown away with the answer, and the block is not to be
     * lost with the only pointer there is to it. So what is kept is what it
     * was given - writing none over _data, and none over _extra, left _size
     * entries to be read through a null pointer, and the block to be had
     * back by nobody.
     */
    if (nullptr == newData) {
        Logger::D("CFSO_VECTOR::cfso_allocate", "realloc error");
        return _extra;
    }

    _extra = extra;
    _data = newData;
    return _extra;
}

int CFSO_VECTOR::cfso_push(ComoFunctionSafetyObject *cfso)
{
    if (numNullArray > 0) {
        int index = idxNullArray[--numNullArray];
        *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) + index *
                                                    sizeof(ComoFunctionSafetyObject*)) = cfso;
        return index;
    }

    if (_extra < 1) {
#ifdef COMO_FUNCTION_SAFETY_RTOS
        return -1;
#else
        if (cfso_allocate() <= 0) {
            return -1;
        }
#endif
    }

    *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) + _size *
                                        sizeof(ComoFunctionSafetyObject*)) = cfso;
    _size++;
    _extra--;

    /**
     * Where it went, the same as the other path answers: 0 was answered for
     * every one of these, so a caller asking which slot its object had been
     * given was told the first one, wherever it had really gone.
     */
    return static_cast<int>(_size) - 1;
}

ComoFunctionSafetyObject *CFSO_VECTOR::cfso_get(unsigned int index)
{
    if ((_size < 1) || (index >= _size)) {
        return nullptr;
    }
    return *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) +
                                        index * sizeof(ComoFunctionSafetyObject*));
}

int CFSO_VECTOR::cfso_find(ComoFunctionSafetyObject *cfso)
{
    for (unsigned int i = 0;  i < _size;  i++) {
        if (cfso == *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) +
                                            i * sizeof(ComoFunctionSafetyObject*))) {
            return i;
        }
    }

    return -1;
}

int CFSO_VECTOR::cfso_del(unsigned int index)
{
    if ((_size < 1) || (index >= _size)) {
        return -1;
    }

    *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) +
                            index * sizeof(ComoFunctionSafetyObject*)) = nullptr;

    if (numNullArray < CFSO_VECTOR_SizeNullArray) {
        idxNullArray[numNullArray++] = index;
        return 0;
    }

    /**
     * The list of free slots is full, and there is nowhere to write this
     * one. Room in it comes from the empty slots being given back: they are
     * squeezed out of the array - what is in it is walked once and the
     * entries that are there are moved to the front - and the whole of what
     * is behind them is room again.
     *
     * Nothing holds on to a number this answers: every caller asks for one
     * and uses it there and then, which is what makes moving them about
     * safe. The list of free slots is thrown away whole, theirs being part
     * of the room at the end now.
     */
    unsigned int live = 0;
    for (unsigned int i = 0;  i < _size;  i++) {
        ComoFunctionSafetyObject* entry =
                    *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) +
                                        i * sizeof(ComoFunctionSafetyObject*));
        if (nullptr == entry) {
            continue;
        }

        *(ComoFunctionSafetyObject**)(reinterpret_cast<HANDLE>(_data) +
                            live * sizeof(ComoFunctionSafetyObject*)) = entry;
        live++;
    }

    _extra += (_size - live);
    _size = live;
    numNullArray = 0;

    return 0;
}

} // namespace como
