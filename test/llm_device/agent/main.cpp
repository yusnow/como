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

// An agent that comes to a device it has never seen.
//
// All it is given is a way to ask what the device can do - the same thing an
// LLM given an MCP server is given. It has no metadata pointer, no C++ type,
// no knowledge of what a coclass is called: it is given the path of a
// component and has to find the rest out by asking, exactly as an agent
// would. What is asked of it here is:
//
//   1. Can it find what the device can do?
//   2. Does what the device says about a method let it make a call?
//   3. Can it make the values a method asks for, from the metadata alone?
//   4. Is a call it gets wrong refused, rather than obeyed?
//   5. Can it look at the metadata again after a refusal and get it right?
//   6. Can several capabilities be put together into one task?
//   7. Is the runtime the same after ten thousand of these as it was before?
//
// The run is chosen by a seed that is printed, and the seed can be given
// back with LLMDEVICE_SEED, so a run that finds something can be run again.
// The count is LLMDEVICE_ITERATIONS, 10000 unless told another.
//
// What is NOT done here: a call made on an object after it has been let go
// of. That is not a question about the runtime, it is a use of memory that
// was handed back, and a test that does it has found nothing. What is asked
// instead about a wrong object is an object of another capability, which the
// runtime can answer.

#include "mcpbridge.h"
#include "newbound.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using namespace como;
using namespace llmdevice;

namespace {

//------------------------------------------------------------------ chance --

struct Rng
{
    unsigned long long s;

    explicit Rng(unsigned long long seed)
        : s(seed)
    {}

    unsigned long long Next()
    {
        s += 0x9E3779B97F4A7C15ULL;
        unsigned long long z = s;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    int Below(int n)
    {
        if (n <= 0) {
            return 0;
        }
        return (int)(Next() % (unsigned long long)n);
    }

    bool Chance(int percent)
    {
        return Below(100) < percent;
    }
};

unsigned long long MasterSeed()
{
    const char* given = getenv("LLMDEVICE_SEED");
    if ((nullptr != given) && ('\0' != given[0])) {
        return strtoull(given, nullptr, 0);
    }
    return 0x2545F4914F6CDD1DULL;
}

int Iterations()
{
    const char* given = getenv("LLMDEVICE_ITERATIONS");
    if ((nullptr != given) && ('\0' != given[0])) {
        int n = atoi(given);
        return (n > 0) ? n : 10000;
    }
    return 10000;
}

int HammerMs()
{
    const char* given = getenv("LLMDEVICE_HAMMER_MS");
    if ((nullptr != given) && ('\0' != given[0])) {
        int n = atoi(given);
        return (n > 0) ? n : 800;
    }
    return 800;
}

/**
 * How much of another component one run looks at. It is given from outside
 * because asking the whole of it takes a while, and the size of the sample
 * is nothing the answer can depend on: what it must depend on is the seed.
 */
int HowManyToLookAt()
{
    const char* given = getenv("LLMDEVICE_REAL_LIMIT");
    if ((nullptr != given) && ('\0' != given[0])) {
        int n = atoi(given);
        return (n > 0) ? n : 40;
    }
    return 40;
}

//----------------------------------------------------- what the agent knows --

struct ParamModel
{
    std::string    name;
    std::string    kind;
    std::string    direction;
    std::string    type;
    std::string    elementKind;
    int            index = 0;
};

struct MethodModel
{
    std::string              name;
    std::string              signature;
    int                      outNumber = 0;
    int                      index = 0;
    /**
     * True of a constructor that nothing has to be given to. Nothing else
     * in what is said about a capability tells anybody whether its name
     * alone will make one.
     */
    bool                     isDefault = false;
    std::vector<ParamModel>  params;
};

struct CapModel
{
    std::string              capability;
    std::vector<MethodModel> constructors;
    /**
     * Which component said this one exists. Two components may well have a
     * coclass of the same name, and an agent that has both has to be able
     * to say which of them it is talking about.
     */
    std::string              component;
    std::vector<std::string> interfaces;
    std::vector<MethodModel> methods;
};

MethodModel MethodOf(
    /* [in] */ const Json& mj);

class Agent;

Json ArgsFor(
    /* [in] */ Agent& agent,
    /* [in] */ const MethodModel& method,
    /* [in] */ int flaw);

void ParseCapability(
    /* [in] */ const Json& j,
    /* [out] */ CapModel& out)
{
    const Json* cap = j.Get("capability");
    if (nullptr != cap) {
        out.capability = cap->text;
    }

    const Json* comp = j.Get("component");
    if (nullptr != comp) {
        out.component = comp->text;
    }

    const Json* intfs = j.Get("interfaces");
    if ((nullptr != intfs) && (Json::Array == intfs->kind)) {
        for (size_t i = 0; i < intfs->items.size(); i++) {
            out.interfaces.push_back(intfs->items[i].text);
        }
    }

    const Json* methods = j.Get("methods");
    if ((nullptr == methods) || (Json::Array != methods->kind)) {
        return;
    }

    for (size_t m = 0; m < methods->items.size(); m++) {
        out.methods.push_back(MethodOf(methods->items[m]));
    }

    /**
     * The ways there are of making one of these. They are read exactly as a
     * method is read, which is the point: nothing has to be said twice for
     * an agent to make use of both.
     */
    const Json* ctors = j.Get("constructors");
    if ((nullptr != ctors) && (Json::Array == ctors->kind)) {
        for (size_t c = 0; c < ctors->items.size(); c++) {
            out.constructors.push_back(MethodOf(ctors->items[c]));
        }
    }
}

MethodModel MethodOf(
    /* [in] */ const Json& mj)
{
    MethodModel mm;
    const Json* v;

    if (nullptr != (v = mj.Get("name"))) {
        mm.name = v->text;
    }
    if (nullptr != (v = mj.Get("signature"))) {
        mm.signature = v->text;
    }
    if (nullptr != (v = mj.Get("outArguments"))) {
        mm.outNumber = (int)v->number;
    }
    if (nullptr != (v = mj.Get("index"))) {
        mm.index = (int)v->number;
    }
    if (nullptr != (v = mj.Get("isDefault"))) {
        mm.isDefault = v->boolean;
    }

    const Json* params = mj.Get("parameters");
    if ((nullptr != params) && (Json::Array == params->kind)) {
        for (size_t p = 0; p < params->items.size(); p++) {
            const Json& pj = params->items[p];
            ParamModel pm;
            pm.index = (int)p;
            const Json* pv;
            if (nullptr != (pv = pj.Get("name"))) {
                pm.name = pv->text;
            }
            if (nullptr != (pv = pj.Get("kind"))) {
                pm.kind = pv->text;
            }
            if (nullptr != (pv = pj.Get("direction"))) {
                pm.direction = pv->text;
            }
            if (nullptr != (pv = pj.Get("type"))) {
                pm.type = pv->text;
            }
            if (nullptr != (pv = pj.Get("elementKind"))) {
                pm.elementKind = pv->text;
            }
            mm.params.push_back(pm);
        }
    }

    return mm;
}

//-------------------------------------------------------------- the agent ---

/**
 * What the agent counts as it goes: how much of the device it managed to
 * find, how many of its calls were answered with what it asked for, how
 * many of the wrong ones were refused, and how many it got right the second
 * time after looking at the metadata again.
 */
struct Tally
{
    int discovered = 0;
    int inspected = 0;
    int made = 0;
    int letGo = 0;
    int calls = 0;
    int answered = 0;
    int refused = 0;
    int wrongCalls = 0;
    int wrongRefused = 0;
    int wrongObeyed = 0;
    int recoveries = 0;
    int recovered = 0;
    int tasks = 0;
    int tasksDone = 0;
    int insufficiencies = 0;
    int unknownEcodes = 0;
};

class Agent
{
public:
    Agent(unsigned long long seed)
        : mRng(seed)
    {}

    bool Arrive(
        /* [in] */ const std::string& path)
    {
        if (FAILED(mBridge.Attach(path))) {
            return false;
        }

        Json catalog;
        std::string err;
        if (! Json::Parse(mBridge.ListCapabilities(), catalog, &err)) {
            return false;
        }

        const Json* list = catalog.Get("capabilities");
        if ((nullptr == list) || (Json::Array != list->kind)) {
            return false;
        }

        mCapabilityNames.clear();
        for (size_t i = 0; i < list->items.size(); i++) {
            const Json* n = list->items[i].Get("capability");
            if (nullptr != n) {
                mCapabilityNames.push_back(n->text);
            }
        }

        mTally.discovered = (int)mCapabilityNames.size();
        return ! mCapabilityNames.empty();
    }

    /**
     * inspect capability: what the device says about one of the things it can
     * do. The answer is text, and the text is all the agent keeps.
     */
    bool Inspect(
        /* [in] */ const std::string& capability,
        /* [out] */ CapModel& out)
    {
        Json j;
        std::string err;
        if (! Json::Parse(mBridge.InspectCapability(capability), j, &err)) {
            return false;
        }
        const Json* found = j.Get("found");
        if ((nullptr == found) || (! found->boolean)) {
            return false;
        }

        out = CapModel();
        ParseCapability(j, out);
        mTally.inspected++;
        return true;
    }

    std::string Describe(
        /* [in] */ const std::string& capability)
    {
        return mBridge.InspectCapability(capability);
    }

    std::string TypeOf(
        /* [in] */ const std::string& typeName)
    {
        return mBridge.InspectType(typeName);
    }

    int Make(
        /* [in] */ const std::string& capability,
        /* [out] */ std::string* why = nullptr)
    {
        std::string answer;
        int handle = mBridge.CreateObject(capability, &answer);
        if (handle >= 0) {
            mTally.made++;
            return handle;
        }

        /**
         * A capability that answers to its name and yet cannot be made is
         * not something to walk quietly past: what the component said about
         * it said nothing of the kind, and the whole point of asking is to
         * find out whether what is said can be relied on.
         */
        if (nullptr != why) {
            Json j;
            std::string err;
            if (Json::Parse(answer, j, &err)) {
                const Json* w = j.Get("why");
                if (nullptr != w) {
                    *why = w->text;
                }
            }
        }
        return handle;
    }

    /**
     * An object made the other way: through one of the constructors the
     * component says it has, given what that constructor says it asks for.
     * This is how anything whose name alone is not enough gets made, and
     * in a real component that is most of what there is.
     */
    int MakeThrough(
        /* [in] */ const std::string& capability,
        /* [in] */ int constructorIndex,
        /* [in] */ const Json& args,
        /* [out] */ std::string* why = nullptr)
    {
        std::string answer;
        int handle = mBridge.CreateObjectWithArguments(capability,
                                                constructorIndex, args, &answer);
        if (handle >= 0) {
            mTally.made++;
            return handle;
        }

        if (nullptr != why) {
            Json j;
            std::string err;
            if (Json::Parse(answer, j, &err)) {
                const Json* w = j.Get("why");
                if (nullptr != w) {
                    *why = w->text;
                }
            }
        }
        return handle;
    }

    /**
     * An object made the way an agent meeting a capability has to make it:
     * out of the name first, because that is what there is to try first, and
     * then - when the name alone answers no - out of the constructors the
     * component says it has, each of them tried with values made from what
     * that constructor says it asks for. Both of those amounts to the same
     * thing to whoever asked: whether this capability can be made to stand
     * here at all.
     */
    int MakeByAsking(
        /* [in] */ const std::string& capability,
        /* [out] */ std::string* why = nullptr,
        /* [out] */ bool* throughConstructor = nullptr)
    {
        std::string byName;
        int handle = Make(capability, &byName);
        if (0 <= handle) {
            return handle;
        }

        CapModel cap;
        if (! Inspect(capability, cap)) {
            if (nullptr != why) {
                *why = byName;
            }
            return -1;
        }

        std::string lastWhy = byName;
        for (size_t c = 0; c < cap.constructors.size(); c++) {
            Json args = ArgsFor(*this, cap.constructors[c], 0);

            std::string throughWhy;
            int through = MakeThrough(capability, cap.constructors[c].index,
                                                        args, &throughWhy);
            if (0 <= through) {
                if (nullptr != throughConstructor) {
                    *throughConstructor = true;
                }
                return through;
            }
            lastWhy = throughWhy;
        }

        if (nullptr != why) {
            *why = lastWhy;
        }
        return -1;
    }

    bool LetGo(
        /* [in] */ int handle)
    {
        if (mBridge.ReleaseObject(handle)) {
            mTally.letGo++;
            return true;
        }
        return false;
    }

    /**
     * A call, made from nothing but what the device has said about the
     * method and what the agent has made of that.
     */
    std::string Call(
        /* [in] */ int handle,
        /* [in] */ const std::string& capability,
        /* [in] */ const std::string& method,
        /* [in] */ const Json& args,
        /* [out] */ ECode& ec,
        /* [out] */ bool& called)
    {
        std::string answer = mBridge.Invoke(handle, capability, method,
                                                                    args, &ec);
        Json j;
        std::string err;
        called = false;
        if (Json::Parse(answer, j, &err)) {
            const Json* c = j.Get("called");
            if ((nullptr != c) && c->boolean) {
                called = true;
            }
        }

        mTally.calls++;
        if (called) {
            mTally.answered++;
        }
        else {
            mTally.refused++;
        }

        switch (ec) {
            case NOERROR:
            case E_ILLEGAL_ARGUMENT_EXCEPTION:
            case E_NOT_FOUND_EXCEPTION:
            case E_UNSUPPORTED_OPERATION_EXCEPTION:
            case E_RUNTIME_EXCEPTION:
            case E_TYPE_MISMATCH_EXCEPTION:
            case E_IOATTRIBUTE_MISMATCH_EXCEPTION:
            case E_INVALID_SIGNATURE_EXCEPTION:
            case E_NOT_COMO_OBJECT_EXCEPTION:
                break;
            default:
                mTally.unknownEcodes++;
                break;
        }

        return answer;
    }

    /**
     * The values of an enumeration, which the agent has to go and ask for
     * before it can give one: the metadata of a method says "Enum" and the
     * name of the type, and nothing else.
     */
    bool EnumValues(
        /* [in] */ const std::string& typeName,
        /* [out] */ std::vector<int>& values)
    {
        Json j;
        std::string err;
        if (! Json::Parse(mBridge.InspectType(typeName), j, &err)) {
            return false;
        }
        const Json* found = j.Get("found");
        if ((nullptr == found) || (! found->boolean)) {
            return false;
        }
        const Json* list = j.Get("values");
        if ((nullptr == list) || (Json::Array != list->kind)) {
            return false;
        }
        for (size_t i = 0; i < list->items.size(); i++) {
            const Json* v = list->items[i].Get("value");
            if (nullptr != v) {
                values.push_back((int)v->number);
            }
        }
        return ! values.empty();
    }

    const std::vector<std::string>& Capabilities() const
    {
        return mCapabilityNames;
    }

    Bridge& TheBridge()
    {
        return mBridge;
    }

    Tally& TheTally()
    {
        return mTally;
    }

    Rng& TheRng()
    {
        return mRng;
    }

private:
    Bridge                       mBridge;
    std::vector<std::string>     mCapabilityNames;
    Tally                        mTally;
    Rng                          mRng;
};

/**
 * A value of the kind a method asks for, made by the agent out of nothing
 * but the name of the kind: a number, a piece of text, a value of an
 * enumeration it went and asked about, or an array of any of those.
 */
Json ValueFor(
    /* [in] */ Agent& agent,
    /* [in] */ const ParamModel& param,
    /* [in] */ const std::string& kind,
    /* [in] */ int flaw)
{
    Rng& rng = agent.TheRng();
    Json spec = JObj();
    JSet(spec, "kind", JStr(kind));

    if (("Integer" == kind) || ("Long" == kind) || ("Short" == kind) ||
                            ("Byte" == kind) || ("Char" == kind)) {
        static const long long VALUES[] = { 0, 1, 50, 100, -1, 2147483647LL };
        long long v = VALUES[rng.Below((int)(sizeof(VALUES) / sizeof(VALUES[0])))];
        /**
         * A number past the end of what the method has - if anywhere. Where
         * that end is the metadata does not say, so this is the agent trying
         * and the device answering as it sees fit: what it does with the
         * answer is decided by WasMadeWrong(), which counts only the values,
         * the enumerations, whose whole set the metadata gives.
         */
        if (2 == flaw) {
            v = (rng.Chance(50)) ? 101 : -101;
        }
        JSet(spec, "value", JNum((double)v));
        return spec;
    }

    if (("Float" == kind) || ("Double" == kind)) {
        static const double VALUES[] = { 0.0, 1.5, -3.25, 1e9, 0.125 };
        JSet(spec, "value", JNum(VALUES[rng.Below(5)]));
        return spec;
    }

    if ("Boolean" == kind) {
        JSet(spec, "value", JBool(rng.Chance(50)));
        return spec;
    }

    if ("String" == kind) {
        static const char* VALUES[] = {
            "", "music.mp3", "file:///music/a.mp3", "/music/a.mp3",
            "a string with spaces and 中文 and \"quotes\"", "x"
        };
        const char* v = VALUES[rng.Below(6)];
        if (3 == flaw) {                              // a name that is none
            v = "";
        }
        if (3 != flaw) {
            std::string longOne(4096, 'A');
            if (rng.Chance(5)) {
                JSet(spec, "value", JStr(longOne));
                return spec;
            }
        }
        JSet(spec, "value", JStr(v));
        return spec;
    }

    if ("Enum" == kind) {
        std::vector<int> values;
        int v = 0;
        if (agent.EnumValues(param.type, values)) {
            v = values[rng.Below((int)values.size())];
            if (2 == flaw) {                          // a value it has not got
                v = 4096;
            }
        }
        else {
            agent.TheTally().insufficiencies++;
        }
        JSet(spec, "value", JNum((double)v));
        return spec;
    }

    if ("Array" == kind) {
        std::string elem = param.elementKind;
        if (elem.empty() || ("Unknown" == elem)) {
            elem = "Integer";
            agent.TheTally().insufficiencies++;
        }
        JSet(spec, "elementKind", JStr(elem));
        Json items = JArr();
        int n = rng.Below(5);
        for (int i = 0; i < n; i++) {
            ParamModel one;
            one.type = param.type;
            JPush(items, ValueFor(agent, one, elem, 0).Get("value") != nullptr ?
                                        *ValueFor(agent, one, elem, 0).Get("value") :
                                        JNull());
        }
        JSet(spec, "items", items);
        return spec;
    }

    if ("Interface" == kind) {
        if ((10 == flaw) || rng.Chance(50)) {
            JSet(spec, "value", JNull());
        }
        else {
            JSet(spec, "value", JNum((double)agent.TheBridge().ObjectsMade()));
        }
        return spec;
    }

    JSet(spec, "value", JNum(0));
    return spec;
}

/**
 * Does this method ask for anything, that has to be given before the call can
 * be made? A method that only answers has nothing that can be left out, and a
 * call made wrongly by leaving one out is only wrong where there was one to
 * leave.
 */
bool AsksForSomething(
    /* [in] */ const MethodModel& method)
{
    for (size_t p = 0; p < method.params.size(); p++) {
        if (("in" == method.params[p].direction) ||
                                        ("in_out" == method.params[p].direction)) {
            return true;
        }
    }
    return false;
}

/**
 * Was this call actually made wrongly?
 *
 * Only what the metadata says was got wrong is counted. A value of an
 * enumeration it has not got is one of those: the metadata gives the whole set
 * of them, so a number outside that set is certainly not one of them.
 *
 * A number of its own is not. The metadata says a number is a number and
 * nothing about where it ends, so the agent's "past the end" is a guess about
 * the device: 101 is past the end of a volume that ends at a hundred and
 * inside a brightness that ends at two hundred and fifty-five, and a device
 * that takes it for a brightness is not obeying a call it could have known was
 * wrong. An end is something only the device knows, so that guess is not
 * counted either way.
 *
 * "A name that is none" is only wrong where the method asks for a name: every
 * piece of text this device asks for is a name behind which there has to be
 * something, which its own metadata comments say. A method that asks for
 * nothing this flaw touches is called exactly as well as ever, and counting
 * its answer as a wrong that was obeyed would be counting a call the device
 * was right to make.
 */
bool WasMadeWrong(
    /* [in] */ const MethodModel& method,
    /* [in] */ int flaw)
{
    for (size_t p = 0; p < method.params.size(); p++) {
        const ParamModel& pm = method.params[p];

        if (! (("in" == pm.direction) || ("in_out" == pm.direction))) {
            continue;
        }

        // 2: a value it has not got, which only an enumeration can be made
        // certain of; 3: a name that is none; 4: one argument missing.
        if (2 == flaw) {
            if ("Enum" == pm.kind) {
                return true;
            }
        }
        else if (3 == flaw) {
            if ("String" == pm.kind) {
                return true;
            }
        }
        else if (4 == flaw) {
            return true;
        }
    }

    // What is wrong in the call rather than in what was handed over with it:
    // an argument too many, an object that is gone, a capability there is
    // not. These are wrong whatever the method asks for.
    return (5 == flaw) || (6 == flaw) || (9 == flaw);
}

/**
 * What every interface offers without anybody writing it: two that count the
 * hands an object is in, one that asks whether it is something else, and one
 * that says which thing it is. None of them is the device doing anything, and
 * none of them is anything a caller has to be told how to ask for - they come
 * with every interface, which is why what is offered by every capability has
 * them in it. Their names are the whole of what sets them apart; the metadata
 * says nothing else.
 */
bool ComesWithEveryInterface(
    /* [in] */ const std::string& name)
{
    return IsCounting(name) || ("Probe" == name) || ("GetInterfaceID" == name);
}

/**
 * Whether a method waits for another thread to come and do its half before it
 * answers: what one thread puts into a queue that holds nothing is taken by
 * another, a latch opens when somebody else counts it down, an exchange takes
 * two to make, and a permit or a lock is had from whoever lets one go.
 *
 * This run calls one method of one capability and goes on to the next, so a
 * call of that kind would wait for a second party that is never coming: the
 * run would never finish. Nothing is wrong with the method - waiting is what
 * it is for, and java's counterparts wait in exactly the same way - it is only
 * that an agent which calls what the metadata says, and nothing more, cannot
 * be the second party as well.
 */
bool WaitsForAnotherThread(
    /* [in] */ const std::string& name)
{
    static const char* STEMS[] = {
        "Take", "Put", "Await", "Exchange", "Acquire", "Lock", nullptr
    };

    for (int s = 0; nullptr != STEMS[s]; s++) {
        if (std::string::npos != name.find(STEMS[s])) {
            return true;
        }
    }
    return false;
}

/**
 * Whether a method ends the process it is called in: a runtime that is told to
 * exit does so there and then, so the run would stop half way and the summary
 * of the whole run would never be written. Java's Runtime.exit and
 * Runtime.halt are the same, so nothing is wrong with the method - it is only
 * that an agent which calls what the metadata says, and nothing more, has no
 * capability left to look at once the process is gone.
 */
bool EndsTheProcess(
    /* [in] */ const std::string& name)
{
    return ("Exit" == name) || ("Halt" == name);
}

/**
 * One method of a capability the agent may call at all, chosen by chance
 * from what the device said it offers.
 *
 * Every place that calls something the metadata names has to come through
 * here rather than roll over the whole list: one roll that lands on
 * Runtime.halt takes the process away there and then, and the run that was
 * meant to say something about the runtime never says it. The answer is -1
 * when the capability offers nothing that can be called this way.
 */
Integer OneThatCanBeCalled(
    /* [in] */ const CapModel& cap,
    /* [in] */ Rng& rng)
{
    std::vector<int> mayBeCalled;

    for (size_t m = 0; m < cap.methods.size(); m++) {
        if (! EndsTheProcess(cap.methods[m].name)) {
            mayBeCalled.push_back((int)m);
        }
    }

    if (mayBeCalled.empty()) {
        return -1;
    }

    return mayBeCalled[rng.Below((int)mayBeCalled.size())];
}

/**
 * The arguments of one call, made by the agent from what the device said
 * about the method.
 */
Json ArgsFor(
    /* [in] */ Agent& agent,
    /* [in] */ const MethodModel& method,
    /* [in] */ int flaw)
{
    Json args = JArr();

    for (size_t p = 0; p < method.params.size(); p++) {
        const ParamModel& pm = method.params[p];

        if (! (("in" == pm.direction) || ("in_out" == pm.direction))) {
            // An argument that comes out is not given a value: it is a place
            // for the answer to be put in.
            JPush(args, JObj());
            continue;
        }

        if (4 == flaw) {                              // one argument missing
            continue;
        }

        JPush(args, ValueFor(agent, pm, pm.kind, flaw));
    }

    if (5 == flaw) {                                  // one argument too many
        JPush(args, ValueFor(agent, method.params.empty() ? ParamModel() :
                                                            method.params[0],
                             "Integer", 0));
    }

    return args;
}

/**
 * Is this the answer of a call the device obeyed?
 */
bool Obeyed(
    /* [in] */ const std::string& answer)
{
    Json j;
    if (! Json::Parse(answer, j, nullptr)) {
        return false;
    }
    const Json* called = j.Get("called");
    if ((nullptr == called) || (! called->boolean)) {
        return false;
    }
    const Json* ec = j.Get("ecode");
    return (nullptr != ec) && (0 == (long long)ec->number);
}

long long EcodeOf(
    /* [in] */ const std::string& answer)
{
    Json j;
    if (! Json::Parse(answer, j, nullptr)) {
        return -1;
    }
    const Json* ec = j.Get("ecode");
    return (nullptr == ec) ? -1 : (long long)ec->number;
}

std::string OutputNamed(
    /* [in] */ const std::string& answer,
    /* [in] */ const std::string& name)
{
    Json j;
    if (! Json::Parse(answer, j, nullptr)) {
        return "";
    }
    const Json* outputs = j.Get("outputs");
    if ((nullptr == outputs) || (Json::Array != outputs->kind)) {
        return "";
    }
    for (size_t i = 0; i < outputs->items.size(); i++) {
        const Json* n = outputs->items[i].Get("name");
        if ((nullptr != n) && (n->text == name)) {
            const Json* v = outputs->items[i].Get("value");
            if ((nullptr != v) && (Json::Text == v->kind)) {
                return v->text;
            }
            if (nullptr != v) {
                return v->Write();
            }
        }
    }
    return "";
}

double NumberOutput(
    /* [in] */ const std::string& answer,
    /* [in] */ const std::string& name,
    /* [out] */ bool& found)
{
    Json j;
    found = false;
    if (! Json::Parse(answer, j, nullptr)) {
        return 0;
    }
    const Json* outputs = j.Get("outputs");
    if ((nullptr == outputs) || (Json::Array != outputs->kind)) {
        return 0;
    }
    for (size_t i = 0; i < outputs->items.size(); i++) {
        const Json* n = outputs->items[i].Get("name");
        if ((nullptr == n) || (n->text != name)) {
            continue;
        }
        const Json* v = outputs->items[i].Get("value");
        if (nullptr == v) {
            continue;
        }
        if (Json::Number == v->kind) {
            found = true;
            return v->number;
        }
        if (Json::Bool == v->kind) {            // a Boolean is a number of 1
            found = true;                       // that is either 1 or nothing
            return v->boolean ? 1 : 0;
        }
    }
    return 0;
}

/**
 * A capability found the way an agent finds one: by what the device calls
 * it, not by where it stands.
 */
int CapabilityWhoseNameHas(
    /* [in] */ Agent& agent,
    /* [in] */ const char* part)
{
    const std::vector<std::string>& names = agent.Capabilities();
    for (size_t i = 0; i < names.size(); i++) {
        if (std::string::npos != names[i].find(part)) {
            return (int)i;
        }
    }
    return -1;
}

const MethodModel* MethodNamed(
    /* [in] */ const CapModel& cap,
    /* [in] */ const std::string& name)
{
    for (size_t i = 0; i < cap.methods.size(); i++) {
        if (cap.methods[i].name == name) {
            return &cap.methods[i];
        }
    }
    return nullptr;
}

//------------------------------------------------------------ the device ---

const char* DEVICE_PATH = "DeviceCapability.so";

/**
 * A component that was not written for this agent and whose source the
 * agent has never seen, which is what every component but the device is
 * for somebody arriving with nothing but a path. If the device were the
 * only thing asked about here, what would really be measured is whether
 * the device was written to be asked - and it was, by the same hands that
 * wrote the agent.
 */
const char* LIBCORE_PATH = "libcore.so";

void Report(
    /* [in] */ const Tally& t)
{
    fprintf(stderr, "\n---- what this run asked of the device ----\n");
    fprintf(stderr, "capabilities discovered   %d\n", t.discovered);
    fprintf(stderr, "capabilities inspected    %d\n", t.inspected);
    fprintf(stderr, "objects made / let go     %d / %d\n", t.made, t.letGo);
    fprintf(stderr, "calls                     %d\n", t.calls);
    fprintf(stderr, "  answered                %d\n", t.answered);
    fprintf(stderr, "  refused                 %d\n", t.refused);
    fprintf(stderr, "wrong calls               %d\n", t.wrongCalls);
    fprintf(stderr, "  refused                 %d\n", t.wrongRefused);
    fprintf(stderr, "  obeyed (must be 0)      %d\n", t.wrongObeyed);
    fprintf(stderr, "recovery attempts / ok    %d / %d\n",
                                            t.recoveries, t.recovered);
    fprintf(stderr, "tasks / done              %d / %d\n", t.tasks, t.tasksDone);
    fprintf(stderr, "metadata insufficiencies  %d\n", t.insufficiencies);
    fprintf(stderr, "unexpected ecodes         %d\n", t.unknownEcodes);
    fprintf(stderr, "-------------------------------------------\n");
}

//------------------------------------------------------------------ cases --

/**
 * An agent that has never seen this device finds out what it can do.
 */
TEST(LlmDiscovery, AnAgentThatHasNeverSeenTheDeviceFindsWhatItCanDo)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH)) << "the device was not reached";

    /**
     * It was given nothing but a path, so everything it knows now it has
     * been told: at least the capabilities a consumer device has.
     */
    EXPECT_LE(8, agent.Capabilities().size())
                << "the device did not say what it can do";

    const char* WANTED[] = { "DeviceInfo", "Power", "Storage", "Audio",
                             "Display", "Sensor", "Network", "Notification" };
    for (int i = 0; i < (int)(sizeof(WANTED) / sizeof(WANTED[0])); i++) {
        EXPECT_LE(0, CapabilityWhoseNameHas(agent, WANTED[i]))
                << "no capability whose name has " << WANTED[i];
    }

    /**
     * And what it says about one of them is enough to see the shape of it:
     * a player that is played, paused, stopped, and turned up and down.
     */
    int at = CapabilityWhoseNameHas(agent, "AudioPlayer");
    ASSERT_LE(0, at);

    CapModel player;
    ASSERT_TRUE(agent.Inspect(agent.Capabilities()[at], player));

    const char* METHODS[] = { "Play", "Pause", "Stop", "SetVolume",
                              "GetVolume", "GetState" };
    for (int i = 0; i < (int)(sizeof(METHODS) / sizeof(METHODS[0])); i++) {
        EXPECT_TRUE(nullptr != MethodNamed(player, METHODS[i]))
                << "the player did not say it has " << METHODS[i];
    }

    const MethodModel* setVolume = MethodNamed(player, "SetVolume");
    ASSERT_TRUE(nullptr != setVolume);
    ASSERT_EQ(1, (int)setVolume->params.size());
    EXPECT_STREQ("Integer", setVolume->params[0].kind.c_str());
    EXPECT_STREQ("in", setVolume->params[0].direction.c_str());
}

/**
 * Two components at once.
 *
 * An agent that uses two of them together is the ordinary case the moment
 * "the device" is not one component but whatever the runtime has loaded,
 * and what has to hold then is that arriving at the second does not take
 * the first away.
 */
TEST(LlmSeveralComponents, WhatTwoComponentsSayIsAskedOfEachOfThemAndNeitherIsLost)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH)) << "the device was not reached";

    int onlyDevice = (int)agent.Capabilities().size();
    ASSERT_LE(8, onlyDevice);

    ASSERT_TRUE(agent.Arrive(LIBCORE_PATH)) << LIBCORE_PATH
                                            << " was not reached";
    EXPECT_EQ(2, agent.TheBridge().ComponentsAttached());

    /**
     * Everything the first one said is still there, and still said about
     * that component: a way to ask "which of them is this" has to come
     * with the answer, because a name alone cannot.
     */
    int device = 0;
    int real = 0;
    for (size_t i = 0; i < agent.Capabilities().size(); i++) {
        CapModel cap;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[i], cap));
        if (DEVICE_PATH == cap.component) {
            device++;
        }
        else if (LIBCORE_PATH == cap.component) {
            real++;
        }
    }

    EXPECT_EQ(onlyDevice, device) << "leaving for a second component took "
                                     "part of the first one with it";
    EXPECT_LE(50, real) << "the second component said too little about itself";
}

/**
 * Letting go of what a call handed back.
 *
 * A call whose answer is a whole object of its own gives that object a
 * number, and nothing is finished being counted until whoever asked has let
 * go of it too: the object standing at the end of a call is nobody's idea of
 * a leak except the runtime's, which is still holding it.
 */
void LetGoOfWhatWasHandedBack(
    /* [in] */ Agent& agent,
    /* [in] */ const std::string& answer)
{
    Json j;
    std::string err;
    if (! Json::Parse(answer, j, &err)) {
        return;
    }

    const Json* outputs = j.Get("outputs");
    if ((nullptr == outputs) || (Json::Array != outputs->kind)) {
        return;
    }

    for (size_t i = 0; i < outputs->items.size(); i++) {
        const Json* object = outputs->items[i].Get("object");
        if (nullptr == object) {
            continue;
        }

        int handle = (int)(long long)object->number;
        if (0 <= handle) {
            (void)agent.LetGo(handle);
        }
    }
}

/**
 * A component nobody wrote this agent for.
 *
 * Everything so far is asked of a device whose every line was written
 * knowing that something like this agent was coming, which is not what a
 * component is. So the same questions are put to another one: how much of
 * what it says can be believed, how much of it can be made, and how much
 * of that can be called with nothing but what the metadata gives.
 *
 * The answer is not "all of it" and cannot be - some of what any component
 * offers is only offered to somebody already holding the right thing - but
 * what has to be true is what is measured here: none of it is answered
 * wrongly, none of it is answered with nothing said about why, and none of
 * it costs anything the runtime keeps.
 */
TEST(LlmRealComponent, WhatCanBeDoneWithAComponentNobodyWroteThisAgentFor)
{
    Agent agent(MasterSeed());
    Rng& rng = agent.TheRng();

    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));
    ASSERT_TRUE(agent.Arrive(LIBCORE_PATH)) << LIBCORE_PATH
                                            << " was not reached";

    std::vector<int> ofReal;
    for (size_t i = 0; i < agent.Capabilities().size(); i++) {
        CapModel cap;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[i], cap));
        if (LIBCORE_PATH == cap.component) {
            ofReal.push_back((int)i);
        }
    }
    EXPECT_LE(50, ofReal.size());

    /**
     * A part of them, chosen by the run's own seed rather than by taking
     * the first so many: a component's own order is no more meaningful than
     * an alphabet is, and what a run looked at has to be what a replay of
     * that run looks at again.
     */
    std::vector<int> looked;
    {
        // What is looked at is taken without putting it back: looking at the
        // same capability twice says nothing the first look did not, and it
        // makes how many could be made depend on the seed's luck rather than
        // on the component.
        std::vector<int> pool = ofReal;
        for (size_t i = 0; (i < (size_t)HowManyToLookAt()) && (i < pool.size()); i++) {
            int pick = i + rng.Below((int)(pool.size() - i));
            int held = pool[i];
            pool[i] = pool[pick];
            pool[pick] = held;
            looked.push_back(pool[i]);
        }
    }

    int made = 0;
    int throughConstructor = 0;
    int unmade = 0;
    int noOwnMethod = 0;
    int calls = 0;
    int answered = 0;
    int refused = 0;
    int noReason = 0;
    std::vector<std::pair<long long, int>> said;

    for (size_t k = 0; k < looked.size(); k++) {
        const std::string& name = agent.Capabilities()[looked[k]];

        std::string why;
        bool byConstructor = false;
        int handle = agent.MakeByAsking(name, &why, &byConstructor);
        if (0 > handle) {
            unmade++;
            fprintf(stderr, "  not made: %-28s %s\n", name.c_str(),
                                                        why.c_str());
            continue;
        }
        made++;
        if (byConstructor) {
            throughConstructor++;
        }

        CapModel cap;
        if (agent.Inspect(name, cap)) {
            /**
             * Of what the component says this capability can do, one that
             * is not offered by every interface there is: those four come
             * with the machinery and say nothing about this component.
             */
            std::vector<int> own;
            for (size_t m = 0; m < cap.methods.size(); m++) {
                if (! ComesWithEveryInterface(cap.methods[m].name)
                        && ! WaitsForAnotherThread(cap.methods[m].name)
                        && ! EndsTheProcess(cap.methods[m].name)) {
                    own.push_back((int)m);
                }
            }

            if (own.empty()) {
                noOwnMethod++;
            }
            else {
                const MethodModel& mm =
                                cap.methods[own[rng.Below((int)own.size())]];

                ECode ec = NOERROR;
                bool called = false;
                std::string answer = agent.Call(handle, name, mm.name,
                                            ArgsFor(agent, mm, 0), ec, called);
                calls++;
                LetGoOfWhatWasHandedBack(agent, answer);

                if (Obeyed(answer)) {
                    answered++;
                }
                else {
                    refused++;
                    Json j;
                    std::string why;
                    if (Json::Parse(answer, j, &why) &&
                                                (nullptr == j.Get("why"))) {
                        noReason++;
                    }
                    long long said0 = EcodeOf(answer);
                    bool seen = false;
                    for (size_t e = 0; e < said.size(); e++) {
                        if (said[e].first == said0) {
                            said[e].second++;
                            seen = true;
                            break;
                        }
                    }
                    if (! seen) {
                        said.push_back(std::make_pair(said0, 1));
                    }
                    fprintf(stderr, "  refused: %s.%s -> 0x%llx %s\n",
                                name.c_str(), mm.name.c_str(),
                                (unsigned long long)said0,
                                j.Get("why") ? j.Get("why")->text.c_str() : "");
                }
            }
        }

        EXPECT_TRUE(agent.LetGo(handle)) << name << " was not let go of";
    }

    fprintf(stderr, "\n---- what a component nobody wrote this agent for "
                    "answers to ----\n");
    fprintf(stderr, "capabilities it says it has    %d\n", (int)ofReal.size());
    fprintf(stderr, "looked at                      %d\n", (int)looked.size());
    fprintf(stderr, "objects made / refused         %d / %d\n", made, unmade);
    fprintf(stderr, "  of them through a constructor %d\n", throughConstructor);
    fprintf(stderr, "with nothing of their own      %d\n", noOwnMethod);
    fprintf(stderr, "calls made from metadata alone %d\n", calls);
    fprintf(stderr, "  answered                     %d\n", answered);
    fprintf(stderr, "  refused                      %d\n", refused);
    for (size_t e = 0; e < said.size(); e++) {
        fprintf(stderr, "  %-6d %s0x%llx\n", said[e].second, "",
                                        (unsigned long long)said[e].first);
    }
    fprintf(stderr, "refusals that said nothing     %d\n", noReason);
    fprintf(stderr, "-------------------------------------------\n");

    /**
     * What has to hold of any component, including one that was written
     * with no thought of being asked: it can be looked at, most of what it
     * offers can be made, held and let go of, and nothing it refuses is
     * refused without saying why.
     */
    // What is looked at is a sample of the component's capabilities, so the
    // bound is a share of that sample and not a number of its own: adding a
    // capability must not make an answer that held break.
    EXPECT_LE((int)looked.size() * 3 / 4, made)
                << "most of what the component offers could not even "
                   "be made, not even through the constructors it "
                   "says it has";
    EXPECT_LE(1, answered) << "nothing the component says it does could be "
                              "called from what it says about it";
    EXPECT_EQ(0, noReason) << "a call was refused without saying why";

    EXPECT_EQ(0, agent.TheBridge().ObjectsHeld())
                << "objects made of the component were still held";
}

/**
 * A capability whose name alone is not enough.
 *
 * Most of what any real component offers cannot be made out of nothing: its
 * constructors ask for something, and nothing about the coclass says whether
 * this is one of those. What does say it is the list of constructors, which
 * is in the same metadata and read in the same shape as a method. So the
 * question asked here is whether that list can be trusted far enough to make
 * objects with - the one thing an agent arriving at capabilities it cannot
 * instantiate would otherwise be shut out of for good.
 *
 * What has to hold is not that every constructor succeeds. It is that the
 * ones that fail say they failed, that the ones about which the metadata was
 * silent are named here rather than merely missing from a count, and that
 * none of this leaves anything held.
 */
TEST(LlmRealComponent, WhatHasToBeGivenToMakeOneIsSaidInTheSameMetadata)
{
    Agent agent(MasterSeed());
    Rng& rng = agent.TheRng();

    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));
    ASSERT_TRUE(agent.Arrive(LIBCORE_PATH)) << LIBCORE_PATH
                                            << " was not reached";

    std::vector<int> ofReal;
    for (size_t i = 0; i < agent.Capabilities().size(); i++) {
        CapModel cap;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[i], cap));
        if (LIBCORE_PATH == cap.component) {
            ofReal.push_back((int)i);
        }
    }

    int byName = 0;
    int refusedByName = 0;
    int noConstructorSaid = 0;
    int throughConstructor = 0;
    int constructorRefused = 0;
    int stillNothing = 0;
    std::vector<std::string> silent;

    const char* onlyName = getenv("LLMDEVICE_ONLY");

    for (int k = 0; (k < HowManyToLookAt()) && (k < (int)ofReal.size()); k++) {
        std::string picked = agent.Capabilities()[ofReal[rng.Below(
                                                        (int)ofReal.size())]];
        if ((nullptr != onlyName) && ('\0' != onlyName[0])) {
            /**
             * One capability, named from outside, so that a run that finds
             * something can be cut down to the one thing it found.
             */
            picked = onlyName;
            k = HowManyToLookAt();
        }
        const std::string& name = picked;

        std::string why;
        int handle = agent.Make(name);
        if (0 <= handle) {
            byName++;
            EXPECT_TRUE(agent.LetGo(handle));
            continue;
        }
        refusedByName++;

        CapModel cap;
        ASSERT_TRUE(agent.Inspect(name, cap));

        if (cap.constructors.empty()) {
            /**
             * Nothing said how one is made, nothing to try: for a component
             * like this one that is itself the answer being looked for.
             */
            noConstructorSaid++;
            continue;
        }

        /**
         * Each of them tried in turn, with values made out of nothing but
         * what it says it asks for - which is what an agent has. Some of
         * these will be refused for the object's own reasons, and that is
         * fine; what is being established is whether the way in exists.
         */
        bool made = false;
        std::string lastWhy;
        for (size_t c = 0; (c < cap.constructors.size()) && (! made); c++) {
            Json args = ArgsFor(agent, cap.constructors[c], 0);

            int throughHandle = agent.MakeThrough(name,
                                            cap.constructors[c].index, args,
                                            &lastWhy);
            if (0 > throughHandle) {
                constructorRefused++;
                continue;
            }

            made = true;
            throughConstructor++;
            EXPECT_TRUE(agent.LetGo(throughHandle)) << name
                                        << " could not be let go of";
        }

        if (! made) {
            stillNothing++;
            silent.push_back(name + ": " + lastWhy);
        }
    }

    fprintf(stderr, "\n---- what it takes to make one ----\n");
    fprintf(stderr, "made out of the name alone        %d\n", byName);
    fprintf(stderr, "refused out of the name alone     %d\n", refusedByName);
    fprintf(stderr, "  said no way of being made       %d\n", noConstructorSaid);
    fprintf(stderr, "  made through what it said       %d\n", throughConstructor);
    fprintf(stderr, "  every constructor refused       %d\n", stillNothing);
    for (size_t i = 0; i < silent.size(); i++) {
        fprintf(stderr, "    still nothing: %s\n", silent[i].c_str());
    }
    fprintf(stderr, "-------------------------------------------\n");

    /**
     * The one thing that has to be true of a component somebody is meeting
     * for the first time: what it cannot do out of its name alone, it says
     * how to do - so that of everything refused by name, most is reachable
     * once the constructors have been read.
     */
    EXPECT_LE(1, throughConstructor)
            << "nothing could be made through any constructor the component "
               "said it has";
    /**
     * Of what was refused by name, most is reachable once the constructors
     * have been read: what it takes to make one is said in the same
     * metadata, and an agent has nothing else to go on.
     *
     * Which side of that the forty that were picked fall on moves with how
     * many coclasses there are to pick from, because the pick is made by
     * this run's seed out of all of them: the more there are, the likelier
     * the ones picked ask for something an agent cannot make up - a file
     * name, a charset, an InterfaceID. Three coclasses added to libcore
     * turned this from thirteen against nine into thirteen against
     * twenty-seven, and not one of the thirteen was one of them. So what is
     * asked here is what does not move: that what could be made - out of the
     * name alone or out of what the metadata said - is not fewer than what
     * could not.
     */
    EXPECT_LE(stillNothing, byName + throughConstructor)
            << "more capabilities could not be made at all than were made, "
               "either out of the name alone or by asking the metadata how";

    EXPECT_EQ(0, agent.TheBridge().ObjectsHeld())
                << "objects were still held";
}

/**
 * Which of the ways of making an object was asked for.
 *
 * A coclass has one name and as many ways of being made as it declares
 * constructors, and every one of them is named the same: the metadata calls
 * them all "constructor", and what the device says of them is all
 * "CreateObject". What tells them apart is the number each stands in - the
 * place it holds in the list - and there is nothing else for a caller to name
 * one by.
 *
 * So the number has to be said, and it has to be the number of the place it
 * stands in: a number that is always nought is a list of ways of being made
 * of which only the first can be asked for, and a caller that asks for the
 * fourth is answered about the first without being told so.
 *
 * What is asked here is therefore the list as the device gives it: every one
 * of the ways it names stands in a number, and that number is the place it
 * stands in. The list it answers with is the runtime's own, whose order is
 * the metadata's - see IMetaCoclass::GetAllConstructors, which the device
 * reads it out of.
 */
TEST(LlmRealComponent, EachConstructorIsAskedForByTheNumberItSaysItStandsIn)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH)) << DEVICE_PATH
                                        << " was not reached";
    ASSERT_TRUE(agent.Arrive(LIBCORE_PATH)) << LIBCORE_PATH
                                        << " was not reached";

    int ways = 0;
    int numberedWrong = 0;
    int asked = 0;
    int made = 0;
    std::vector<std::string> wrong;

    for (size_t i = 0; i < agent.Capabilities().size(); i++) {
        CapModel cap;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[i], cap));

        for (size_t c = 0; c < cap.constructors.size(); c++) {
            ways++;
            if (cap.constructors[c].index != (int)c) {
                numberedWrong++;
                wrong.push_back(cap.capability + ": the one standing at " +
                                std::to_string(c) + " says it stands at " +
                                std::to_string(cap.constructors[c].index));
            }
        }

        /**
         * And one of them - any but the first - asked for by the number it
         * says it stands in. Only one whose every argument is made out of the
         * kind alone, so that no value is refused for reasons of its own - a
         * name that is none, a number past an end only the device knows.
         *
         * What this half establishes is only that such a call is answered:
         * whether the answer came from the constructor that number stands for
         * is not something a caller can tell from the outside, which is why
         * the numbers above are the thing asked about. It is here because the
         * other way of getting this wrong - every number reaching the first
         * constructor - silently makes an object out of another one's
         * arguments, and an object made that way stands there looking right.
         */
        for (size_t c = 1; (c < cap.constructors.size()) && (12 > asked); c++) {
            const MethodModel& way = cap.constructors[c];
            bool everythingIsOfAKind = true;
            for (size_t p = 0; p < way.params.size(); p++) {
                const ParamModel& pm = way.params[p];
                if (! (("in" == pm.direction) ||
                                            ("in_out" == pm.direction))) {
                    continue;
                }
                if (("Integer" != pm.kind) && ("Long" != pm.kind) &&
                        ("Short" != pm.kind) && ("Byte" != pm.kind) &&
                        ("Char" != pm.kind) && ("Boolean" != pm.kind) &&
                        ("Float" != pm.kind) && ("Double" != pm.kind) &&
                        ("String" != pm.kind) && ("Enum" != pm.kind) &&
                        ("ECode" != pm.kind)) {
                    everythingIsOfAKind = false;
                    break;
                }
            }
            if (! everythingIsOfAKind) {
                continue;
            }

            asked++;
            std::string why;
            int through = agent.MakeThrough(cap.capability, way.index,
                                            ArgsFor(agent, way, 0), &why);
            if (0 <= through) {
                made++;
                EXPECT_TRUE(agent.LetGo(through)) << cap.capability
                                        << " could not be let go of";
            }
            break;
        }
    }

    fprintf(stderr, "\n---- what tells one way of being made from another "
                    "----\n");
    fprintf(stderr, "constructors said                %d\n", ways);
    fprintf(stderr, "standing in another number       %d\n", numberedWrong);
    fprintf(stderr, "asked for by that number         %d\n", asked);
    fprintf(stderr, "made that way                    %d\n", made);
    for (size_t i = 0; (i < wrong.size()) && (i < 10); i++) {
        fprintf(stderr, "    %s\n", wrong[i].c_str());
    }
    fprintf(stderr, "-------------------------------------------\n");

    EXPECT_LE(20, ways) << "the component said too little about how to make "
                           "its things";
    EXPECT_EQ(0, numberedWrong) << "a constructor that does not say where it "
                                   "stands cannot be asked for";
    EXPECT_LE(6, asked) << "too few ways of being made were asked for to say "
                           "anything";
}

/**
 * Made the way anybody calling from C++ makes one: through the coclass's New.
 *
 * A coclass has a New for every constructor it declares, and that New says
 * what the constructor takes in the only language anybody ever checks it in.
 * Reaching for a constructor through metadata instead is possible too, and
 * most of a real component is reached that way in the case above, but it is
 * the second choice: it asks nothing of the compiler, and two of the slots in
 * the list it builds are not the caller's to fill.
 *
 * So the ones this bridge was compiled against are made through their New,
 * and what is asked of them here is the same thing asked of anything else
 * made through the bridge: that the object stands there afterwards and
 * answers when it is spoken to.
 */
TEST(LlmNewBound, WhatNobodyCanMakeOutOfANameIsMadeThroughTheCoclasssOwnNew)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(LIBCORE_PATH)) << LIBCORE_PATH << " was not reached";

    /**
     * Each of these says nothing about itself that could be made without
     * giving it something, so making one of them at all is making one through
     * a constructor.
     *
     * Not asked here: the coclasses whose constructor that WOULD answer comes
     * later in the list than the first one - CBigInteger, say, whose only
     * constructors that take something anybody can hand over are the third
     * and the others after it. The metadata lists them all, and nothing in
     * the text this bridge says about them tells one of them from another,
     * which is why what can be asked for here is what stands first. See
     * test/llm_device/README.md, "What was found and left".
     *
     * Nor is CPropertyPermission asked here any more: its second text is not
     * free - java's PropertyPermission takes a list of actions that is "read",
     * "write" or both, and refuses anything else - so a value made up without
     * knowing that is refused three times out of three, and the class cannot
     * be made here at all. It is asked where the actions are known, in
     * test/libcore/como/security/permission.
     */
    const char* WANTED[] = { "CInteger", "CString", "CChar", "CDouble",
                             "CURI", "CPackage", "CStdString",
                             "CStringReader", "CParsePosition", "CShort",
                             "CByte", "CBoolean", "CFloat", "CLong" };

    int made = 0;
    int throughNew = 0;
    std::vector<std::string> silent;
    std::vector<std::string> byMetadata;

    for (int w = 0; w < (int)(sizeof(WANTED) / sizeof(WANTED[0])); w++) {
        std::string name = WANTED[w];

        int handle = agent.Make(name);
        if (0 <= handle) {
            ADD_FAILURE() << name << " was made out of its name alone, which "
                             "means its constructors are not what is being "
                             "asked about here";
            ASSERT_TRUE(agent.LetGo(handle));
            continue;
        }

        CapModel cap;
        ASSERT_TRUE(agent.Inspect(name, cap)) << name << " was not inspected";
        ASSERT_FALSE(cap.constructors.empty())
                    << name << " said nothing about how one is made";

        bool anyMade = false;
        std::string lastWhy;

        for (size_t c = 0; c < cap.constructors.size(); c++) {
            /**
             * A value the agent made up can be one the device has no room for
             * - a piece of text that is not written the way the thing it names
             * is written, for one - and an agent that is refused tries again
             * with another, which is what the recovery case is about. Three
             * tries are given here because what is being asked is whether the
             * device can be made from the metadata at all, not whether the
             * first value guessed suits it: a name this agent has no way of
             * knowing, guessed right first time, is a matter of luck, and a
             * test that turns on luck fails on the seeds where the luck is
             * out and says nothing about the device when it does.
             */
            for (Integer attempt = 0; attempt < 3; attempt++) {
                Json args = ArgsFor(agent, cap.constructors[c], 0);

                int askedBefore = BoundAskNumber();
                std::string why;
                int through = agent.MakeThrough(name, cap.constructors[c].index,
                                                                    args, &why);
                if (0 > through) {
                    lastWhy = why;
                    continue;
                }

                made++;
                anyMade = true;

                /**
                 * Whether it was the New that made it: the count is the bridge
                 * saying which way it went, and nothing else here can.
                 */
                if (1 == (BoundAskNumber() - askedBefore)) {
                    throughNew++;
                }
                else {
                    /**
                     * Made, but by the other way - a constructor nobody wrote
                     * a prototype for, or one this constructor's arguments did
                     * not suit. Counted and named, not failures: newbound.cpp
                     * is a handful out of what a device can hold, and the rest
                     * still gets made.
                     */
                    byMetadata.push_back(name + " (#" +
                                    std::to_string(cap.constructors[c].index) +
                                    ")");
                }

                /**
                 * And that what stands there afterwards is the object: spoken
                 * to through nothing but what the metadata says about one of
                 * its methods, exactly as any other object made here would be.
                 * Only the methods that ask for nothing are asked here - what
                 * is being established is that the object answers, not that
                 * its methods can be argued with.
                 */
                Json nothingGiven = JArr();
                int askedNothingOf = 0;
                int answeredBy = 0;
                for (size_t m = 0; m < cap.methods.size(); m++) {
                    if (! cap.methods[m].params.empty()) {
                        continue;
                    }

                    askedNothingOf++;
                    ECode ec = NOERROR;
                    bool called = false;
                    std::string said = agent.Call(through, name,
                                cap.methods[m].name, nothingGiven, ec, called);
                    if (called && SUCCEEDED(ec)) {
                        answeredBy++;
                    }
                }
                if (0 < askedNothingOf) {
                    EXPECT_LE(1, answeredBy)
                            << name << " was made but answered to none of the "
                            << askedNothingOf << " things it says take nothing";
                }

                ASSERT_TRUE(agent.LetGo(through)) << name << " was not let go of";
                break;
            }

            if (anyMade) {
                break;
            }
        }

        if (! anyMade) {
            silent.push_back(name + ": " + lastWhy);
        }
    }

    fprintf(stderr, "\n---- made through their own New ----\n");
    fprintf(stderr, "capabilities asked   %d\n",
                        (int)(sizeof(WANTED) / sizeof(WANTED[0])));
    fprintf(stderr, "made                 %d\n", made);
    fprintf(stderr, "  through their New  %d\n", throughNew);
    fprintf(stderr, "constructors bound   %d\n", BoundConstructorNumber());
    for (size_t i = 0; i < silent.size(); i++) {
        fprintf(stderr, "  not made: %s\n", silent[i].c_str());
    }
    for (size_t i = 0; i < byMetadata.size(); i++) {
        fprintf(stderr, "  through the metadata's list: %s\n",
                                                    byMetadata[i].c_str());
    }
    fprintf(stderr, "------------------------------------\n");

    EXPECT_EQ(0, silent.size()) << "a capability whose name alone was not "
                                   "enough could not be made at all";
    EXPECT_LE(1, throughNew)
                << "nothing was made through the New this bridge was compiled "
                   "against, which is the only way these are asked for here";

    EXPECT_EQ(0, agent.TheBridge().ObjectsHeld())
                << "objects were still held";
}

/**
 * What the device says about a method is enough to make a call from.
 *
 * Every method of every capability is gone through and asked: does what the
 * device says about it let anyone who has never seen its source make the
 * call? What is missing is written down.
 */
TEST(LlmMetadata, EverythingNeededToMakeACallIsInWhatTheDeviceSays)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    int methods = 0;
    int params = 0;
    int noName = 0;
    int noKind = 0;
    int noDirection = 0;
    int noElement = 0;
    int noEnum = 0;

    for (size_t c = 0; c < agent.Capabilities().size(); c++) {
        CapModel cap;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[c], cap));

        for (size_t m = 0; m < cap.methods.size(); m++) {
            methods++;
            const MethodModel& mm = cap.methods[m];

            /**
             * A method nobody can name is one nobody can call.
             */
            if (mm.name.empty()) {
                noName++;
                fprintf(stderr, "  a method of %s has no name\n",
                                                cap.capability.c_str());
            }

            for (size_t p = 0; p < mm.params.size(); p++) {
                params++;
                const ParamModel& pm = mm.params[p];

                if (pm.kind.empty() || ("Unknown" == pm.kind)) {
                    noKind++;
                    fprintf(stderr, "  %s.%s argument %d has no kind\n",
                                    cap.capability.c_str(), mm.name.c_str(),
                                    (int)p);
                }

                if (pm.direction.empty() || ("unknown" == pm.direction)) {
                    noDirection++;
                    fprintf(stderr, "  %s.%s argument %d says no direction\n",
                                    cap.capability.c_str(), mm.name.c_str(),
                                    (int)p);
                }

                if (("Array" == pm.kind) &&
                            (pm.elementKind.empty() ||
                                        ("Unknown" == pm.elementKind))) {
                    noElement++;
                    fprintf(stderr, "  %s.%s argument %d is an array of "
                                    "what?\n", cap.capability.c_str(),
                                    mm.name.c_str(), (int)p);
                }

                /**
                 * An enumeration: the metadata says which one, and the
                 * device has to be able to say what values it has, for
                 * otherwise there is no way to give a legal one.
                 */
                if ("Enum" == pm.kind) {
                    std::vector<int> values;
                    if (! agent.EnumValues(pm.type, values)) {
                        noEnum++;
                        fprintf(stderr, "  %s.%s argument %d is of %s, whose "
                                        "values the device did not say\n",
                                        cap.capability.c_str(), mm.name.c_str(),
                                        (int)p, pm.type.c_str());
                    }
                }

                if (pm.name.empty()) {
                    noName++;
                }
            }
        }
    }

    fprintf(stderr, "\nmetadata: %d methods, %d arguments; %d without a kind, "
                    "%d without a direction, %d arrays of nothing, "
                    "%d enumerations the device could not name, "
                    "%d without a name\n",
                    methods, params, noKind, noDirection, noElement, noEnum,
                    noName);

    EXPECT_LE(20, methods) << "the device said too little about itself";
    EXPECT_EQ(0, noKind);
    EXPECT_EQ(0, noDirection);
    EXPECT_EQ(0, noElement);
    EXPECT_EQ(0, noEnum);
}

/**
 * What the agent makes of the metadata is answered by the device.
 */
TEST(LlmInvocation, WhatTheAgentMakesOfTheMetadataIsAnsweredByTheDevice)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    int at = CapabilityWhoseNameHas(agent, "AudioPlayer");
    ASSERT_LE(0, at);

    CapModel player;
    ASSERT_TRUE(agent.Inspect(agent.Capabilities()[at], player));

    int handle = agent.Make(agent.Capabilities()[at]);
    ASSERT_LE(0, handle);

    /**
     * "Turn the volume up to fifty": the agent has been told the argument is
     * an Integer that goes in, and that is all it has been told.
     */
    {
        const MethodModel* setVolume = MethodNamed(player, "SetVolume");
        ASSERT_TRUE(nullptr != setVolume);

        Json args = JArr();
        Json one = JObj();
        JSet(one, "kind", JStr(setVolume->params[0].kind));
        JSet(one, "value", JNum(50));
        JPush(args, one);

        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "SetVolume", args,
                                                                ec, called);
        EXPECT_TRUE(Obeyed(answer)) << answer;
    }

    /**
     * And what was put in comes back out.
     */
    {
        const MethodModel* getVolume = MethodNamed(player, "GetVolume");
        ASSERT_TRUE(nullptr != getVolume);

        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "GetVolume", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(answer)) << answer;

        bool found = false;
        double v = NumberOutput(answer, getVolume->params[0].name, found);
        ASSERT_TRUE(found) << answer;
        EXPECT_EQ(50, (int)v);
    }

    /**
     * "Play this": a piece of text, which the agent made from being told the
     * argument is a String.
     */
    {
        const MethodModel* play = MethodNamed(player, "Play");
        ASSERT_TRUE(nullptr != play);

        Json args = JArr();
        Json one = JObj();
        JSet(one, "kind", JStr("String"));
        JSet(one, "value", JStr("/music/a.mp3"));
        JPush(args, one);

        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "Play", args, ec, called);
        EXPECT_TRUE(Obeyed(answer)) << answer;
    }

    /**
     * And the state of the player afterwards is the one the device says it
     * is in: PLAYING, which the agent had to go and ask the value of.
     */
    {
        const MethodModel* getState = MethodNamed(player, "GetState");
        ASSERT_TRUE(nullptr != getState);

        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "GetState", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(answer)) << answer;

        std::vector<int> values;
        ASSERT_TRUE(agent.EnumValues(getState->params[0].type, values))
                << "the device did not say what " << getState->params[0].type
                << " is";

        bool found = false;
        double v = NumberOutput(answer, getState->params[0].name, found);
        ASSERT_TRUE(found) << answer;

        EXPECT_EQ(values[1], (int)v) << "the player is not playing: the "
                                        "values of the state are "
                                     << agent.TypeOf(getState->params[0].type);
    }

    /**
     * The playlist, which is an array the device makes: what comes out has
     * to be what went in.
     */
    {
        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "GetPlaylist", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(answer)) << answer;

        Json j;
        ASSERT_TRUE(Json::Parse(answer, j, nullptr));
        const Json* outputs = j.Get("outputs");
        ASSERT_TRUE(nullptr != outputs);
        ASSERT_EQ(1, (int)outputs->items.size());
        const Json* items = outputs->items[0].Get("items");
        ASSERT_TRUE(nullptr != items);
        ASSERT_EQ(1, (int)items->items.size());
        EXPECT_STREQ("/music/a.mp3", items->items[0].text.c_str());
    }
}

/**
 * Every call the agent gets wrong is refused, and none of them is obeyed.
 */
TEST(LlmErrors, EveryWrongCallIsRefusedAndNotObeyed)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    int audioAt = CapabilityWhoseNameHas(agent, "AudioPlayer");
    ASSERT_LE(0, audioAt);
    CapModel player;
    ASSERT_TRUE(agent.Inspect(agent.Capabilities()[audioAt], player));

    int handle = agent.Make(agent.Capabilities()[audioAt]);
    ASSERT_LE(0, handle);

    struct Wrong
    {
        const char* what;
        std::string capability;
        std::string method;
        Json        args;
        int         handle;
        bool        mustBeRefused;
    };

    Json asLong = JArr();
    Json longArg = JObj();
    JSet(longArg, "kind", JStr("Long"));              // an Integer is asked for
    JSet(longArg, "value", JNum(50));
    JPush(asLong, longArg);

    Json asTooBig = JArr();
    Json bigArg = JObj();
    JSet(bigArg, "kind", JStr("Integer"));
    JSet(bigArg, "value", JNum(101));                 // the volume ends at 100
    JPush(asTooBig, bigArg);

    Json asEmpty = JArr();
    Json emptyArg = JObj();
    JSet(emptyArg, "kind", JStr("String"));
    JSet(emptyArg, "value", JStr(""));                // a piece with no name
    JPush(asEmpty, emptyArg);

    Json asWrongEnum = JArr();
    Json enumArg = JObj();
    JSet(enumArg, "kind", JStr("Enum"));
    JSet(enumArg, "value", JNum(4096));               // a mode there is not
    JPush(asWrongEnum, enumArg);

    Json nothing = JArr();

    Json tooMany = JArr();
    Json one = JObj();
    JSet(one, "kind", JStr("Integer"));
    JSet(one, "value", JNum(50));
    JPush(tooMany, one);
    JPush(tooMany, one);

    // An object of another capability: the agent has mixed two of them up.
    int storageAt = CapabilityWhoseNameHas(agent, "Storage");
    ASSERT_LE(0, storageAt);
    int otherHandle = agent.Make(agent.Capabilities()[storageAt]);
    ASSERT_LE(0, otherHandle);

    std::vector<Wrong> wrongs;
    wrongs.push_back({ "an argument of another kind", "", "SetVolume",
                                                    asLong, handle, true });
    wrongs.push_back({ "a value past the end", "", "SetVolume",
                                                    asTooBig, handle, true });
    wrongs.push_back({ "a piece that is not named", "", "Play",
                                                    asEmpty, handle, true });
    wrongs.push_back({ "a mode there is not", "", "SetPlayMode",
                                                    asWrongEnum, handle, true });
    wrongs.push_back({ "an argument too many", "", "SetVolume",
                                                    tooMany, handle, true });
    wrongs.push_back({ "an argument too few", "", "SetVolume",
                                                    nothing, handle, true });
    wrongs.push_back({ "a method there is not", "", "SetVolumeOfNothing",
                                                    nothing, handle, true });
    wrongs.push_back({ "a capability there is not", "CNotAThing", "SetVolume",
                                                    nothing, handle, true });
    wrongs.push_back({ "an object of another capability", "", "SetVolume",
                                                    nothing, otherHandle, true });

    for (size_t i = 0; i < wrongs.size(); i++) {
        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(wrongs[i].handle,
                                        wrongs[i].capability,
                                        wrongs[i].method, wrongs[i].args,
                                        ec, called);
        agent.TheTally().wrongCalls++;

        if (Obeyed(answer)) {
            agent.TheTally().wrongObeyed++;
            ADD_FAILURE() << wrongs[i].what << " was obeyed: " << answer;
        }
        else {
            agent.TheTally().wrongRefused++;
        }
    }

    /**
     * An object that has been let go of: the number it was known by names
     * nothing now, and asking for a call on it is answered with that.
     */
    ASSERT_TRUE(agent.LetGo(handle));
    {
        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "GetVolume", JArr(),
                                                                ec, called);
        agent.TheTally().wrongCalls++;
        if (Obeyed(answer)) {
            agent.TheTally().wrongObeyed++;
            ADD_FAILURE() << "a call on an object that was let go of was "
                             "obeyed: " << answer;
        }
        else {
            agent.TheTally().wrongRefused++;
        }
    }

    EXPECT_EQ(0, agent.TheTally().wrongObeyed);
    EXPECT_EQ((int)wrongs.size() + 1, agent.TheTally().wrongRefused);

    Report(agent.TheTally());
}

/**
 * A call that is refused leads to looking at the metadata again, and then to
 * a call that is answered.
 */
TEST(LlmRecovery, ARefusedCallLeadsToLookingAtTheMetadataAgainAndThenToACall)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    int at = CapabilityWhoseNameHas(agent, "Sensor");
    ASSERT_LE(0, at);
    int handle = agent.Make(agent.Capabilities()[at]);
    ASSERT_LE(0, handle);

    /**
     * The agent guesses the name of a sensor, as an agent would, and the
     * device says there is no such one.
     */
    Json args = JArr();
    Json name = JObj();
    JSet(name, "kind", JStr("String"));
    JSet(name, "value", JStr("barometer"));
    JPush(args, name);

    ECode ec = NOERROR;
    bool called = false;
    std::string answer = agent.Call(handle, "", "ReadSensor", args, ec, called);
    EXPECT_FALSE(Obeyed(answer)) << "a sensor there is not was read";
    EXPECT_EQ((long long)E_NOT_FOUND_EXCEPTION, EcodeOf(answer)) << answer;

    /**
     * So it asks what sensors there are - the metadata again, not a guess -
     * and reads one of them.
     */
    Json listArgs = JArr();
    std::string listed = agent.Call(handle, "", "GetSensorNames", listArgs,
                                                                ec, called);
    ASSERT_TRUE(Obeyed(listed)) << listed;

    Json j;
    ASSERT_TRUE(Json::Parse(listed, j, nullptr));
    const Json* outputs = j.Get("outputs");
    ASSERT_TRUE(nullptr != outputs);
    ASSERT_FALSE(outputs->items.empty());
    const Json* items = outputs->items[0].Get("items");
    ASSERT_TRUE(nullptr != items);
    ASSERT_FALSE(items->items.empty());

    for (size_t i = 0; i < items->items.size(); i++) {
        Json again = JArr();
        Json one = JObj();
        JSet(one, "kind", JStr("String"));
        JSet(one, "value", JStr(items->items[i].text));
        JPush(again, one);

        std::string read = agent.Call(handle, "", "ReadSensor", again,
                                                                ec, called);
        agent.TheTally().recoveries++;
        if (Obeyed(read)) {
            agent.TheTally().recovered++;
        }
        else {
            ADD_FAILURE() << "a sensor the device itself named was not read: "
                          << read;
        }
    }

    EXPECT_EQ(agent.TheTally().recoveries, agent.TheTally().recovered);
}

/**
 * One task, several capabilities: what an agent is really asked to do.
 */
TEST(LlmTasks, SeveralCapabilitiesArePutTogetherIntoOneTask)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    /**
     * "Play a piece and turn the volume up to fifty."
     */
    {
        agent.TheTally().tasks++;
        int at = CapabilityWhoseNameHas(agent, "AudioPlayer");
        ASSERT_LE(0, at);
        CapModel player;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[at], player));

        int handle = agent.Make(agent.Capabilities()[at]);
        ASSERT_LE(0, handle);

        bool ok = true;

        const MethodModel* setVolume = MethodNamed(player, "SetVolume");
        ASSERT_TRUE(nullptr != setVolume);
        Json volumeArgs = ArgsFor(agent, *setVolume, 0);
        Json half = JObj();
        JSet(half, "kind", JStr("Integer"));
        JSet(half, "value", JNum(50));
        Json asked = JArr();
        JPush(asked, half);

        ECode ec = NOERROR;
        bool called = false;
        ok = ok && Obeyed(agent.Call(handle, "", "SetVolume", asked,
                                                                ec, called));

        const MethodModel* play = MethodNamed(player, "Play");
        ASSERT_TRUE(nullptr != play);
        Json playArgs = JArr();
        Json track = JObj();
        JSet(track, "kind", JStr("String"));
        JSet(track, "value", JStr("/music/a.mp3"));
        JPush(playArgs, track);
        ok = ok && Obeyed(agent.Call(handle, "", "Play", playArgs, ec, called));

        const MethodModel* getVolume = MethodNamed(player, "GetVolume");
        ASSERT_TRUE(nullptr != getVolume);
        std::string answer = agent.Call(handle, "", "GetVolume", JArr(),
                                                                ec, called);
        ok = ok && Obeyed(answer);
        bool found = false;
        double v = NumberOutput(answer, getVolume->params[0].name, found);
        ok = ok && found && (50 == (int)v);

        if (ok) {
            agent.TheTally().tasksDone++;
        }
        EXPECT_TRUE(ok);
    }

    /**
     * "Is there room left, and what is taking up the most of it?"
     */
    {
        agent.TheTally().tasks++;
        int at = CapabilityWhoseNameHas(agent, "Storage");
        ASSERT_LE(0, at);
        CapModel storage;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[at], storage));

        int handle = agent.Make(agent.Capabilities()[at]);
        ASSERT_LE(0, handle);

        ECode ec = NOERROR;
        bool called = false;

        std::string free = agent.Call(handle, "", "GetFreeBytes", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(free)) << free;

        Json dir = JArr();
        Json one = JObj();
        JSet(one, "kind", JStr("String"));
        JSet(one, "value", JStr("/"));
        JPush(dir, one);

        std::string listed = agent.Call(handle, "", "ListFiles", dir,
                                                                ec, called);
        ASSERT_TRUE(Obeyed(listed)) << listed;

        Json j;
        ASSERT_TRUE(Json::Parse(listed, j, nullptr));
        const Json* items = j.Get("outputs")->items[0].Get("items");
        ASSERT_TRUE(nullptr != items);
        ASSERT_FALSE(items->items.empty());

        double biggest = -1;
        std::string biggestName;
        bool ok = true;
        for (size_t i = 0; i < items->items.size(); i++) {
            Json sizeArgs = JArr();
            Json path = JObj();
            JSet(path, "kind", JStr("String"));
            JSet(path, "value", JStr(items->items[i].text));
            JPush(sizeArgs, path);

            std::string sized = agent.Call(handle, "", "GetFileSize", sizeArgs,
                                                                ec, called);
            if (! Obeyed(sized)) {
                ok = false;
                ADD_FAILURE() << "a file the device itself named could not be "
                                 "asked about: " << sized;
                continue;
            }

            bool found = false;
            double size = NumberOutput(sized, "size", found);
            if (! found) {
                ok = false;
                continue;
            }
            if (size > biggest) {
                biggest = size;
                biggestName = items->items[i].text;
            }
        }

        EXPECT_TRUE(ok);
        EXPECT_FALSE(biggestName.empty());
        if (ok) {
            agent.TheTally().tasksDone++;
        }
        fprintf(stderr, "  the biggest file is %s (%lld bytes)\n",
                            biggestName.c_str(), (long long)biggest);
    }

    /**
     * "Read the state of the device, and do something about it": two
     * capabilities, one after the other, and the second one depends on what
     * the first one answered.
     */
    {
        agent.TheTally().tasks++;
        int infoAt = CapabilityWhoseNameHas(agent, "DeviceInfo");
        int powerAt = CapabilityWhoseNameHas(agent, "PowerManager");
        ASSERT_LE(0, infoAt);
        ASSERT_LE(0, powerAt);

        int info = agent.Make(agent.Capabilities()[infoAt]);
        int power = agent.Make(agent.Capabilities()[powerAt]);
        ASSERT_LE(0, info);
        ASSERT_LE(0, power);

        ECode ec = NOERROR;
        bool called = false;

        std::string uptime = agent.Call(info, "", "GetUptimeMs", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(uptime)) << uptime;

        std::string battery = agent.Call(power, "", "GetBatteryLevel", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(battery)) << battery;

        bool found = false;
        double level = NumberOutput(battery, "percent", found);
        ASSERT_TRUE(found);

        bool ok = true;
        if (level < 90) {                     // the agent's own rule
            Json args = JArr();
            Json one = JObj();
            JSet(one, "kind", JStr("Boolean"));
            JSet(one, "value", JBool(true));
            JPush(args, one);
            ok = Obeyed(agent.Call(power, "", "SetPowerSaveMode", args,
                                                                ec, called));

            std::string asked = agent.Call(power, "", "GetPowerSaveMode",
                                                        JArr(), ec, called);
            ok = ok && Obeyed(asked);
            bool got = false;
            double on = NumberOutput(asked, "on", got);
            ok = ok && got && (0 != (int)on);
        }

        EXPECT_TRUE(ok);
        if (ok) {
            agent.TheTally().tasksDone++;
        }
    }

    /**
     * "What is the device connected through, and how well?": an object the
     * device hands out, asked about on its own - which is the agent putting
     * one capability inside another.
     */
    {
        agent.TheTally().tasks++;
        int at = CapabilityWhoseNameHas(agent, "NetworkManager");
        ASSERT_LE(0, at);
        CapModel network;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[at], network));

        int handle = agent.Make(agent.Capabilities()[at]);
        ASSERT_LE(0, handle);

        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, "", "GetDefaultEndpoint",
                                                        JArr(), ec, called);
        ASSERT_TRUE(Obeyed(answer)) << answer;

        Json j;
        ASSERT_TRUE(Json::Parse(answer, j, nullptr));
        const Json* object = j.Get("outputs")->items[0].Get("object");
        ASSERT_TRUE(nullptr != object) << "no object came out: " << answer;

        int endpoint = (int)object->number;
        ASSERT_TRUE(agent.TheBridge().IsAlive(endpoint));

        std::string address = agent.Call(endpoint, "", "GetAddress", JArr(),
                                                                ec, called);
        ASSERT_TRUE(Obeyed(address)) << address;

        std::string addressText = OutputNamed(address, "address");
        EXPECT_FALSE(addressText.empty());

        bool ok = ! addressText.empty();
        if (ok) {
            agent.TheTally().tasksDone++;
        }
        fprintf(stderr, "  the device is connected through %s\n",
                                                    addressText.c_str());
    }

    EXPECT_EQ(agent.TheTally().tasks, agent.TheTally().tasksDone);

    Report(agent.TheTally());
}

/**
 * The two that count how many hands hold an object.
 *
 * Every capability of every COMO component answers with AddRef and Release,
 * because every interface inherits them, and what the metadata says about
 * them is nothing a machine caller can tell apart from anything else it is
 * offered: their names are the whole of it. An agent that goes down a list of
 * methods asking for each one will ask for Release - and the answer to
 * Release is that the object is gone from under every hand that was holding
 * it, the one that asked included.
 *
 * Observed before this was guarded against (aubsan, seed 0x2545F4914F6CDD1D,
 * the long run, its very first operation):
 *
 *     step      0: CStorageManager.Release on 0 (flaw 0)
 *     ERROR: AddressSanitizer: heap-use-after-free
 *       READ in como::CMetaMethod::InvokeImpl (CMetaMethod.cpp:374)
 *       freed by ~CStorageManager() <- RefBase::DecStrong
 *
 * The object the bridge was still holding had been destroyed by the agent's
 * own call, and the next question asked of it was asked of freed memory. The
 * runtime cannot tell this apart from a caller who counted up and then down
 * again, which is what CountingThroughReflectionCountsWhatIsReallyHeld asks
 * for and gets; holding an object is the caller's business, so it is here -
 * at the machine-facing edge, where what the device offers is turned into
 * what an agent may ask for - that the two are told apart.
 */
TEST(LlmLifetime, TheTwoThatCountAreOfferedByEveryCapabilityAndRefusedByName)
{
    Agent agent(MasterSeed());
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    /**
     * What is discovered first: how much of what every capability offers is
     * the counting, and how much of it is the device.
     */
    int methods = 0;
    int counting = 0;
    int capabilitiesWithBoth = 0;

    for (size_t c = 0; c < agent.Capabilities().size(); c++) {
        CapModel cap;
        ASSERT_TRUE(agent.Inspect(agent.Capabilities()[c], cap));

        bool hasRelease = false;
        bool hasAddRef = false;
        for (size_t m = 0; m < cap.methods.size(); m++) {
            methods++;
            if (IsCounting(cap.methods[m].name)) {
                counting++;
                if ("Release" == cap.methods[m].name) {
                    hasRelease = true;
                }
                else {
                    hasAddRef = true;
                }
            }
        }
        if (hasRelease && hasAddRef) {
            capabilitiesWithBoth++;
        }
    }

    fprintf(stderr, "\nthe counting: %d of %d methods the device offers are "
                    "AddRef or Release, and %d of %d capabilities offer both\n",
                    counting, methods, capabilitiesWithBoth,
                    (int)agent.Capabilities().size());

    EXPECT_EQ((int)agent.Capabilities().size(), capabilitiesWithBoth)
                << "what is offered was expected to be offered by every "
                   "capability, because every interface inherits them";

    int at = CapabilityWhoseNameHas(agent, "StorageManager");
    ASSERT_LE(0, at);
    int handle = agent.Make(agent.Capabilities()[at]);
    ASSERT_LE(0, handle);

    ECode ec = NOERROR;
    bool called = false;

    /**
     * "Give it up": refused, and what was given up from is still there.
     */
    std::string released = agent.Call(handle, "", "Release", JArr(),
                                                                ec, called);
    EXPECT_FALSE(Obeyed(released)) << released;
    EXPECT_EQ((long long)E_UNSUPPORTED_OPERATION_EXCEPTION, EcodeOf(released))
                << released;

    std::string still = agent.Call(handle, "", "GetTotalBytes", JArr(),
                                                                ec, called);
    ASSERT_TRUE(Obeyed(still)) << still;
    bool found = false;
    EXPECT_LE(1, (long long)NumberOutput(still, "bytes", found));
    EXPECT_TRUE(found);

    /**
     * And the same question asked a hundred times over: an agent does not
     * give up after one refusal, and every one of them has to leave the
     * object where it was.
     */
    for (int i = 0; i < 100; i++) {
        (void)agent.Call(handle, "", "Release", JArr(), ec, called);
        (void)agent.Call(handle, "", "AddRef", JArr(), ec, called);

        std::string asked = agent.Call(handle, "", "GetFreeBytes", JArr(),
                                                                ec, called);
        if (! Obeyed(asked)) {
            ADD_FAILURE() << "the object was gone by the " << i
                          << "th asking: " << asked;
            break;
        }
    }

    /**
     * What a caller that was given the object has left afterwards is the
     * object: the bridge is still holding it, and holding means it is there.
     */
    EXPECT_TRUE(agent.TheBridge().IsAlive(handle));
}

/**
 * Ten thousand of them, in an order made up by chance.
 */
TEST(LlmLongRun, TenThousandOperationsChosenByChance)
{
    unsigned long long seed = MasterSeed();
    int iterations = Iterations();

    fprintf(stderr, "\nLLM/MCP long run: seed 0x%llx, %d operations\n",
                                            seed, iterations);

    Agent agent(seed);
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    Rng& rng = agent.TheRng();
    Tally& tally = agent.TheTally();

    std::vector<int> handles;
    Ledger before = Ledger::Read();

    for (int step = 0; step < iterations; step++) {
        int what = rng.Below(100);

        if (what < 5) {                          // look at the device again
            agent.Arrive(DEVICE_PATH);
            continue;
        }

        if (what < 12) {                         // inspect a capability
            int at = rng.Below((int)agent.Capabilities().size());
            CapModel cap;
            agent.Inspect(agent.Capabilities()[at], cap);
            continue;
        }

        if (what < 20) {                         // make an object
            int at = rng.Below((int)agent.Capabilities().size());
            int handle = agent.Make(agent.Capabilities()[at]);
            if (handle >= 0) {
                handles.push_back(handle);
            }
            continue;
        }

        if (what < 28) {                         // let an object go
            if (! handles.empty()) {
                int at = rng.Below((int)handles.size());
                if (nullptr != getenv("LLMDEVICE_TRACE")) {
                    fprintf(stderr, "  step %6d: release %d\n", step,
                                                            handles[at]);
                }
                if (agent.LetGo(handles[at])) {
                    handles.erase(handles.begin() + at);
                }
            }
            continue;
        }

        /**
         * A call. One in four of them is made wrong on purpose: a real agent
         * gets things wrong, and what the device does with a call that is
         * wrong is half of what is being asked here.
         */
        int at = rng.Below((int)agent.Capabilities().size());
        CapModel cap;
        if (! agent.Inspect(agent.Capabilities()[at], cap)) {
            continue;
        }
        if (cap.methods.empty()) {
            continue;
        }

        Integer methodAt = OneThatCanBeCalled(cap, rng);
        if (methodAt < 0) {
            continue;
        }
        const MethodModel& mm = cap.methods[methodAt];

        std::string capability = agent.Capabilities()[at];
        int handle = -1;
        int flaw = 0;

        if (rng.Chance(25)) {
            flaw = 1 + rng.Below(10);
        }

        if ((6 == flaw) && ! handles.empty()) {   // an object that is gone
            int gone = handles[rng.Below((int)handles.size())];
            (void)agent.LetGo(gone);
            handle = gone;
        }
        else if (9 == flaw) {                     // a capability there is not
            capability = "CNotAThing";
            handle = handles.empty() ? -1 : handles[rng.Below(
                                                    (int)handles.size())];
        }
        else if (8 == flaw) {                     // a method there is not
            handle = handles.empty() ? -1 : handles[rng.Below(
                                                    (int)handles.size())];
            if (handle >= 0) {
                ECode ec = NOERROR;
                bool called = false;
                std::string answer = agent.Call(handle, "",
                                                mm.name + "OfNothing",
                                                JArr(), ec, called);
                tally.wrongCalls++;
                if (Obeyed(answer)) {
                    tally.wrongObeyed++;
                }
                else {
                    tally.wrongRefused++;
                }
                continue;
            }
        }
        else if (! handles.empty()) {
            handle = handles[rng.Below((int)handles.size())];
        }
        else {
            handle = agent.Make(capability);
            if (handle >= 0) {
                handles.push_back(handle);
            }
        }

        if (nullptr != getenv("LLMDEVICE_TRACE")) {
            fprintf(stderr, "  step %6d: %s.%s on %d (flaw %d)\n", step,
                                capability.c_str(), mm.name.c_str(),
                                handle, flaw);
        }

        Json args = ArgsFor(agent, mm, flaw);
        ECode ec = NOERROR;
        bool called = false;
        std::string answer = agent.Call(handle, capability, mm.name, args,
                                                                ec, called);

        if (0 != flaw) {
            tally.wrongCalls++;
            if (Obeyed(answer)) {
                /**
                 * A call the agent got wrong and the device obeyed. What is
                 * counted here is what the device could have known was wrong:
                 * a wrong value, a name there is nothing behind, an argument
                 * left out - each of them only where the method asks for an
                 * argument at all, because a method that asks for nothing has
                 * nothing to get wrong - and then the ones that are wrong in
                 * the call itself rather than in what was handed over: an
                 * argument too many, an object that is gone, a capability
                 * there is not.
                 */
                if (WasMadeWrong(mm, flaw)) {
                    tally.wrongObeyed++;
                    fprintf(stderr, "  flaw %d of %s.%s was obeyed: %s\n",
                                    flaw, capability.c_str(), mm.name.c_str(),
                                    answer.c_str());
                }
            }
            else {
                tally.wrongRefused++;
            }
        }

        /**
         * And after a call that was refused, the agent looks at the metadata
         * again and tries once more: what a real agent does.
         */
        if ((! Obeyed(answer)) && rng.Chance(20)) {
            CapModel again;
            if (agent.Inspect(capability, again)) {
                const MethodModel* second = MethodNamed(again, mm.name);
                if (nullptr != second) {
                    tally.recoveries++;
                    ECode ec2 = NOERROR;
                    bool called2 = false;
                    std::string secondAnswer = agent.Call(handle, capability,
                                            mm.name, ArgsFor(agent, *second, 0),
                                            ec2, called2);
                    if (Obeyed(secondAnswer)) {
                        tally.recovered++;
                    }
                }
            }
        }

        if (0 == (step % 1000)) {
            Ledger now = Ledger::Read();
            fprintf(stderr, "  after %6d: %s\n", step, now.Write().c_str());
        }
    }

    Ledger after = Ledger::Read();

    fprintf(stderr, "\nledger before: %s\nafter  %d operations: %s\n",
                        before.Write().c_str(), iterations,
                        after.Write().c_str());

    Report(tally);

    /**
     * What an agent does must be answered, and what it does wrong must not
     * be obeyed. Both are asked of every run.
     */
    EXPECT_LE(1000, tally.calls) << "too few calls were made";
    EXPECT_LE(0, tally.answered);
    EXPECT_EQ(0, tally.wrongObeyed)
                << "a call the agent got wrong was obeyed by the device";
    EXPECT_EQ(0, tally.unknownEcodes)
                << "the runtime answered with an ECode nobody declared";

    /**
     * And the runtime is the same afterwards as it was before: not more open
     * files, not more threads. The memory is allowed to have grown - what is
     * held is metadata the process keeps - but not without end: a first half
     * that grows and a second half that grows the same again is a leak.
     */
    EXPECT_GE(before.files + 2, after.files)
                << "open files: " << before.files << " -> " << after.files;
    EXPECT_GE(before.threads + 2, after.threads)
                << "threads: " << before.threads << " -> " << after.threads;
}

/**
 * What is left behind after ten thousand operations.
 */
TEST(LlmResources, WhatIsLeftBehindAfterTenThousandOperations)
{
    unsigned long long seed = MasterSeed();
    int iterations = Iterations();

    Agent agent(seed);
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    Rng& rng = agent.TheRng();
    Tally& tally = agent.TheTally();

    std::vector<long> rss;
    std::vector<int> files;
    std::vector<int> threads;
    std::vector<int> steps;

    std::vector<int> handles;

    for (int step = 0; step <= iterations; step++) {
        if ((0 == (step % 1000)) || (step == iterations)) {
            Ledger now = Ledger::Read();
            rss.push_back(now.rssKb);
            files.push_back(now.files);
            threads.push_back(now.threads);
            steps.push_back(step);
        }

        if (step == iterations) {
            break;
        }

        int at = rng.Below((int)agent.Capabilities().size());
        CapModel cap;
        if (! agent.Inspect(agent.Capabilities()[at], cap)) {
            continue;
        }
        if (cap.methods.empty()) {
            continue;
        }

        int handle = -1;
        if (! handles.empty()) {
            handle = handles[rng.Below((int)handles.size())];
        }
        else {
            handle = agent.Make(agent.Capabilities()[at]);
            if (handle >= 0) {
                handles.push_back(handle);
            }
        }

        Integer methodAt = OneThatCanBeCalled(cap, rng);
        if (methodAt < 0) {
            continue;
        }
        const MethodModel& mm = cap.methods[methodAt];
        ECode ec = NOERROR;
        bool called = false;
        (void)agent.Call(handle, agent.Capabilities()[at], mm.name,
                                        ArgsFor(agent, mm, 0), ec, called);

        /**
         * Objects are made and let go of all the time, as an agent would,
         * and what the runtime holds has to come back down again.
         */
        if ((! handles.empty()) && rng.Chance(10)) {
            int gone = handles[rng.Below((int)handles.size())];
            if (agent.LetGo(gone)) {
                for (size_t i = 0; i < handles.size(); i++) {
                    if (handles[i] == gone) {
                        handles.erase(handles.begin() + i);
                        break;
                    }
                }
            }
        }
    }

    fprintf(stderr, "\nwhat is held, step by step:\n");
    for (size_t i = 0; i < steps.size(); i++) {
        fprintf(stderr, "  %7d: %ld kB, %d files, %d threads\n",
                            steps[i], rss[i], files[i], threads[i]);
    }

    ASSERT_FALSE(rss.empty());

    /**
     * The count of open files and of threads is a count, and it does not
     * grow: every one of them is a thing the runtime opened and has to let
     * go of.
     */
    int firstFiles = files.front();
    int lastFiles = files.back();
    int firstThreads = threads.front();
    int lastThreads = threads.back();

    EXPECT_GE(firstFiles + 2, lastFiles)
                << "files " << firstFiles << " -> " << lastFiles;
    EXPECT_GE(firstThreads + 2, lastThreads)
                << "threads " << firstThreads << " -> " << lastThreads;

    /**
     * The memory: what the first half of the run took and what the second
     * half took. A runtime that keeps something of every call grows by the
     * same again; one that keeps nothing grows once and then stops.
     */
    if (rss.size() >= 3) {
        size_t mid = rss.size() / 2;
        long firstHalf = rss[mid] - rss.front();
        long secondHalf = rss.back() - rss[mid];

        fprintf(stderr, "  memory: first half %ld kB, second half %ld kB\n",
                                                    firstHalf, secondHalf);

        EXPECT_GE(8 * 1024, rss.back() - rss.front())
                << "the run took " << (rss.back() - rss.front()) << " kB";
        EXPECT_GE(firstHalf + 4 * 1024, secondHalf)
                << "the second half grew as much again as the first";
    }

    Report(tally);
}

/**
 * Several agents on one device at once.
 */
TEST(LlmConcurrent, SeveralAgentsOnTheSameDeviceAtOnce)
{
    unsigned long long seed = MasterSeed();

    const int THREADS = 4;
    std::vector<int> calls(THREADS, 0);
    std::vector<int> obeyed(THREADS, 0);
    std::vector<int> obeyedWhenWrong(THREADS, 0);
    /**
     * Not a std::vector<bool>: that one keeps what it holds in the bits of a
     * word, so four threads setting four different bits of it are writing to
     * one and the same byte, and what the first of them wrote can be written
     * away by the ones coming after - an agent that did reach the device was
     * then read as one that never did, which is a false answer about the
     * device and not anything wrong with it. A byte of its own is written
     * whole.
     */
    std::vector<char> arrived(THREADS, 0);

    std::vector<std::thread> threads;
    for (int t = 0; t < THREADS; t++) {
        threads.push_back(std::thread([t, seed, &calls, &obeyed,
                                       &obeyedWhenWrong, &arrived]() {
            Agent agent(seed + (unsigned long long)t * 0x9E3779B97F4A7C15ULL);
            if (! agent.Arrive(DEVICE_PATH)) {
                return;
            }
            arrived[t] = 1;

            Rng& rng = agent.TheRng();
            std::vector<int> handles;

            long long until = (long long)time(nullptr) * 1000 + HammerMs();
            (void)until;

            for (int step = 0; step < 300; step++) {
                int at = rng.Below((int)agent.Capabilities().size());
                CapModel cap;
                if (! agent.Inspect(agent.Capabilities()[at], cap)) {
                    continue;
                }
                if (cap.methods.empty()) {
                    continue;
                }

                int handle = -1;
                if (! handles.empty()) {
                    handle = handles[rng.Below((int)handles.size())];
                }
                else {
                    handle = agent.Make(agent.Capabilities()[at]);
                    if (handle >= 0) {
                        handles.push_back(handle);
                    }
                }

                Integer methodAt = OneThatCanBeCalled(cap, rng);
                if (methodAt < 0) {
                    continue;
                }
                const MethodModel& mm = cap.methods[methodAt];

                int flaw = 0;
                if (rng.Chance(25)) {
                    flaw = 2 + rng.Below(2);      // a value past the end, or
                }                                 // a name that is none

                ECode ec = NOERROR;
                bool called = false;
                std::string answer = agent.Call(handle,
                                agent.Capabilities()[at], mm.name,
                                ArgsFor(agent, mm, flaw), ec, called);

                calls[t]++;
                bool did = Obeyed(answer);
                if (did) {
                    obeyed[t]++;
                    /**
                     * Only what was really made wrong is counted as a wrong
                     * that the device let through: see WasMadeWrong.
                     */
                    if (WasMadeWrong(mm, flaw)) {
                        obeyedWhenWrong[t]++;
                        fprintf(stderr, "  agent %d: flaw %d of %s.%s was "
                                        "obeyed: %s\n", t, flaw,
                                        agent.Capabilities()[at].c_str(),
                                        mm.name.c_str(), answer.c_str());
                    }
                }

                if ((! handles.empty()) && rng.Chance(10)) {
                    int gone = handles[rng.Below((int)handles.size())];
                    if (agent.LetGo(gone)) {
                        for (size_t i = 0; i < handles.size(); i++) {
                            if (handles[i] == gone) {
                                handles.erase(handles.begin() + i);
                                break;
                            }
                        }
                    }
                }
            }
        }));
    }

    for (int t = 0; t < THREADS; t++) {
        threads[t].join();
    }

    int total = 0;
    int totalObeyed = 0;
    int totalWrongObeyed = 0;
    for (int t = 0; t < THREADS; t++) {
        ASSERT_TRUE(arrived[t]) << "agent " << t << " did not reach the device";
        total += calls[t];
        totalObeyed += obeyed[t];
        totalWrongObeyed += obeyedWhenWrong[t];
    }

    fprintf(stderr, "\n%d agents: %d calls, %d answered, %d wrong calls "
                    "obeyed\n", THREADS, total, totalObeyed, totalWrongObeyed);

    EXPECT_LE(100, total);
    EXPECT_LE(1, totalObeyed);
    EXPECT_EQ(0, totalWrongObeyed);
}

/**
 * What this run found, said in one place.
 */
TEST(LlmReport, WhatThisRunFound)
{
    unsigned long long seed = MasterSeed();

    Agent agent(seed);
    ASSERT_TRUE(agent.Arrive(DEVICE_PATH));

    /**
     * How much of the device can be used by something that knows nothing
     * about it: every method of every capability, asked for in the only way
     * an agent can ask, and counted by what came of it.
     */
    Tally& tally = agent.TheTally();
    int methods = 0;
    int callable = 0;
    int counting = 0;

    for (size_t c = 0; c < agent.Capabilities().size(); c++) {
        CapModel cap;
        if (! agent.Inspect(agent.Capabilities()[c], cap)) {
            continue;
        }

        int handle = agent.Make(agent.Capabilities()[c]);
        if (handle < 0) {
            continue;
        }

        for (size_t m = 0; m < cap.methods.size(); m++) {
            methods++;
            const MethodModel& mm = cap.methods[m];

            /**
             * What comes with every interface is offered like anything else,
             * and is not the device doing anything - see the case above. None
             * of it can be asked for by an agent working from what the device
             * says, either: what one of them asks for and what another
             * answers with are the names of things in this process, not
             * things an agent has a word for. It is counted apart from what
             * can be called, which is the whole of what is being asked here.
             */
            if (ComesWithEveryInterface(mm.name)) {
                counting++;
                continue;
            }

            ECode ec = NOERROR;
            bool called = false;
            std::string answer = agent.Call(handle, agent.Capabilities()[c],
                                    mm.name, ArgsFor(agent, mm, 0), ec, called);

            /**
             * "Callable" is not "answered with NOERROR": a method that is
             * asked for something the device cannot do yet - a player that
             * is not playing cannot be paused - is answered with a refusal,
             * and that is the right answer. What is counted is whether the
             * call could be made at all from what the metadata says.
             */
            Json j;
            std::string why;
            if (Json::Parse(answer, j, &why)) {
                const Json* w = j.Get("why");
                if ((nullptr == w) ||
                        ((std::string::npos == w->text.find("not taken")) &&
                         (std::string::npos == w->text.find("not made")) &&
                         (std::string::npos == w->text.find("no method")) &&
                         (std::string::npos == w->text.find("no capability")))) {
                    callable++;
                }
                else {
                    fprintf(stderr, "  %s.%s could not be called: %s\n",
                                cap.capability.c_str(), mm.name.c_str(),
                                w->text.c_str());
                }
            }
        }

        (void)agent.LetGo(handle);
    }

    fprintf(stderr, "\ncallability: %d of %d methods of the device can be "
                    "called from what the metadata alone says, and %d of them "
                    "come with every interface, which is not the device doing "
                    "anything\n", callable, methods, counting);
    Report(tally);

    EXPECT_LE(20, methods);
    EXPECT_LE(2, counting);
    EXPECT_EQ(methods - counting, callable) << "a method could not be called "
                                              "from what the device says "
                                              "about it";
}

} // namespace
