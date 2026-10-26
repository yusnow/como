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

// The bridge itself. Everything here is a translation: metadata into text on
// the way out, text into an argument list on the way in. What is asked of
// the runtime is never more than what the text says, and what comes back is
// never more than what the runtime answered.

#include "mcpbridge.h"
#include "newbound.h"

#include <ComoerrorHelper.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <memory>
#include <new>

namespace llmdevice {

//------------------------------------------------------------------ JSON --

const Json* Json::Get(
    /* [in] */ const std::string& key) const
{
    for (size_t i = 0; i < members.size(); i++) {
        if (members[i].first == key) {
            return &members[i].second;
        }
    }
    return nullptr;
}

static void WriteString(std::string& out, const std::string& s)
{
    out += '"';
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = (unsigned char)s[i];
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
                    out += buf;
                }
                else {
                    out += (char)c;
                }
        }
    }
    out += '"';
}

std::string Json::Write() const
{
    char num[64];

    switch (kind) {
        case Null:
            return "null";

        case Bool:
            return boolean ? "true" : "false";

        case Number:
            if (number == std::floor(number) && std::fabs(number) < 1e15) {
                snprintf(num, sizeof(num), "%.0f", number);
            }
            else {
                snprintf(num, sizeof(num), "%.6f", number);
            }
            return num;

        case Text: {
            std::string out;
            WriteString(out, text);
            return out;
        }

        case Array: {
            std::string out = "[";
            for (size_t i = 0; i < items.size(); i++) {
                if (i != 0) {
                    out += ",";
                }
                out += items[i].Write();
            }
            out += "]";
            return out;
        }

        case Object: {
            std::string out = "{";
            for (size_t i = 0; i < members.size(); i++) {
                if (i != 0) {
                    out += ",";
                }
                WriteString(out, members[i].first);
                out += ":";
                out += members[i].second.Write();
            }
            out += "}";
            return out;
        }
    }

    return "null";
}

namespace {

struct Parser
{
    const std::string& s;
    size_t at = 0;

    explicit Parser(const std::string& in)
        : s(in)
    {}

    void Skip()
    {
        while ((at < s.size()) &&
                        (0 != isspace((unsigned char)s[at]))) {
            at++;
        }
    }

    bool Literal(const char* word)
    {
        size_t n = strlen(word);
        if (s.compare(at, n, word) != 0) {
            return false;
        }
        at += n;
        return true;
    }

    bool Value(Json& out)
    {
        Skip();
        if (at >= s.size()) {
            return false;
        }

        char c = s[at];
        if ('{' == c) {
            out.kind = Json::Object;
            at++;
            Skip();
            if ((at < s.size()) && ('}' == s[at])) {
                at++;
                return true;
            }
            while (true) {
                Skip();
                if ((at >= s.size()) || ('"' != s[at])) {
                    return false;
                }
                std::string key;
                if (! Text(key)) {
                    return false;
                }
                Skip();
                if ((at >= s.size()) || (':' != s[at])) {
                    return false;
                }
                at++;
                Json value;
                if (! Value(value)) {
                    return false;
                }
                out.members.push_back(std::make_pair(key, value));
                Skip();
                if ((at < s.size()) && (',' == s[at])) {
                    at++;
                    continue;
                }
                if ((at < s.size()) && ('}' == s[at])) {
                    at++;
                    return true;
                }
                return false;
            }
        }

        if ('[' == c) {
            out.kind = Json::Array;
            at++;
            Skip();
            if ((at < s.size()) && (']' == s[at])) {
                at++;
                return true;
            }
            while (true) {
                Json value;
                if (! Value(value)) {
                    return false;
                }
                out.items.push_back(value);
                Skip();
                if ((at < s.size()) && (',' == s[at])) {
                    at++;
                    continue;
                }
                if ((at < s.size()) && (']' == s[at])) {
                    at++;
                    return true;
                }
                return false;
            }
        }

        if ('"' == c) {
            out.kind = Json::Text;
            return Text(out.text);
        }

        if (Literal("true")) {
            out.kind = Json::Bool;
            out.boolean = true;
            return true;
        }
        if (Literal("false")) {
            out.kind = Json::Bool;
            out.boolean = false;
            return true;
        }
        if (Literal("null")) {
            out.kind = Json::Null;
            return true;
        }

        // A number, which is all the kinds of number there are in JSON.
        size_t start = at;
        if ((at < s.size()) && (('-' == s[at]) || ('+' == s[at]))) {
            at++;
        }
        bool any = false;
        while ((at < s.size()) && ((0 != isdigit((unsigned char)s[at])) ||
                                    ('.' == s[at]) || ('e' == s[at]) ||
                                    ('E' == s[at]) || ('-' == s[at]) ||
                                    ('+' == s[at]))) {
            at++;
            any = true;
        }
        if (! any) {
            return false;
        }
        out.kind = Json::Number;
        out.number = strtod(s.substr(start, at - start).c_str(), nullptr);
        return true;
    }

    bool Text(std::string& out)
    {
        if ((at >= s.size()) || ('"' != s[at])) {
            return false;
        }
        at++;
        out.clear();
        while ((at < s.size()) && ('"' != s[at])) {
            if ('\\' == s[at]) {
                at++;
                if (at >= s.size()) {
                    return false;
                }
                char e = s[at++];
                switch (e) {
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'u': {
                        if (at + 4 > s.size()) {
                            return false;
                        }
                        out += (char)strtol(s.substr(at, 4).c_str(), nullptr, 16);
                        at += 4;
                        break;
                    }
                    default: out += e;
                }
            }
            else {
                out += s[at++];
            }
        }
        if ((at >= s.size()) || ('"' != s[at])) {
            return false;
        }
        at++;
        return true;
    }
};

} // namespace

bool Json::Parse(
    /* [in] */ const std::string& in,
    /* [out] */ Json& out,
    /* [out] */ std::string* err)
{
    Parser p(in);
    out = Json();
    if (! p.Value(out)) {
        if (nullptr != err) {
            *err = "not JSON at " + std::to_string(p.at);
        }
        return false;
    }
    p.Skip();
    if (p.at != in.size()) {
        if (nullptr != err) {
            *err = "text left over at " + std::to_string(p.at);
        }
        return false;
    }
    return true;
}

Json JNull()
{
    return Json();
}

Json JBool(bool v)
{
    Json j;
    j.kind = Json::Bool;
    j.boolean = v;
    return j;
}

Json JNum(double v)
{
    Json j;
    j.kind = Json::Number;
    j.number = v;
    return j;
}

Json JStr(const std::string& v)
{
    Json j;
    j.kind = Json::Text;
    j.text = v;
    return j;
}

Json JArr()
{
    Json j;
    j.kind = Json::Array;
    return j;
}

Json JObj()
{
    Json j;
    j.kind = Json::Object;
    return j;
}

void JSet(Json& obj, const std::string& key, const Json& value)
{
    for (size_t i = 0; i < obj.members.size(); i++) {
        if (obj.members[i].first == key) {
            obj.members[i].second = value;
            return;
        }
    }
    obj.members.push_back(std::make_pair(key, value));
}

void JPush(Json& arr, const Json& value)
{
    arr.items.push_back(value);
}

//------------------------------------------------------- names and kinds --

static const char* KIND_NAMES[] = {
    "Unknown", "Char", "Byte", "Short", "Integer", "Long", "Float",
    "Double", "Boolean", "String", "CoclassID", "ComponentID",
    "InterfaceID", "HANDLE", "ECode", "Enum", "Array", "Interface"
};

static const int KIND_NUMBER = (int)(sizeof(KIND_NAMES) / sizeof(KIND_NAMES[0]));

std::string NameOfKind(
    /* [in] */ int kind)
{
    if ((kind < 0) || (kind >= KIND_NUMBER)) {
        return "Unknown";
    }
    return KIND_NAMES[kind];
}

bool KindOfName(
    /* [in] */ const std::string& name,
    /* [out] */ int& kind)
{
    for (int i = 0; i < KIND_NUMBER; i++) {
        if (name == KIND_NAMES[i]) {
            kind = i;
            return true;
        }
    }
    return false;
}

/**
 * Whether the name is one of the two that count the hands an object is in.
 *
 * Every capability of every COMO component answers with them, because every
 * interface inherits them, and the only way anybody can tell what they are is
 * by their names - there is nothing else in the metadata to go by. Which is
 * why they are named here and nowhere else: that is all a machine caller has.
 */
bool IsCounting(
    /* [in] */ const std::string& name)
{
    return ("Release" == name) || ("AddRef" == name);
}

std::string NameOfAttribute(
    /* [in] */ int attr)
{
    switch (attr) {
        case 1: return "in";
        case 2: return "out";
        case 3: return "in_out";
        case 4: return "out_callee";
        default: return "unknown";
    }
}

bool ParamView::ComesIn() const
{
    return (1 == attr) || (3 == attr);
}

bool ParamView::ComesOut() const
{
    return (2 == attr) || (3 == attr) || (4 == attr);
}

//------------------------------------------------------- what is attached --

Bridge::Bridge()
{}

/**
 * What is said about one method, in one shape, whoever asks: whether it is
 * a method of an object or one of the ways of making one, what has to be
 * made of it is the same list of arguments, and there is no reason for an
 * agent to be given two ways of reading that.
 */
static Json Say(
    /* [in] */ const MethodView& mv)
{
    Json method = JObj();
    JSet(method, "name", JStr(mv.name));
    JSet(method, "signature", JStr(mv.signature));
    /**
     * The number it stands in, which is how one of these is asked for. The
     * ways of making an object of a coclass are all named the same, the
     * runtime telling them apart by the place they hold in the list it made
     * them in and by nothing else - see Bridge::CreateObjectWithArguments,
     * which is given that number. A caller handed the list without them can
     * name only the first, and is not told that it did.
     */
    JSet(method, "index", JNum((double)mv.index));
    JSet(method, "outArguments", JNum((double)mv.outNumber));
    if (IsCounting(mv.name)) {
        /**
         * Said out loud here, because the metadata does not say it: this one
         * moves the count of how many hands hold the object, and is not a
         * thing the device does.
         */
        JSet(method, "counting", JBool(true));
    }

    Json params = JArr();
    for (size_t p = 0; p < mv.params.size(); p++) {
        const ParamView& pv = mv.params[p];
        Json param = JObj();
        JSet(param, "name", JStr(pv.name));
        JSet(param, "index", JNum((double)pv.index));
        JSet(param, "kind", JStr(NameOfKind(pv.kind)));
        JSet(param, "direction", JStr(NameOfAttribute(pv.attr)));
        JSet(param, "type", JStr(pv.typeName));
        if (16 == pv.kind) {                         // Array
            JSet(param, "elementKind", JStr(NameOfKind(pv.elementKind)));
        }
        JPush(params, param);
    }
    JSet(method, "parameters", params);

    return method;
}

/**
 * What the component says about one thing that can be done to an object -
 * or one way of making one, which is what a constructor is - out of the
 * IMetaMethod both of them answer to.
 */
/**
 * The text of a name the metadata answered, which is nothing at all when
 * what it answered was nothing: a String that holds no bytes hands out no
 * characters, and a std::string cannot be made out of no characters at all -
 * it is thrown out of, which took one of these tests down the first time a
 * component answered a name this way.
 */
static std::string TextOf(
    /* [in] */ const String& text)
{
    return text.IsNull() ? std::string() : std::string(text.string());
}

static bool ViewOfMethod(
    /* [in] */ IMetaMethod* method,
    /* [out] */ MethodView& view)
{
    String mName;
    if (SUCCEEDED(method->GetName(mName))) {
        view.name = TextOf(mName);
    }
    String sig;
    if (SUCCEEDED(method->GetSignature(sig))) {
        view.signature = TextOf(sig);
    }
    Integer outNumber = 0;
    if (SUCCEEDED(method->GetOutArgumentsNumber(outNumber))) {
        view.outNumber = (int)outNumber;
    }

    Integer paramNumber = 0;
    if (FAILED(method->GetParameterNumber(paramNumber)) ||
                                                    (paramNumber <= 0)) {
        return true;
    }

    Array<IMetaParameter*> params(paramNumber);
    if (FAILED(method->GetAllParameters(params))) {
        return true;
    }

    for (Integer p = 0; p < paramNumber; p++) {
        IMetaParameter* param = params[p];
        if (nullptr == param) {
            continue;
        }

        ParamView pv;
        pv.index = (int)p;
        String pName;
        if (SUCCEEDED(param->GetName(pName))) {
            pv.name = TextOf(pName);
        }
        TypeKind pKind = TypeKind::Unknown;
        if (SUCCEEDED(param->GetTypeKind(pKind))) {
            pv.kind = (int)pKind;
        }
        IOAttribute pAttr = IOAttribute::UNKNOWN;
        if (SUCCEEDED(param->GetIOAttribute(pAttr))) {
            pv.attr = (int)pAttr;
        }
        AutoPtr<IMetaType> type;
        if (SUCCEEDED(param->GetType(type)) && (nullptr != type)) {
            String tName;
            if (SUCCEEDED(type->GetName(tName))) {
                pv.typeName = TextOf(tName);
            }
            AutoPtr<IMetaType> elemType;
            if (SUCCEEDED(type->GetElementType(elemType)) &&
                                            (nullptr != elemType)) {
                TypeKind eKind = TypeKind::Unknown;
                if (SUCCEEDED(elemType->GetTypeKind(eKind))) {
                    pv.elementKind = (int)eKind;
                }
            }
        }
        view.params.push_back(pv);
    }

    return true;
}

/**
 * What the component says about the ways there are of making one of these.
 * A capability whose constructors all ask for something cannot be made out
 * of its name alone, and that is not the component holding anything back:
 * it says what each constructor asks for, and asks nothing else of anybody
 * but that the question be put.
 */
static bool ViewOfConstructors(
    /* [in] */ IMetaCoclass* klass,
    /* [out] */ std::vector<MethodView>& views,
    /* [out] */ std::vector<AutoPtr<IMetaMethod>>& held)
{
    Integer ctorNumber = 0;
    if (FAILED(klass->GetConstructorNumber(ctorNumber)) ||
                                                    (ctorNumber <= 0)) {
        return false;
    }

    Array<IMetaConstructor*> ctors(ctorNumber);
    if (FAILED(klass->GetAllConstructors(ctors))) {
        return false;
    }

    for (Integer c = 0; c < ctorNumber; c++) {
        IMetaConstructor* ctor = ctors[c];
        if (nullptr == ctor) {
            continue;
        }

        MethodView view;
        view.index = (int)c;
        (void)ViewOfMethod(ctor, view);

        /**
         * The last two parameters the metadata reports for a constructor - an
         * InterfaceID going in and the object coming out - are not the
         * caller's: the runtime writes both of them into the list itself when
         * it makes the object (see CMetaConstructor::CreateObject). They are
         * dropped here, so that what the agent is handed is what anybody
         * calling this constructor has to give, the same list the New of the
         * coclass asks for. See CreateObjectWithArguments, whose own trimming
         * of the same pair then finds nothing left to trim.
         */
        size_t said = view.params.size();
        if (said >= 2) {
            const ParamView& last = view.params[said - 1];
            const ParamView& before = view.params[said - 2];
            if ((TypeKind::Interface == (TypeKind)last.kind) && last.ComesOut() &&
                    (TypeKind::InterfaceID == (TypeKind)before.kind) &&
                                                        before.ComesIn()) {
                view.params.resize(said - 2);
            }
        }

        Boolean Def = false;
        (void)ctor->IsDefault(Def);
        view.isDefault = (bool)Def;

        views.push_back(view);
        held.push_back(ctor);
    }

    return ! views.empty();
}

ECode Bridge::Attach(
    /* [in] */ const std::string& path)
{
    /**
     * Two calls with the same path add nothing: whatever that component had
     * to say is already here, and saying it twice makes every count a lie.
     */
    for (size_t i = 0; i < mPaths.size(); i++) {
        if (mPaths[i] == path) {
            return NOERROR;
        }
    }

    AutoPtr<IMetaComponent> comp;
    ECode ec = CoGetComponentMetadataWithPath(String(path.c_str()), nullptr, comp);
    if (FAILED(ec) || (nullptr == comp)) {
        return FAILED(ec) ? ec : E_COMPONENT_NOT_FOUND_EXCEPTION;
    }

    mPaths.push_back(path);
    mComponents.push_back(comp);

    Integer klassNumber = 0;
    if (FAILED(comp->GetCoclassNumber(klassNumber)) || (klassNumber <= 0)) {
        return NOERROR;
    }

    Array<IMetaCoclass*> klasses(klassNumber);
    if (FAILED(comp->GetAllCoclasses(klasses))) {
        return NOERROR;
    }

    for (Integer k = 0; k < klassNumber; k++) {
        IMetaCoclass* klass = klasses[k];
        if (nullptr == klass) {
            continue;
        }

        CapabilityView cap;
        String name;
        if (SUCCEEDED(klass->GetName(name))) {
            cap.coclassName = TextOf(name);
        }
        String ns;
        if (SUCCEEDED(klass->GetNamespace(ns))) {
            cap.ns = TextOf(ns);
        }
        cap.component = path;

        Integer intfNumber = 0;
        if (SUCCEEDED(klass->GetInterfaceNumber(intfNumber)) && (intfNumber > 0)) {
            Array<IMetaInterface*> intfs(intfNumber);
            if (SUCCEEDED(klass->GetAllInterfaces(intfs))) {
                for (Integer i = 0; i < intfNumber; i++) {
                    if (nullptr == intfs[i]) {
                        continue;
                    }
                    String intfName;
                    if (SUCCEEDED(intfs[i]->GetName(intfName))) {
                        cap.interfaces.push_back(TextOf(intfName));
                    }
                }
            }
        }

        /**
         * Whatever comes out of asking one coclass has to leave the two
         * tables the same length as one another: every capability stands in
         * both, at the same place, or a constructor looked up by a
         * capability's number finds somebody else's.
         */
        Integer methodNumber = 0;
        if (FAILED(klass->GetMethodNumber(methodNumber)) || (methodNumber <= 0)) {
            mCapabilities.push_back(cap);
            mCoclasses.push_back(klass);
            mMethods.push_back(std::vector<AutoPtr<IMetaMethod>>());
            mConstructors.push_back(std::vector<AutoPtr<IMetaMethod>>());
            continue;
        }

        Array<IMetaMethod*> methods(methodNumber);
        if (FAILED(klass->GetAllMethods(methods))) {
            mCapabilities.push_back(cap);
            mCoclasses.push_back(klass);
            mMethods.push_back(std::vector<AutoPtr<IMetaMethod>>());
            mConstructors.push_back(std::vector<AutoPtr<IMetaMethod>>());
            continue;
        }

        std::vector<AutoPtr<IMetaMethod>> held;
        std::vector<AutoPtr<IMetaMethod>> heldCtor;
        for (Integer m = 0; m < methodNumber; m++) {
            IMetaMethod* method = methods[m];
            if (nullptr == method) {
                continue;
            }

            MethodView view;
            view.index = (int)m;
            (void)ViewOfMethod(method, view);

            cap.methods.push_back(view);
            held.push_back(method);
        }

        /**
         * The ways there are of making one of these, which is the only thing
         * standing between an agent and most of what any real component
         * offers: a capability that answers to nothing without being handed
         * something first is not one the component has no way of making -
         * it is one whose name alone is not enough, and saying so is what
         * its constructors do.
         */
        if (! ViewOfConstructors(klass, cap.constructors, heldCtor)) {
            mConstructors.push_back(std::vector<AutoPtr<IMetaMethod>>());
        }
        else {
            mConstructors.push_back(heldCtor);
        }

        mCapabilities.push_back(cap);
        mCoclasses.push_back(klass);
        mMethods.push_back(held);
    }

    Integer enumNumber = 0;
    if (SUCCEEDED(comp->GetEnumerationNumber(enumNumber)) && (enumNumber > 0)) {
        Array<IMetaEnumeration*> enums(enumNumber);
        if (SUCCEEDED(comp->GetAllEnumerations(enums))) {
            for (Integer e = 0; e < enumNumber; e++) {
                if (nullptr == enums[e]) {
                    continue;
                }
                EnumView view;
                String eName;
                if (SUCCEEDED(enums[e]->GetName(eName))) {
                    view.name = TextOf(eName);
                }
                Integer enumrNumber = 0;
                if (SUCCEEDED(enums[e]->GetEnumeratorNumber(enumrNumber)) &&
                                                        (enumrNumber > 0)) {
                    Array<IMetaEnumerator*> enumrs(enumrNumber);
                    if (SUCCEEDED(enums[e]->GetAllEnumerators(enumrs))) {
                        for (Integer r = 0; r < enumrNumber; r++) {
                            if (nullptr == enumrs[r]) {
                                continue;
                            }
                            String rName;
                            Integer rValue = 0;
                            (void)enumrs[r]->GetName(rName);
                            (void)enumrs[r]->GetValue(rValue);
                            view.enumerators.push_back(
                                        std::make_pair(TextOf(rName), (int)rValue));
                        }
                    }
                }
                mEnums.push_back(view);
            }
        }
    }

    return NOERROR;
}

void Bridge::Detach()
{
    mObjects.clear();
    mNextHandle = 0;
    mMethods.clear();
    mConstructors.clear();
    mCoclasses.clear();
    mCapabilities.clear();
    mEnums.clear();
    mComponents.clear();
    mPaths.clear();
}

int Bridge::ComponentsAttached() const
{
    return (int)mComponents.size();
}

bool Bridge::IsAttached() const
{
    return (! mComponents.empty()) && (! mCapabilities.empty());
}

const std::vector<CapabilityView>& Bridge::Capabilities() const
{
    return mCapabilities;
}

int Bridge::ObjectsHeld() const
{
    int held = 0;
    for (std::map<int, Slot>::const_iterator it = mObjects.begin();
                                            it != mObjects.end(); ++it) {
        if (it->second.alive) {
            held++;
        }
    }
    return held;
}

int Bridge::ObjectsMade() const
{
    return mObjectsMade;
}

bool Bridge::CapabilityIndex(
    /* [in] */ const std::string& coclassName,
    /* [out] */ int& index) const
{
    for (size_t i = 0; i < mCapabilities.size(); i++) {
        if (mCapabilities[i].coclassName == coclassName) {
            index = (int)i;
            return true;
        }
    }
    return false;
}

bool Bridge::MethodIndex(
    /* [in] */ int capabilityIndex,
    /* [in] */ const std::string& methodName,
    /* [out] */ int& index) const
{
    if ((capabilityIndex < 0) ||
                (capabilityIndex >= (int)mCapabilities.size())) {
        return false;
    }

    const std::vector<MethodView>& methods =
                                mCapabilities[capabilityIndex].methods;
    for (size_t i = 0; i < methods.size(); i++) {
        if (methods[i].name == methodName) {
            index = (int)i;
            return true;
        }
    }
    return false;
}

//------------------------------------------------------- the MCP tools ----

std::string Bridge::ListCapabilities()
{
    Json answer = JObj();
    Json list = JArr();

    for (size_t i = 0; i < mCapabilities.size(); i++) {
        Json cap = JObj();
        JSet(cap, "capability", JStr(mCapabilities[i].coclassName));
        JSet(cap, "namespace", JStr(mCapabilities[i].ns));
        JSet(cap, "component", JStr(mCapabilities[i].component));
        JSet(cap, "methods", JNum((double)mCapabilities[i].methods.size()));

        Json intfs = JArr();
        for (size_t k = 0; k < mCapabilities[i].interfaces.size(); k++) {
            JPush(intfs, JStr(mCapabilities[i].interfaces[k]));
        }
        JSet(cap, "interfaces", intfs);

        JPush(list, cap);
    }

    JSet(answer, "capabilities", list);
    JSet(answer, "count", JNum((double)mCapabilities.size()));
    return answer.Write();
}

std::string Bridge::InspectCapability(
    /* [in] */ const std::string& coclassName)
{
    Json answer = JObj();

    int ci = -1;
    if (! CapabilityIndex(coclassName, ci)) {
        JSet(answer, "found", JBool(false));
        JSet(answer, "why", JStr("no capability by that name"));
        return answer.Write();
    }

    JSet(answer, "found", JBool(true));
    JSet(answer, "capability", JStr(mCapabilities[ci].coclassName));
    JSet(answer, "component", JStr(mCapabilities[ci].component));

    Json methods = JArr();
    for (size_t m = 0; m < mCapabilities[ci].methods.size(); m++) {
        JPush(methods, Say(mCapabilities[ci].methods[m]));
    }
    JSet(answer, "methods", methods);

    /**
     * And the ways there are of making one. Their shape is the shape of a
     * method, because what has to be made of them is the same thing: a list
     * of arguments and what each of them is. What a constructor has that a
     * method has not is whether anything has to be given to it at all.
     */
    Json ctors = JArr();
    for (size_t c = 0; c < mCapabilities[ci].constructors.size(); c++) {
        const MethodView& cv = mCapabilities[ci].constructors[c];
        Json ctor = Say(cv);
        JSet(ctor, "isDefault", JBool(cv.isDefault));
        JPush(ctors, ctor);
    }
    JSet(answer, "constructors", ctors);
    JSet(answer, "constructorNumber",
                            JNum((double)mCapabilities[ci].constructors.size()));
    return answer.Write();
}

std::string Bridge::InspectType(
    /* [in] */ const std::string& typeName)
{
    /**
     * What the metadata says a type is called carries how the argument is
     * handed over as well - an enumeration that comes out of a call is
     * named "AudioPlaybackState&". The name asked about here is the name of
     * the type, and that is the same words without how it was handed over.
     */
    std::string wanted = typeName;
    while (! wanted.empty()) {
        char last = wanted[wanted.size() - 1];
        if (('&' == last) || ('*' == last)) {
            wanted.erase(wanted.size() - 1);
        }
        else {
            break;
        }
    }

    Json answer = JObj();

    for (size_t i = 0; i < mEnums.size(); i++) {
        if (mEnums[i].name != wanted) {
            continue;
        }

        JSet(answer, "found", JBool(true));
        JSet(answer, "kind", JStr("Enum"));
        JSet(answer, "type", JStr(wanted));
        JSet(answer, "named", JStr(typeName));
        Json values = JArr();
        for (size_t v = 0; v < mEnums[i].enumerators.size(); v++) {
            Json one = JObj();
            JSet(one, "name", JStr(mEnums[i].enumerators[v].first));
            JSet(one, "value", JNum((double)mEnums[i].enumerators[v].second));
            JPush(values, one);
        }
        JSet(answer, "values", values);
        return answer.Write();
    }

    // A type that is an interface: what answers with it, and what can be
    // asked of it.
    for (size_t i = 0; i < mCapabilities.size(); i++) {
        bool has = false;
        for (size_t k = 0; k < mCapabilities[i].interfaces.size(); k++) {
            if (mCapabilities[i].interfaces[k] == typeName) {
                has = true;
                break;
            }
        }
        if (! has) {
            continue;
        }

        JSet(answer, "found", JBool(true));
        JSet(answer, "kind", JStr("Interface"));
        JSet(answer, "type", JStr(wanted));
        JSet(answer, "named", JStr(typeName));
        JSet(answer, "capability", JStr(mCapabilities[i].coclassName));
        return answer.Write();
    }

    JSet(answer, "found", JBool(false));
    JSet(answer, "why", JStr("no type by that name"));
    return answer.Write();
}

int Bridge::CreateObject(
    /* [in] */ const std::string& coclassName,
    /* [out] */ std::string* answer)
{
    int ci = -1;
    if (! CapabilityIndex(coclassName, ci)) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr("no capability by that name"));
            *answer = a.Write();
        }
        return -1;
    }

    /**
     * CreateObject is where an agent first meets a capability that answers
     * to its name but cannot be made. That is a question a caller has to be
     * answered on, not merely refused: whether the component says it has
     * something it cannot give is one of the things being asked about it.
     * So what came back is said in the same words the runtime uses, and
     * the empty object is told apart from the failure - those two are not
     * the same answer, and the second one is the interesting one.
     */
    AutoPtr<IInterface> object;
    ECode ec = mCoclasses[ci]->CreateObject((IInterface**)&object);
    if (FAILED(ec) || (nullptr == object)) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "capability", JStr(coclassName));

            std::string why = FAILED(ec) ?
                        std::string("the component refused to make one: ") +
                                    ComoerrorHelper::GetEcErrorInfo(ec) :
                        std::string("the component said nothing had been "
                                    "made, having answered that it was made");
            JSet(a, "why", JStr(why));
            JSet(a, "ecode", JNum((double)ec));
            *answer = a.Write();
        }
        return -1;
    }

    if (nullptr != answer) {
        Json a = JObj();
        JSet(a, "made", JBool(true));
        JSet(a, "object", JNum((double)RememberMade(ci, coclassName, object)));
        *answer = a.Write();
    }
    else {
        (void)RememberMade(ci, coclassName, object);
    }
    return mNextHandle - 1;
}

int Bridge::RememberMade(
    /* [in] */ int capabilityIndex,
    /* [in] */ const std::string& coclassName,
    /* [in] */ IInterface* object)
{
    /**
     * The number an object is known by is never used twice, not even after
     * it is let go of: a caller holding a number nobody answers with is
     * answered with nothing, where a caller holding a number that became
     * somebody else's would be answered with the wrong object. The counter
     * only goes forward.
     */
    int handle = mNextHandle++;

    Slot slot;
    slot.object = object;
    slot.capability = coclassName;
    slot.alive = true;
    slot.capabilityIndex = capabilityIndex;
    mObjects[handle] = slot;
    mObjectsMade++;

    return handle;
}


bool Bridge::ReleaseObject(
    /* [in] */ int handle)
{
    std::map<int, Slot>::iterator found = mObjects.find(handle);
    if (mObjects.end() == found) {
        return false;
    }
    if (! found->second.alive) {
        return false;
    }

    /**
     * The slot itself goes away with the object. Keeping it would keep a
     * note about every object this bridge ever made, which over a day of
     * being called is a bridge that grows without end for want of letting go
     * of nothing at all. What the caller was told about numbers does not
     * change: that one is not given out again, ever.
     */
    mObjects.erase(found);
    return true;
}

bool Bridge::IsAlive(
    /* [in] */ int handle) const
{
    std::map<int, Slot>::const_iterator found = mObjects.find(handle);
    if (mObjects.end() == found) {
        return false;
    }
    return found->second.alive;
}

IInterface* Bridge::ObjectOf(
    /* [in] */ int handle) const
{
    std::map<int, Slot>::const_iterator found = mObjects.find(handle);
    if (mObjects.end() == found) {
        return nullptr;
    }
    if (! found->second.alive) {
        return nullptr;
    }
    return found->second.object;
}

//---------------------------------------------------------- invoke --------

namespace {

/**
 * What a text made for a call lives in until the call is over.
 *
 * A piece of text is handed to an argument list by address, not copied into
 * it - `SetInputArgumentOfString` writes the address of the String it is
 * given - so the String has to still be there when the call goes in. An
 * agent working from JSON makes every one of them on the spot, which is
 * exactly what a caller who keeps his own variable does not do: without a
 * place for them to stand, the call reads text that has already been let go
 * of, and what comes of that is whatever stands in the memory it used.
 */
struct HeldText
{
    std::vector<String>                        singles;
    /**
     * The same rule as the text, for the same reason: an array is handed
     * over as the address of the Triple describing it, and an id as the
     * address of the id - none of them is copied. So Triples and the three
     * kinds of id stand here too, and room is made once for as many as the
     * call has parameters, so that taking the address of one cannot be
     * followed by the others being moved out from under it.
     */
    std::vector<Triple>                        triangles;
    std::vector<CoclassID>                     vcl;
    std::vector<ComponentID>                   vcp;
    std::vector<InterfaceID>                   vif;

    explicit HeldText(Integer n)
    {
        singles.reserve(n);
        triangles.reserve(n);
        vcl.reserve(n);
        vcp.reserve(n);
        vif.reserve(n);
    }

    String* Keep(const std::string& text)
    {
        singles.push_back(String(text.c_str()));
        return &singles[singles.size() - 1];
    }

    Triple* KeepTriple()
    {
        triangles.push_back(Triple());
        return &triangles[triangles.size() - 1];
    }

    /**
     * An array handed to a call has to have been made by COMO, not merely
     * somewhere: what a callee does with one it is given is to take it into
     * one of its own Triples, and taking one into another adds a count to
     * the SharedBuffer that stands in front of the data - a count nobody
     * ever asked about until somebody else takes it too. Data from malloc
     * has no such header; asking for it reads somebody else's memory as a
     * count and writes into it, and what follows is a heap that disagrees
     * with itself.
     *
     * So the room comes from Triple::AllocData, which is the same room an
     * Array<T> would have got, and every element that is itself something
     * with a life of its own - text - is made there rather than assigned
     * into the zeroes AllocData leaves.
     */
    Triple* KeepTriple(
        /* [in] */ Integer n,
        /* [in] */ int elemKind,
        /* [in] */ size_t elemSize)
    {
        Triple* triangle = KeepTriple();
        triangle->AllocData((Long)((size_t)n * elemSize));
        if (nullptr == triangle->mData) {
            return nullptr;
        }
        triangle->mSize = n;
        triangle->mType = (TypeKind)elemKind;

        if (TypeKind::String == (TypeKind)elemKind) {
            String* texts = reinterpret_cast<String*>(triangle->mData);
            for (Integer i = 0; i < n; i++) {
                new (&texts[i]) String();
            }
        }
        return triangle;
    }

    ~HeldText()
    {
        for (size_t i = 0; i < triangles.size(); i++) {
            if ((TypeKind::String == triangles[i].mType) &&
                                            (nullptr != triangles[i].mData)) {
                String* texts = reinterpret_cast<String*>(triangles[i].mData);
                for (Integer e = 0; e < triangles[i].mSize; e++) {
                    texts[e].~String();
                }
            }
            triangles[i].FreeData();
        }
    }

    CoclassID* KeepId(const CoclassID& id)
    {
        vcl.push_back(id);
        return &vcl[vcl.size() - 1];
    }

    ComponentID* KeepId(const ComponentID& id)
    {
        vcp.push_back(id);
        return &vcp[vcp.size() - 1];
    }

    InterfaceID* KeepId(const InterfaceID& id)
    {
        vif.push_back(id);
        return &vif[vif.size() - 1];
    }
};

/**
 * An id - of a coclass, of a component, of an interface - is sixteen bytes
 * nobody writes out by hand, so what crosses the bridge is the text every
 * other tool writes them in: eight, four, four, four and twelve hex digits.
 * A text that is not that is refused rather than read as far as it goes.
 */
std::string TextOfId(
    /* [in] */ const UUID& id)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%08x-%04x-%04x-%04x-%02x%02x%02x%02x%02x%02x",
                id.mData1, id.mData2, id.mData3, id.mData4,
                id.mData5[0], id.mData5[1], id.mData5[2],
                id.mData5[3], id.mData5[4], id.mData5[5]);
    return std::string(buf);
}

bool IdOfText(
    /* [in] */ const std::string& text,
    /* [out] */ UUID& out)
{
    memset(&out, 0, sizeof(out));

    unsigned int d1 = 0, d2 = 0, d3 = 0, d4 = 0, b[6] = { 0 };
    if (10 != sscanf(text.c_str(), "%8x-%4x-%4x-%4x-%2x%2x%2x%2x%2x%2x",
                    &d1, &d2, &d3, &d4,
                    &b[0], &b[1], &b[2], &b[3], &b[4], &b[5])) {
        return false;
    }

    out.mData1 = d1;
    out.mData2 = (unsigned short)d2;
    out.mData3 = (unsigned short)d3;
    out.mData4 = (unsigned short)d4;
    for (int i = 0; i < 6; i++) {
        out.mData5[i] = (unsigned char)b[i];
    }
    return true;
}

ECode UuidFromSpec(
    /* [in] */ const Json* value,
    /* [out] */ UUID& out)
{
    if (nullptr == value) {
        memset(&out, 0, sizeof(out));
        return NOERROR;
    }
    if (Json::Null == value->kind) {
        // An agent that was never told an id has none to give, which is not
        // the same thing as giving one badly.
        memset(&out, 0, sizeof(out));
        return NOERROR;
    }
    if (Json::Text != value->kind) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (value->text.empty()) {
        memset(&out, 0, sizeof(out));
        return NOERROR;
    }
    return IdOfText(value->text, out) ? NOERROR : E_ILLEGAL_ARGUMENT_EXCEPTION;
}

/**
 * Where the arguments of one call are written, and where what a call
 * answered is read from. One place per kind, and room for as many as the
 * method has parameters before any address is taken, so that nothing moves
 * while a call is being made.
 */
struct Slots
{
    // Not std::vector<Boolean>: that one is a vector of bits, and the
    // address of a bit is not something a call can be given.
    std::vector<char>                  vb;
    std::vector<Char>                  vc;
    std::vector<Byte>                  vy;
    std::vector<Short>                 vh;
    std::vector<Integer>               vi;
    std::vector<Long>                  vl;
    std::vector<Float>                 vf;
    std::vector<Double>                vd;
    std::vector<String>                vs;
    std::vector<AutoPtr<IInterface>>   vo;
    std::vector<Triple>                va;
    // One place per kind of id: they share no layout in common but the UUID
    // each begins with, and the setters take the address of the real thing.
    std::vector<CoclassID>             vcl;
    std::vector<ComponentID>           vcp;
    std::vector<InterfaceID>           vif;

    explicit Slots(Integer n)
    {
        vb.reserve(n); vc.reserve(n); vy.reserve(n); vh.reserve(n);
        vi.reserve(n); vl.reserve(n); vf.reserve(n); vd.reserve(n);
        vs.reserve(n); vo.reserve(n); va.reserve(n);
        vcl.reserve(n); vcp.reserve(n); vif.reserve(n);
    }
};

ECode SetOutput(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ int kind,
    /* [in, out] */ Slots& slots)
{
    switch ((TypeKind)kind) {
        case TypeKind::Boolean:
            slots.vb.push_back(0);
            return args->SetOutputArgumentOfBoolean(index,
                        reinterpret_cast<HANDLE>(&slots.vb[slots.vb.size() - 1]));

        case TypeKind::Char:
            slots.vc.push_back(0);
            return args->SetOutputArgumentOfChar(index,
                        reinterpret_cast<HANDLE>(&slots.vc[slots.vc.size() - 1]));

        case TypeKind::Byte:
            slots.vy.push_back(0);
            return args->SetOutputArgumentOfByte(index,
                        reinterpret_cast<HANDLE>(&slots.vy[slots.vy.size() - 1]));

        case TypeKind::Short:
            slots.vh.push_back(0);
            return args->SetOutputArgumentOfShort(index,
                        reinterpret_cast<HANDLE>(&slots.vh[slots.vh.size() - 1]));

        case TypeKind::Integer:
            slots.vi.push_back(0);
            return args->SetOutputArgumentOfInteger(index,
                        reinterpret_cast<HANDLE>(&slots.vi[slots.vi.size() - 1]));

        case TypeKind::Long:
        case TypeKind::HANDLE:
            slots.vl.push_back(0);
            return args->SetOutputArgumentOfLong(index,
                        reinterpret_cast<HANDLE>(&slots.vl[slots.vl.size() - 1]));

        case TypeKind::Float:
            slots.vf.push_back(0.0f);
            return args->SetOutputArgumentOfFloat(index,
                        reinterpret_cast<HANDLE>(&slots.vf[slots.vf.size() - 1]));

        case TypeKind::Double:
            slots.vd.push_back(0.0);
            return args->SetOutputArgumentOfDouble(index,
                        reinterpret_cast<HANDLE>(&slots.vd[slots.vd.size() - 1]));

        case TypeKind::String:
            slots.vs.push_back(String(""));
            return args->SetOutputArgumentOfString(index,
                        reinterpret_cast<HANDLE>(&slots.vs[slots.vs.size() - 1]));

        case TypeKind::Enum:
            slots.vi.push_back(0);
            return args->SetOutputArgumentOfEnumeration(index,
                        reinterpret_cast<HANDLE>(&slots.vi[slots.vi.size() - 1]));

        case TypeKind::ECode:
            slots.vi.push_back(0);
            return args->SetOutputArgumentOfECode(index,
                        reinterpret_cast<HANDLE>(&slots.vi[slots.vi.size() - 1]));

        case TypeKind::Array:
            slots.va.push_back(Triple());
            return args->SetOutputArgumentOfArray(index,
                        reinterpret_cast<HANDLE>(&slots.va[slots.va.size() - 1]));

        case TypeKind::Interface:
            slots.vo.push_back(nullptr);
            return args->SetOutputArgumentOfInterface(index,
                        reinterpret_cast<HANDLE>(&slots.vo[slots.vo.size() - 1]));

        case TypeKind::CoclassID: {
            CoclassID id;
            memset(&id, 0, sizeof(id));
            slots.vcl.push_back(id);
            return args->SetOutputArgumentOfCoclassID(index,
                        reinterpret_cast<HANDLE>(&slots.vcl[slots.vcl.size() - 1]));
        }

        case TypeKind::ComponentID: {
            ComponentID id;
            memset(&id, 0, sizeof(id));
            slots.vcp.push_back(id);
            return args->SetOutputArgumentOfComponentID(index,
                        reinterpret_cast<HANDLE>(&slots.vcp[slots.vcp.size() - 1]));
        }

        case TypeKind::InterfaceID: {
            InterfaceID id;
            memset(&id, 0, sizeof(id));
            slots.vif.push_back(id);
            return args->SetOutputArgumentOfInterfaceID(index,
                        reinterpret_cast<HANDLE>(&slots.vif[slots.vif.size() - 1]));
        }

        default:
            return E_TYPE_MISMATCH_EXCEPTION;
    }
}

/**
 * What an argument is given as: the kind the agent says it is, and the value
 * in it. Setting it is done with the setter of the kind the agent named, so
 * that an argument of another kind than the method asks for is the runtime's
 * to refuse.
 */
ECode SetInput(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ const Json& spec,
    /* [in] */ int declaredKind,
    /* [in] */ Bridge* bridge,
    /* [in, out] */ HeldText& held,
    /* [out] */ std::vector<void*>& buffers)
{
    const Json* kindNode = spec.Get("kind");
    std::string kindName = (nullptr != kindNode) ? kindNode->text
                                                 : NameOfKind(declaredKind);
    int kind = declaredKind;
    (void)KindOfName(kindName, kind);

    const Json* value = spec.Get("value");

    switch ((TypeKind)kind) {
        case TypeKind::Boolean:
            return args->SetInputArgumentOfBoolean(index,
                        (nullptr != value) && (Json::Bool == value->kind) ?
                                                        value->boolean : false);

        case TypeKind::Char:
            return args->SetInputArgumentOfChar(index,
                        (Char)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::Byte:
            return args->SetInputArgumentOfByte(index,
                        (Byte)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::Short:
            return args->SetInputArgumentOfShort(index,
                        (Short)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::Integer:
            return args->SetInputArgumentOfInteger(index,
                        (Integer)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::Long:
            return args->SetInputArgumentOfLong(index,
                        (Long)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::Float:
            return args->SetInputArgumentOfFloat(index,
                        (Float)((nullptr != value) ? value->number : 0.0));

        case TypeKind::Double:
            return args->SetInputArgumentOfDouble(index,
                        (Double)((nullptr != value) ? value->number : 0.0));

        case TypeKind::String: {
            std::string text;
            if ((nullptr != value) && (Json::Text == value->kind)) {
                text = value->text;
            }
            else if (nullptr != value) {
                text = value->Write();
            }
            // Kept until the call is over: see HeldText.
            return args->SetInputArgumentOfString(index, *held.Keep(text));
        }

        case TypeKind::Enum:
            return args->SetInputArgumentOfEnumeration(index,
                        (Integer)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::ECode:
            return args->SetInputArgumentOfECode(index,
                        (ECode)((nullptr != value) ? (long long)value->number : 0));

        case TypeKind::HANDLE:
            return args->SetInputArgumentOfHANDLE(index,
                        reinterpret_cast<HANDLE>(
                                (nullptr != value) ? (uintptr_t)value->number : 0));

        case TypeKind::CoclassID: {
            CoclassID id;
            memset(&id, 0, sizeof(id));
            ECode idEc = UuidFromSpec(value, id.mUuid);
            if (FAILED(idEc)) {
                return idEc;
            }
            return args->SetInputArgumentOfCoclassID(index, *held.KeepId(id));
        }

        case TypeKind::ComponentID: {
            ComponentID id;
            memset(&id, 0, sizeof(id));
            ECode idEc = UuidFromSpec(value, id.mUuid);
            if (FAILED(idEc)) {
                return idEc;
            }
            return args->SetInputArgumentOfComponentID(index, *held.KeepId(id));
        }

        case TypeKind::InterfaceID: {
            InterfaceID id;
            memset(&id, 0, sizeof(id));
            ECode idEc = UuidFromSpec(value, id.mUuid);
            if (FAILED(idEc)) {
                return idEc;
            }
            return args->SetInputArgumentOfInterfaceID(index, *held.KeepId(id));
        }

        case TypeKind::Array: {
            const Json* items = spec.Get("items");
            size_t n = (nullptr != items) ? items->items.size() : 0;

            int elemKind = declaredKind;
            const Json* elemNode = spec.Get("elementKind");
            if ((nullptr != elemNode) && (Json::Text == elemNode->kind)) {
                (void)KindOfName(elemNode->text, elemKind);
            }

            size_t size = 0;
            switch ((TypeKind)elemKind) {
                /**
                 * A Char is one code point, not one byte: sizeof(Char) is
                 * four. Taking it for a byte allocates an array of a quarter
                 * of the room the elements are then written into, which is a
                 * heap of 26 bytes receiving a 4-byte element at offset 24.
                 */
                case TypeKind::Char:     size = sizeof(Char); break;
                case TypeKind::Byte:     size = 1; break;
                case TypeKind::Short:    size = 2; break;
                case TypeKind::Integer:
                case TypeKind::Float:
                case TypeKind::Enum:     size = 4; break;
                case TypeKind::Long:
                case TypeKind::Double:   size = 8; break;
                case TypeKind::Boolean:  size = 1; break;
                case TypeKind::String:   size = sizeof(String); break;
                default:                 size = 0; break;
            }

            /**
             * What the elements are decides how wide each one is, and nobody
             * can fill them without knowing that. Where the metadata does not
             * say - and it does not for every array - there is no array here
             * to hand over: handing one that says it holds nothing is handing
             * something nobody asked for, and what stands on the other side
             * reads it as though it were real (CBigInteger(signum, magnitude)
             * dies inside itself on such a magnitude). Refused here, then,
             * rather than filled with nothing and hoped for. An array that
             * holds nothing because its caller gave it nothing is a different
             * thing: that one is handed over, as an array of no elements.
             */
            if (0 == size) {
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }

            if (0 == n) {
                Triple& empty = *held.KeepTriple();
                empty.mSize = 0;
                empty.mType = (TypeKind)elemKind;
                return args->SetInputArgumentOfArray(index, empty);
            }

            Triple* triple = held.KeepTriple((Integer)n, elemKind, size);
            if (nullptr == triple) {
                return E_OUT_OF_MEMORY_ERROR;
            }

            for (size_t i = 0; i < n; i++) {
                const Json& item = items->items[i];
                switch ((TypeKind)elemKind) {
                    case TypeKind::Char:
                        ((Char*)triple->mData)[i] = (Char)(long long)item.number;
                        break;
                    case TypeKind::Byte:
                        ((Byte*)triple->mData)[i] = (Byte)(long long)item.number;
                        break;
                    case TypeKind::Short:
                        ((Short*)triple->mData)[i] =
                                            (Short)(long long)item.number;
                        break;
                    case TypeKind::Integer:
                    case TypeKind::Enum:
                        ((Integer*)triple->mData)[i] =
                                            (Integer)(long long)item.number;
                        break;
                    case TypeKind::Long:
                        ((Long*)triple->mData)[i] = (Long)(long long)item.number;
                        break;
                    case TypeKind::Float:
                        ((Float*)triple->mData)[i] = (Float)item.number;
                        break;
                    case TypeKind::Double:
                        ((Double*)triple->mData)[i] = (Double)item.number;
                        break;
                    case TypeKind::Boolean:
                        ((Boolean*)triple->mData)[i] =
                                    ((Json::Bool == item.kind) && item.boolean);
                        break;
                    case TypeKind::String:
                        ((String*)triple->mData)[i] = String(
                                    (Json::Text == item.kind) ?
                                                item.text.c_str() : "");
                        break;
                    default:
                        break;
                }
            }

            return args->SetInputArgumentOfArray(index, *triple);
        }

        case TypeKind::Interface: {
            if ((nullptr != value) && (Json::Null == value->kind)) {
                return args->SetInputArgumentOfInterface(index, nullptr);
            }

            int handle = -1;
            if (nullptr != value) {
                handle = (int)(long long)value->number;
            }
            if ((nullptr == bridge) || (! bridge->IsAlive(handle))) {
                return args->SetInputArgumentOfInterface(index, nullptr);
            }
            return args->SetInputArgumentOfInterface(index,
                                        bridge->ObjectOf(handle));
        }

        default:
            return E_TYPE_MISMATCH_EXCEPTION;
    }
}

/**
 * What a call answered with, written as text: one entry for every argument
 * that comes out.
 */
Json ReadOutput(
    /* [in] */ int kind,
    /* [in] */ int index,
    /* [in] */ bool throughPointer,
    /* [in] */ Slots& slots,
    /* [in] */ size_t& atBoolean,
    /* [in] */ size_t& atChar,
    /* [in] */ size_t& atByte,
    /* [in] */ size_t& atShort,
    /* [in] */ size_t& atInteger,
    /* [in] */ size_t& atLong,
    /* [in] */ size_t& atFloat,
    /* [in] */ size_t& atDouble,
    /* [in] */ size_t& atString,
    /* [in] */ size_t& atInterface,
    /* [in] */ size_t& atArray,
    /* [in] */ size_t& atCoclassID,
    /* [in] */ size_t& atComponentID,
    /* [in] */ size_t& atInterfaceID,
    /* [out] */ AutoPtr<IInterface>& objectOut)
{
    Json out = JObj();
    JSet(out, "index", JNum((double)index));
    JSet(out, "kind", JStr(NameOfKind(kind)));

    switch ((TypeKind)kind) {
        case TypeKind::Boolean: {
            Boolean v = false;
            if (atBoolean < slots.vb.size()) {
                v = (0 != slots.vb[atBoolean++]);
            }
            JSet(out, "value", JBool(v));
            break;
        }
        case TypeKind::Char: {
            Char v = 0;
            if (atChar < slots.vc.size()) {
                v = slots.vc[atChar++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::Byte: {
            Byte v = 0;
            if (atByte < slots.vy.size()) {
                v = slots.vy[atByte++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::Short: {
            Short v = 0;
            if (atShort < slots.vh.size()) {
                v = slots.vh[atShort++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::Integer:
        case TypeKind::Enum:
        case TypeKind::ECode: {
            Integer v = 0;
            if (atInteger < slots.vi.size()) {
                v = slots.vi[atInteger++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::Long:
        case TypeKind::HANDLE: {
            Long v = 0;
            if (atLong < slots.vl.size()) {
                v = slots.vl[atLong++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::Float: {
            Float v = 0;
            if (atFloat < slots.vf.size()) {
                v = slots.vf[atFloat++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::Double: {
            Double v = 0;
            if (atDouble < slots.vd.size()) {
                v = slots.vd[atDouble++];
            }
            JSet(out, "value", JNum((double)v));
            break;
        }
        case TypeKind::String: {
            String v;
            if (atString < slots.vs.size()) {
                v = slots.vs[atString++];
            }
            JSet(out, "value", JStr(TextOf(v)));
            break;
        }
        case TypeKind::CoclassID: {
            CoclassID v;
            memset(&v, 0, sizeof(v));
            if (atCoclassID < slots.vcl.size()) {
                v = slots.vcl[atCoclassID];
            }
            atCoclassID++;
            JSet(out, "value", JStr(TextOfId(v.mUuid)));
            break;
        }

        case TypeKind::ComponentID: {
            ComponentID v;
            memset(&v, 0, sizeof(v));
            if (atComponentID < slots.vcp.size()) {
                v = slots.vcp[atComponentID];
            }
            atComponentID++;
            JSet(out, "value", JStr(TextOfId(v.mUuid)));
            break;
        }

        case TypeKind::InterfaceID: {
            InterfaceID v;
            memset(&v, 0, sizeof(v));
            if (atInterfaceID < slots.vif.size()) {
                v = slots.vif[atInterfaceID];
            }
            atInterfaceID++;
            JSet(out, "value", JStr(TextOfId(v.mUuid)));
            break;
        }

        case TypeKind::Interface: {
            AutoPtr<IInterface> v;
            if (atInterface < slots.vo.size()) {
                v = slots.vo[atInterface++];
            }
            objectOut = v;
            JSet(out, "value", JStr((nullptr == v) ? "" : "object"));
            break;
        }
        case TypeKind::Array: {
            Triple t;
            if (atArray < slots.va.size()) {
                Triple& slot = slots.va[atArray++];
                if (throughPointer) {
                    /**
                     * An argument declared [out, callee] comes back as the
                     * address of the array the callee is holding, written
                     * where the caller's three fields stand; a plain [out]
                     * array is the fields themselves. Which of the two it is
                     * is in the metadata - it says OUT_CALLEE - and there is
                     * no other way of telling them apart.
                     */
                    Triple* pointed = nullptr;
                    memcpy(&pointed, &slot, sizeof(pointed));
                    if (nullptr != pointed) {
                        memcpy(&t, pointed, sizeof(Triple));
                    }
                }
                else {
                    t = slot;
                }
            }
            Json items = JArr();
            Integer n = (nullptr == t.mData) ? 0 : t.mSize;
            for (Integer i = 0; i < n; i++) {
                switch (t.mType) {
                    case TypeKind::Integer:
                        JPush(items, JNum((double)((Integer*)t.mData)[i]));
                        break;
                    case TypeKind::Long:
                        JPush(items, JNum((double)((Long*)t.mData)[i]));
                        break;
                    case TypeKind::Double:
                        JPush(items, JNum((double)((Double*)t.mData)[i]));
                        break;
                    case TypeKind::Float:
                        JPush(items, JNum((double)((Float*)t.mData)[i]));
                        break;
                    case TypeKind::Char:
                        JPush(items, JNum((double)((Char*)t.mData)[i]));
                        break;
                    case TypeKind::Byte:
                        JPush(items, JNum((double)((Byte*)t.mData)[i]));
                        break;
                    case TypeKind::Short:
                        JPush(items, JNum((double)((Short*)t.mData)[i]));
                        break;
                    case TypeKind::Boolean:
                        JPush(items, JBool(((Boolean*)t.mData)[i]));
                        break;
                    case TypeKind::String:
                        JPush(items, JStr(TextOf(((String*)t.mData)[i])));
                        break;
                    default:
                        break;
                }
            }
            JSet(out, "kind", JStr("Array"));
            JSet(out, "elementKind", JStr(NameOfKind((int)t.mType)));
            JSet(out, "count", JNum((double)n));
            JSet(out, "items", items);
            break;
        }
        default:
            JSet(out, "value", JNull());
            break;
    }

    return out;
}

} // namespace

std::string Bridge::Invoke(
    /* [in] */ int handle,
    /* [in] */ const std::string& capability,
    /* [in] */ const std::string& method,
    /* [in] */ const Json& args,
    /* [out] */ ECode* ecOut)
{
    Json answer = JObj();

    std::map<int, Slot>::iterator at = mObjects.find(handle);
    if ((mObjects.end() == at) || (! at->second.alive)) {
        JSet(answer, "called", JBool(false));
        JSet(answer, "why", JStr("no object by that number"));
        JSet(answer, "ecode", JNum((double)E_NOT_FOUND_EXCEPTION));
        if (nullptr != ecOut) {
            *ecOut = E_NOT_FOUND_EXCEPTION;
        }
        return answer.Write();
    }

    int ci = at->second.capabilityIndex;
    if (! capability.empty()) {
        int asked = -1;
        if (! CapabilityIndex(capability, asked)) {
            JSet(answer, "called", JBool(false));
            JSet(answer, "why", JStr("no capability by that name"));
            JSet(answer, "ecode", JNum((double)E_NOT_FOUND_EXCEPTION));
            if (nullptr != ecOut) {
                *ecOut = E_NOT_FOUND_EXCEPTION;
            }
            return answer.Write();
        }

        /**
         * What is asked for is done by the object it is asked of, and each
         * object knows one capability's worth of it. Naming a capability
         * alongside an object of another is answered here rather than passed
         * on: what the argument list means is decided by the method it was
         * made for, and read over an object that has no such method it is
         * nobody's guess which of that object's own numbers gets changed - a
         * call the agent did not make, made all the same.
         */
        if (asked != ci) {
            JSet(answer, "called", JBool(false));
            JSet(answer, "why", JStr("that object is not one of that "
                                     "capability"));
            JSet(answer, "ecode", JNum((double)E_ILLEGAL_ARGUMENT_EXCEPTION));
            if (nullptr != ecOut) {
                *ecOut = E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            return answer.Write();
        }
    }

    int mi = -1;
    if (! MethodIndex(ci, method, mi)) {
        JSet(answer, "called", JBool(false));
        JSet(answer, "why", JStr("no method by that name"));
        JSet(answer, "ecode", JNum((double)E_NOT_FOUND_EXCEPTION));
        if (nullptr != ecOut) {
            *ecOut = E_NOT_FOUND_EXCEPTION;
        }
        return answer.Write();
    }

    const MethodView& mv = mCapabilities[ci].methods[mi];

    /**
     * The two that count the hands an object is in are in what the device
     * says every capability has, and nothing in what it says marks them out
     * as being anything other than what the device can do: their names are
     * the whole of it. An agent that goes over a list of methods asking for
     * each of them will ask for Release, and the answer to Release is that
     * the object is gone from under every hand that was holding it - the one
     * that asked included. Neither of them is a thing the device does, and a
     * bridge that hands them over as if they were is a bridge that lets an
     * agent take its own objects apart.
     */
    if (IsCounting(mv.name)) {
        JSet(answer, "called", JBool(false));
        JSet(answer, "why", JStr("how many hands hold an object is not "
                                 "something the device does"));
        JSet(answer, "ecode", JNum((double)E_UNSUPPORTED_OPERATION_EXCEPTION));
        if (nullptr != ecOut) {
            *ecOut = E_UNSUPPORTED_OPERATION_EXCEPTION;
        }
        return answer.Write();
    }

    /**
     * More arguments than the method asks for is not a call: what is not
     * asked for has nowhere to go, and pretending otherwise - taking the
     * first ones and forgetting the rest - answers a call the agent did not
     * make.
     */
    {
        size_t given = 0;
        if (Json::Array == args.kind) {
            given = args.items.size();
        }
        else if (Json::Object == args.kind) {
            for (size_t a = 0; a < args.members.size(); a++) {
                const std::string& key = args.members[a].first;
                bool known = false;
                for (size_t p = 0; p < mv.params.size(); p++) {
                    if ((key == std::to_string(p)) ||
                                        (key == mv.params[p].name)) {
                        known = true;
                        break;
                    }
                }
                if (known) {
                    given++;
                }
            }
        }

        if (given > mv.params.size()) {
            JSet(answer, "called", JBool(false));
            JSet(answer, "why", JStr("more arguments than the method asks for"));
            JSet(answer, "ecode", JNum((double)E_ILLEGAL_ARGUMENT_EXCEPTION));
            if (nullptr != ecOut) {
                *ecOut = E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            return answer.Write();
        }
    }

    AutoPtr<IArgumentList> argList;
    ECode ec = mMethods[ci][mi]->CreateArgumentList(argList);
    if (FAILED(ec) || (nullptr == argList)) {
        JSet(answer, "called", JBool(false));
        JSet(answer, "why", JStr("no argument list was made"));
        JSet(answer, "ecode", JNum((double)ec));
        if (nullptr != ecOut) {
            *ecOut = ec;
        }
        return answer.Write();
    }

    Slots slots((Integer)mv.params.size());
    HeldText held((Integer)mv.params.size());
    std::vector<void*> buffers;

    size_t missing = 0;

    // What the agent gave, by the place it stands in and by the name the
    // device gave it.
    for (size_t p = 0; p < mv.params.size(); p++) {
        const ParamView& pv = mv.params[p];

        const Json* spec = nullptr;
        if (Json::Array == args.kind) {
            if (p < args.items.size()) {
                spec = &args.items[p];
            }
        }
        else if (Json::Object == args.kind) {
            const Json* byIndex = args.Get(std::to_string(p));
            if (nullptr != byIndex) {
                spec = byIndex;
            }
            else if (! pv.name.empty()) {
                spec = args.Get(pv.name);
            }
        }

        if (pv.ComesIn() && (nullptr == spec)) {
            missing++;
        }

        if (pv.ComesOut()) {
            ECode setEc = SetOutput(argList, (Integer)p, pv.kind, slots);
            if (FAILED(setEc)) {
                JSet(answer, "called", JBool(false));
                JSet(answer, "why", JStr("an argument that comes out was not made"));
                JSet(answer, "ecode", JNum((double)setEc));
                if (nullptr != ecOut) {
                    *ecOut = setEc;
                }
                return answer.Write();
            }
        }

        if (pv.ComesIn() && (nullptr != spec)) {
            ECode setEc = SetInput(argList, (Integer)p, *spec, pv.kind,
                                                            this, held, buffers);
            if (FAILED(setEc)) {
                JSet(answer, "called", JBool(false));
                JSet(answer, "why", JStr("an argument was not taken"));
                JSet(answer, "ecode", JNum((double)setEc));
                if (nullptr != ecOut) {
                    *ecOut = setEc;
                }
                for (size_t b = 0; b < buffers.size(); b++) {
                    free(buffers[b]);
                }
                return answer.Write();
            }
        }
    }

    /**
     * What the method asks for and the agent did not give is not answered
     * with nothing: an argument list hands over whatever stands in the place
     * it never wrote to, and for something asked for by its address - an
     * interface asked about by its name is one - what stands there is no
     * address at all, which is the last thing the call does. An argument
     * that was not given is therefore refused here, as an argument too many
     * is refused above.
     */
    if (0 != missing) {
        for (size_t b = 0; b < buffers.size(); b++) {
            free(buffers[b]);
        }
        JSet(answer, "called", JBool(false));
        JSet(answer, "why", JStr("an argument the method asks for was not "
                                 "given"));
        JSet(answer, "ecode", JNum((double)E_ILLEGAL_ARGUMENT_EXCEPTION));
        if (nullptr != ecOut) {
            *ecOut = E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        return answer.Write();
    }

    ec = mMethods[ci][mi]->Invoke(at->second.object, argList);

    if (nullptr != getenv("LLMDEVICE_TRACE")) {
        fprintf(stderr, "  invoke %s.%s: %d params, ec 0x%x\n",
                        mCapabilities[ci].coclassName.c_str(),
                        mCapabilities[ci].methods[mi].name.c_str(),
                        (int)mv.params.size(), (unsigned)ec);
    }

    for (size_t b = 0; b < buffers.size(); b++) {
        free(buffers[b]);
    }

    JSet(answer, "called", JBool(SUCCEEDED(ec)));
    JSet(answer, "ecode", JNum((double)ec));

    /**
     * A method that was reached and said no answers with nothing at all -
     * every other way of being refused here looks exactly the same from the
     * caller's side, and there is nothing in the answer to tell this one from
     * "there is no such method". The refusal was the device's, but saying
     * that it was one is the bridge's.
     */
    if (FAILED(ec)) {
        /**
         * Said by the name the runtime calls it, which is what the number
         * means inside this process: "0x80000007" is not an answer an agent
         * can do anything with, and "E_NOT_FOUND_EXCEPTION" at least is a
         * thing it can put next to what it asked for.
         */
        const char* named = ComoerrorHelper::GetEcErrorInfo(ec);

        char buf[256];
        snprintf(buf, sizeof(buf), "the method itself answered no: %s (0x%x)",
                        (nullptr != named) ? named : "an error nobody put a "
                                                     "name to", (unsigned)ec);
        JSet(answer, "why", JStr(buf));
    }

    size_t atBoolean = 0, atChar = 0, atByte = 0, atShort = 0, atInteger = 0;
    size_t atLong = 0, atFloat = 0, atDouble = 0, atString = 0;
    size_t atInterface = 0, atArray = 0;
    size_t atCoclassID = 0, atComponentID = 0, atInterfaceID = 0;

    Json outputs = JArr();
    for (size_t p = 0; p < mv.params.size(); p++) {
        const ParamView& pv = mv.params[p];
        if (! pv.ComesOut()) {
            continue;
        }

        AutoPtr<IInterface> objectOut;
        bool calleeLooksAfterIt = (4 == pv.attr) && (16 == pv.kind);
        Json out = ReadOutput(pv.kind, (int)p, calleeLooksAfterIt, slots,
                              atBoolean, atChar, atByte, atShort, atInteger,
                              atLong, atFloat, atDouble, atString,
                              atInterface, atArray,
                              atCoclassID, atComponentID, atInterfaceID,
                              objectOut);
        JSet(out, "name", JStr(pv.name));

        /**
         * An object a call answered with is one the agent can ask about from
         * here on: it is given a number of its own, and the capability it is
         * of is the one whose interface the device named when it said what
         * the argument is.
         */
        if ((nullptr != objectOut) && (17 == pv.kind)) {
            std::string wanted = pv.typeName;
            while (! wanted.empty()) {
                char last = wanted[wanted.size() - 1];
                if (('&' != last) && ('*' != last)) {
                    break;
                }
                wanted.erase(wanted.size() - 1);
            }

            std::string of;
            for (size_t c = 0; c < mCapabilities.size(); c++) {
                for (size_t k = 0; k < mCapabilities[c].interfaces.size(); k++) {
                    if (mCapabilities[c].interfaces[k] == wanted) {
                        of = mCapabilities[c].coclassName;
                        break;
                    }
                }
                if (! of.empty()) {
                    break;
                }
            }

            Slot slot;
            slot.object = objectOut;
            slot.capability = of;
            slot.alive = true;
            slot.capabilityIndex = -1;
            if (! of.empty()) {
                (void)CapabilityIndex(of, slot.capabilityIndex);
            }
            int answeredWith = mNextHandle++;
            mObjects[answeredWith] = slot;
            mObjectsMade++;
            JSet(out, "object", JNum((double)answeredWith));
        }

        JPush(outputs, out);
    }

    JSet(answer, "outputs", outputs);

    if (nullptr != getenv("LLMDEVICE_TRACE")) {
        fprintf(stderr, "    answered %s\n", outputs.Write().c_str());
    }

    if (nullptr != ecOut) {
        *ecOut = ec;
    }
    return answer.Write();
}

//------------------------------------------------------------- ledger -----

Ledger Ledger::Read()
{
    Ledger ledger;

    FILE* f = fopen("/proc/self/status", "r");
    if (nullptr != f) {
        char line[256];
        while (nullptr != fgets(line, sizeof(line), f)) {
            if (0 == strncmp(line, "VmRSS:", 6)) {
                ledger.rssKb = atol(line + 6);
                break;
            }
        }
        fclose(f);
    }

    DIR* dir = opendir("/proc/self/fd");
    if (nullptr != dir) {
        struct dirent* entry;
        while (nullptr != (entry = readdir(dir))) {
            if ('.' != entry->d_name[0]) {
                ledger.files++;
            }
        }
        closedir(dir);
    }

    dir = opendir("/proc/self/task");
    if (nullptr != dir) {
        struct dirent* entry;
        while (nullptr != (entry = readdir(dir))) {
            if ('.' != entry->d_name[0]) {
                ledger.threads++;
            }
        }
        closedir(dir);
    }

    return ledger;
}

std::string Ledger::Write() const
{
    char buf[128];
    snprintf(buf, sizeof(buf), "rss %ld kB, %d files, %d threads",
                                        rssKb, files, threads);
    return std::string(buf);
}

/**
 * What the caller gave for one parameter, whether they keyed it by the
 * position it stands in or by the name the device calls it. Nothing here
 * asks what it is - only which node of what crossed the bridge belongs to
 * this parameter - because two of the ways an object gets made below need to
 * ask that of the same node, and there is one answer.
 */
static const Json* SpecFor(
    /* [in] */ const Json& args,
    /* [in] */ size_t index,
    /* [in] */ const ParamView& pv)
{
    if (Json::Array == args.kind) {
        return (index < args.items.size()) ? &args.items[index] : nullptr;
    }

    if (Json::Object == args.kind) {
        const Json* byIndex = args.Get(std::to_string(index));
        return (nullptr != byIndex) ? byIndex :
                    (pv.name.empty() ? nullptr : args.Get(pv.name));
    }

    return nullptr;
}

int Bridge::CreateObjectWithArguments(
    /* [in] */ const std::string& coclassName,
    /* [in] */ int constructorIndex,
    /* [in] */ const Json& args,
    /* [out] */ std::string* answer)
{
    int ci = -1;
    if (! CapabilityIndex(coclassName, ci)) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr("no capability by that name"));
            *answer = a.Write();
        }
        return -1;
    }

    if ((constructorIndex < 0) ||
            (constructorIndex >= (int)mConstructors[ci].size())) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            char buf[192];
            snprintf(buf, sizeof(buf), "no constructor numbered %d; this "
                            "capability said it has %d",
                                constructorIndex,
                                (int)mConstructors[ci].size());
            JSet(a, "why", JStr(buf));
            *answer = a.Write();
        }
        return -1;
    }

    IMetaConstructor* ctor =
                    IMetaConstructor::Probe(mConstructors[ci][constructorIndex]);
    if (nullptr == ctor) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr("what was being held for that constructor "
                                "does not answer to it"));
            *answer = a.Write();
        }
        return -1;
    }

    const MethodView& cv = mCapabilities[ci].constructors[constructorIndex];

    /**
     * How many of them this call fills in.
     *
     * Of the parameters a constructor is said to have, the last two - an
     * InterfaceID going in and the object coming out - are not things it
     * asks of anybody: the runtime asks for them itself, on behalf of the
     * caller, when IMetaConstructor::CreateObject is asked for the object
     * (see CMetaConstructor::CreateObject, which writes both of them into
     * the list it is handed). They nonetheless stand in what the metadata
     * reports, indistinguishably from the arguments the constructor really
     * does ask for, which is a thing worth knowing about this runtime: what
     * it says a constructor takes is one thing, and what anybody has to
     * give it is that number minus two.
     *
     * So they are recognised by their shape and left alone. Ask for one of
     * them instead and the answer depends on guessing sixteen bytes that
     * mean nothing to whoever is asking.
     */
    size_t howMany = cv.params.size();
    if (howMany >= 2) {
        const ParamView& last = cv.params[howMany - 1];
        const ParamView& before = cv.params[howMany - 2];
        if ((TypeKind::Interface == (TypeKind)last.kind) && last.ComesOut() &&
                (TypeKind::InterfaceID == (TypeKind)before.kind) &&
                                                        before.ComesIn()) {
            howMany -= 2;
        }
    }

    std::vector<const Json*> specs(cv.params.size(), nullptr);
    for (size_t p = 0; p < howMany; p++) {
        specs[p] = SpecFor(args, p, cv.params[p]);
    }

    /**
     * As with a call: what the constructor asks for and did not get is not
     * silently made up. Asked before either of the two ways of making this
     * object is tried, because both of them are owed the same answer.
     */
    size_t missing = 0;
    for (size_t p = 0; p < howMany; p++) {
        if (cv.params[p].ComesIn() && (nullptr == specs[p])) {
            missing++;
        }
    }

    if (0 != missing) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr("an argument the constructor asks for was "
                                "not given"));
            *answer = a.Write();
        }
        return -1;
    }

    if (nullptr != getenv("LLMDEVICE_TRACE")) {
        fprintf(stderr, "  construct %s(#%d): %d params said, %d given\n",
                        coclassName.c_str(), constructorIndex,
                        (int)cv.params.size(), (int)howMany);
        fflush(stderr);
    }

    /**
     * Made the way anybody calling from C++ makes one of these: through the
     * coclass's own New, when this bridge was compiled against it, and
     * through the constructor the metadata offers only when it was not. It
     * is the New that says what a constructor takes in a language where
     * somebody checks, which none of the above can do for it.
     */
    AutoPtr<IInterface> madeByNew;
    bool asked = false;
    ECode mkEc = MakeThroughBoundNew(coclassName, cv.params, howMany, specs,
                                                (IInterface**)&madeByNew,
                                                                &asked);
    if (asked) {
        if (SUCCEEDED(mkEc) && (nullptr != madeByNew)) {
            int handle = RememberMade(ci, coclassName, madeByNew);

            if (nullptr != answer) {
                Json a = JObj();
                JSet(a, "made", JBool(true));
                JSet(a, "object", JNum((double)handle));
                *answer = a.Write();
            }
            return handle;
        }

        /**
         * Refused, and that is the answer: asked twice of two things is not
         * asked twice as surely. The New is what this constructor IS - it is
         * what anybody calling from C++ calls, and what the compiler checked
         * against what the constructor declared - so what it refuses, this
         * coclass refuses. Asking the metadata's way afterwards would not be
         * asking again with more hope behind it; it would be asking something
         * else entirely, by a route that answers for itself (see below) about
         * arguments nobody can check.
         */
        if (nullptr != answer) {
            const char* named = ComoerrorHelper::GetEcErrorInfo(mkEc);
            char buf[256];
            snprintf(buf, sizeof(buf), "the constructor answered no: %s (0x%x)",
                            (nullptr != named) ? named :
                                        "an error nobody put a name to",
                            (unsigned)mkEc);
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr(buf));
            JSet(a, "ecode", JNum((double)mkEc));
            *answer = a.Write();
        }
        return -1;
    }

    AutoPtr<IArgumentList> argList;
    ECode ec = ctor->CreateArgumentList(argList);
    if (FAILED(ec) || (nullptr == argList)) {
        if (nullptr != answer) {
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr("no argument list was made for the "
                                "constructor"));
            JSet(a, "ecode", JNum((double)ec));
            *answer = a.Write();
        }
        return -1;
    }

    /**
     * What the constructor is given, now that it is known who is being given
     * it: the metadata's list is only ever asked for by the metadata's route,
     * and the route above needed none of it.
     */
    Slots slots((Integer)cv.params.size());
    HeldText held((Integer)cv.params.size());
    std::vector<void*> buffers;

    for (size_t p = 0; p < howMany; p++) {
        const ParamView& pv = cv.params[p];

        const Json* spec = specs[p];

        if (pv.ComesOut()) {
            ECode setEc = SetOutput(argList, (Integer)p, pv.kind, slots);
            if (FAILED(setEc)) {
                for (size_t b = 0; b < buffers.size(); b++) {
                    free(buffers[b]);
                }
                if (nullptr != answer) {
                    Json a = JObj();
                    JSet(a, "made", JBool(false));
                    JSet(a, "why", JStr("an argument that comes out was not "
                                        "made"));
                    JSet(a, "ecode", JNum((double)setEc));
                    *answer = a.Write();
                }
                return -1;
            }
        }

        if (pv.ComesIn() && (nullptr != spec)) {
            ECode setEc = SetInput(argList, (Integer)p, *spec, pv.kind,
                                                            this, held, buffers);
            if (FAILED(setEc)) {
                for (size_t b = 0; b < buffers.size(); b++) {
                    free(buffers[b]);
                }
                if (nullptr != answer) {
                    Json a = JObj();
                    JSet(a, "made", JBool(false));

                    /**
                     * Which argument, and in the words the runtime uses for
                     * the refusal: "an argument was not taken" is not an
                     * answer anybody can act on, and it is the only one an
                     * agent gets for the entire half of a component that
                     * cannot be made out of its name alone.
                     */
                    const char* named = ComoerrorHelper::GetEcErrorInfo(setEc);
                    char buf[256];
                    snprintf(buf, sizeof(buf), "argument %d ('%s', a %s) was "
                                    "not taken: %s (0x%x)",
                                    (int)p, pv.name.c_str(),
                                    NameOfKind(pv.kind).c_str(),
                                    (nullptr != named) ? named :
                                                "an error nobody put a name to",
                                    (unsigned)setEc);
                    JSet(a, "why", JStr(buf));
                    JSet(a, "ecode", JNum((double)setEc));
                    *answer = a.Write();
                }
                return -1;
            }
        }
    }

    AutoPtr<IInterface> object;
    ec = ctor->CreateObject(argList, object);

    for (size_t b = 0; b < buffers.size(); b++) {
        free(buffers[b]);
    }

    if (FAILED(ec) || (nullptr == object)) {
        if (nullptr != answer) {
            const char* named = ComoerrorHelper::GetEcErrorInfo(ec);
            char buf[256];
            snprintf(buf, sizeof(buf), "the constructor answered no: %s (0x%x)",
                            (nullptr != named) ? named :
                                        "an error nobody put a name to",
                            (unsigned)ec);
            Json a = JObj();
            JSet(a, "made", JBool(false));
            JSet(a, "why", JStr(buf));
            JSet(a, "ecode", JNum((double)ec));
            *answer = a.Write();
        }
        return -1;
    }

    int handle = RememberMade(ci, coclassName, object);

    if (nullptr != answer) {
        Json a = JObj();
        JSet(a, "made", JBool(true));
        JSet(a, "object", JNum((double)handle));
        *answer = a.Write();
    }
    return handle;
}

} // namespace llmdevice

