//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#ifndef __COMO_TEST_LLM_DEVICE_MCP_BRIDGE_H__
#define __COMO_TEST_LLM_DEVICE_MCP_BRIDGE_H__

// The bridge an MCP server would be over COMO reflection.
//
// Everything the agent is given crosses this boundary as text, and nothing
// else crosses it: what a capability is, what a method asks for, what a
// call answered. The agent never holds a metadata pointer, never sees a
// TypeKind, and never names a method except by the name the device itself
// gave it. That is the point of the whole exercise: if a call can be made
// from nothing but this text, then the metadata really does say enough for
// a machine to use the device; if it cannot, the missing piece is missing
// in the metadata, and this is where it shows up.

#include <comoobj.h>
#include <comoreflapi.h>
#include <comosp.h>
#include <comoerror.h>

#include <map>
#include <string>
#include <vector>

using namespace como;

namespace llmdevice {

/**
 * The text an MCP tool answers with, and the text it is given: nothing more
 * than what JSON is.
 */
struct Json
{
    enum Kind { Null, Bool, Number, Text, Array, Object };

    Kind                                         kind = Null;
    bool                                         boolean = false;
    double                                       number = 0;
    std::string                                  text;
    std::vector<Json>                            items;
    std::vector<std::pair<std::string, Json>>    members;

    const Json* Get(
        /* [in] */ const std::string& key) const;

    std::string Write() const;

    static bool Parse(
        /* [in] */ const std::string& in,
        /* [out] */ Json& out,
        /* [out] */ std::string* err = nullptr);
};

Json JNull();
Json JBool(bool v);
Json JNum(double v);
Json JStr(const std::string& v);
Json JArr();
Json JObj();

void JSet(Json& obj, const std::string& key, const Json& value);
void JPush(Json& arr, const Json& value);

/**
 * What the device says one of the arguments of one method is.
 */
struct ParamView
{
    std::string    name;
    int            index = -1;
    int            kind = 0;        // TypeKind, as the device numbers it
    int            elementKind = 0; // the kind of what stands in an Array
    int            attr = 0;        // IOAttribute, as the device numbers it
    std::string    typeName;

    bool ComesIn() const;
    bool ComesOut() const;
};

struct MethodView
{
    std::string             name;
    std::string             signature;
    int                     index = 0;
    int                     outNumber = 0;
    /**
     * True of a constructor nothing has to be given to make an object with:
     * what IsDefault says, and the only thing in the metadata that tells a
     * caller that a capability's name alone will do.
     */
    bool                    isDefault = false;
    std::vector<ParamView>  params;
};

struct CapabilityView
{
    std::string                coclassName;
    std::string                ns;
    /**
     * Which component this one was found in. An agent that arrives at more
     * than one component has to be able to tell them apart: nothing about
     * the names guarantees that two of them do not both have a "CString".
     */
    std::string                component;
    std::vector<std::string>   interfaces;
    std::vector<MethodView>    methods;
    /**
     * The ways an object of this one can be made. Most of what a real
     * component offers cannot be made without them, and nothing about the
     * capability's name says whether this is one of those.
     */
    std::vector<MethodView>    constructors;
};

/**
 * What the device says one of its enumerations is: the names it gives the
 * values, and the numbers it gives them.
 */
struct EnumView
{
    std::string                                name;
    std::vector<std::pair<std::string, int>>   enumerators;
};

/**
 * What the agent is looking at when it looks at a device: one bridge, one
 * set of capabilities, and the objects it has made.
 */
class Bridge
{
public:
    Bridge();

    /**
     * The device is given as a path, which is all an agent arriving at a
     * device has: the rest it has to ask for.
     *
     * It may be given more than one path, and each one adds its own
     * capabilities to what is already there - an agent that uses two
     * components together is the ordinary case once "the device" is not one
     * component but whatever the runtime has loaded. What is already there
     * stays: two calls with the same path add nothing the second time.
     */
    ECode Attach(
        /* [in] */ const std::string& path);

    /**
     * How many components this bridge is looking at.
     */
    int ComponentsAttached() const;

    void Detach();

    bool IsAttached() const;

    /**
     * list capabilities: what the device can do, by the names it calls it.
     */
    std::string ListCapabilities();

    /**
     * inspect capability: the methods of one capability, and what each of
     * them asks for.
     */
    std::string InspectCapability(
        /* [in] */ const std::string& coclassName);

    /**
     * inspect type: what a type is - the values of an enumeration, or what
     * stands in an array.
     */
    std::string InspectType(
        /* [in] */ const std::string& typeName);

    /**
     * create object: an object of one capability, answered with the number
     * it is known by from here on.
     */
    int CreateObject(
        /* [in] */ const std::string& coclassName,
        /* [out] */ std::string* answer = nullptr);

    /**
     * create object through one of its constructors: how every object is
     * made whose name alone is not enough, and therefore how almost every
     * object of a real component is made.
     *
     * Which constructor and what it is given are the caller's to decide,
     * from nothing but what InspectCapability said about them.
     */
    int CreateObjectWithArguments(
        /* [in] */ const std::string& coclassName,
        /* [in] */ int constructorIndex,
        /* [in] */ const Json& args,
        /* [out] */ std::string* answer = nullptr);

    bool ReleaseObject(
        /* [in] */ int handle);

    bool IsAlive(
        /* [in] */ int handle) const;

    /**
     * The object a number stands for, which is what an argument that takes
     * an object is given.
     */
    IInterface* ObjectOf(
        /* [in] */ int handle) const;

    /**
     * invoke method: a call made from nothing but what the bridge has said
     * about the method and what the agent has made of that.
     *
     * capability may name a capability the object is not of - an agent that
     * has mixed two of them up is asking for exactly that call, and what the
     * device does with it is what is being asked about.
     */
    std::string Invoke(
        /* [in] */ int handle,
        /* [in] */ const std::string& capability,
        /* [in] */ const std::string& method,
        /* [in] */ const Json& args,
        /* [out] */ ECode* ec = nullptr);

    const std::vector<CapabilityView>& Capabilities() const;

    /**
     * How many objects the bridge is still holding, and how many it has
     * made and let go of: the count an agent cannot see, but the runtime
     * can be asked about.
     */
    int ObjectsHeld() const;
    int ObjectsMade() const;

private:
    struct Slot
    {
        AutoPtr<IInterface>    object;
        std::string            capability;
        bool                   alive = false;
        int                    capabilityIndex = -1;
    };

    /**
     * One place that says how an object that was made is held here: made
     * through a constructor or out of a name alone, it is held the same
     * way and counted the same way, because nothing downstream of it cares
     * which of those two happened.
     */
    int RememberMade(
        /* [in] */ int capabilityIndex,
        /* [in] */ const std::string& coclassName,
        /* [in] */ IInterface* object);

    bool CapabilityIndex(
        /* [in] */ const std::string& coclassName,
        /* [out] */ int& index) const;

    bool MethodIndex(
        /* [in] */ int capabilityIndex,
        /* [in] */ const std::string& methodName,
        /* [out] */ int& index) const;

    /**
     * Every path this bridge was given, and the component it answers with.
     * They are kept because the metadata they answer with is kept: asking
     * an IMetaComponent whose component has been unloaded is not a thing
     * anybody wants to try.
     */
    std::vector<std::string>                     mPaths;
    std::vector<AutoPtr<IMetaComponent>>         mComponents;
    std::vector<CapabilityView>                  mCapabilities;
    std::vector<EnumView>                            mEnums;
    std::vector<AutoPtr<IMetaCoclass>>               mCoclasses;
    std::vector<std::vector<AutoPtr<IMetaMethod>>>   mMethods;
    /**
     * What is asked about the constructors of each capability, one row per
     * capability, in the same order as mCapabilities and mMethods.
     */
    std::vector<std::vector<AutoPtr<IMetaMethod>>>   mConstructors;
    /**
     * What every object this bridge made stands in, keyed by the number the
     * caller was given. It is a map and not a row of slots because more than
     * anything a bridge does, making objects happens again and again: a slot
     * kept for an object that was let go of - kept so that its number is
     * never given to another - costs this process its memory forever, which
     * is exactly what must not happen to something that answers all day.
     */
    std::map<int, Slot>                              mObjects;
    int                                              mNextHandle = 0;
    int                                              mObjectsMade = 0;
};

/**
 * The kind of a value, by the name the device gives it and by the number
 * the device numbers it: an agent has the name, the runtime has the number.
 */
std::string NameOfKind(
    /* [in] */ int kind);

bool KindOfName(
    /* [in] */ const std::string& name,
    /* [out] */ int& kind);

bool IsCounting(
    /* [in] */ const std::string& name);

std::string NameOfAttribute(
    /* [in] */ int attr);

/**
 * What the process holds, so that what is left behind can be counted.
 */
struct Ledger
{
    long   rssKb = 0;
    int    files = 0;
    int    threads = 0;

    static Ledger Read();
    std::string Write() const;
};

} // namespace llmdevice

#endif // __COMO_TEST_LLM_DEVICE_MCP_BRIDGE_H__
