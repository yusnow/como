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

// The server an agent actually talks to.
//
// mcpbridge.{h,cpp} is what an MCP server over COMO reflection IS, but its
// caller until now has been a test in the same process: nothing outside could
// reach it, so what was being exercised was an agent written in C++ holding
// the bridge by the hand. This file puts the same six tools on the other side
// of a real boundary - JSON-RPC 2.0 over stdin/stdout, one request per line,
// which is what MCP means by the stdio transport - so that anything able to
// run a child process can use the device: an ArkTS application, a script, or
// an LLM that was told about a server and nothing else.
//
// What is NOT here: anything the bridge does not already do. No shelling out,
// no files, no network beyond the two pipes it was started with, and no
// knowledge of what the device can do - the tools are described here in the
// words a caller needs, and every answer is the text the bridge wrote.

#include "mcpbridge.h"

#include <comolog.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

using namespace como;
using namespace llmdevice;

namespace {

const char* PROTOCOL_VERSION = "2024-11-05";

//------------------------------------------------------------------ tools --

/**
 * One tool: the name a caller asks it by, what it is for in words (which is
 * the only thing an agent deciding which tool to reach for has to go on), and
 * the arguments it takes, as a JSON Schema written out rather than built -
 * the caller gets the schema back as text either way.
 */
struct Tool
{
    const char*    name;
    const char*    about;
    const char*    schema;
};

static const Tool TOOLS[] = {
    {
        "device_list_capabilities",
        "What the device can do. Every capability the component offers, by "
        "the name the device itself calls it, with the interfaces it answers "
        "to and how many methods it has. Ask this first: nothing else can be "
        "asked for until the names are known.",
        "{ \"type\": \"object\", \"properties\": {}, "
        "  \"additionalProperties\": false }"
    },
    {
        "device_inspect_capability",
        "What the device says about one capability: its methods, and for each "
        "of them the arguments it takes - their order, their names, which way "
        "each one goes (in / out / in_out), what kind of value each is, and "
        "the name of its type. This is everything a call has to be built out "
        "of; there is nowhere else to get it.",
        "{ \"type\": \"object\", \"properties\": { "
        "    \"capability\": { \"type\": \"string\", "
        "      \"description\": \"the name exactly as "
        "device_list_capabilities gave it\" } }, "
        "  \"required\": [ \"capability\" ], \"additionalProperties\": false }"
    },
    {
        "device_inspect_type",
        "What a named type is. An argument of kind Enum is worth the values "
        "of that enumeration and nothing else - they are not in the method's "
        "metadata - so they are asked for here by the name the metadata gave. "
        "A type that is an interface answers with the capability that "
        "implements it.",
        "{ \"type\": \"object\", \"properties\": { "
        "    \"type\": { \"type\": \"string\", "
        "      \"description\": \"the name a parameter's 'type' holds, which "
        "may carry '&' or '*' for how it is handed over\" } }, "
        "  \"required\": [ \"type\" ], \"additionalProperties\": false }"
    },
    {
        "device_create_object",
        "An object of one capability, which is what a method is asked of: a "
        "capability is a kind of thing, not a thing. Answered with the number "
        "the object is known by until it is released.",
        "{ \"type\": \"object\", \"properties\": { "
        "    \"capability\": { \"type\": \"string\", "
        "      \"description\": \"the name of the capability to make one of\" "
        "} }, "
        "  \"required\": [ \"capability\" ], \"additionalProperties\": false }"
    },
    {
        "device_release_object",
        "Hand back an object made earlier. The number is not given to another "
        "object afterwards, and a number that is nobody's is answered with "
        "false rather than with harm.",
        "{ \"type\": \"object\", \"properties\": { "
        "    \"object\": { \"type\": \"integer\", "
        "      \"description\": \"the number device_create_object answered "
        "with\" } }, "
        "  \"required\": [ \"object\" ], \"additionalProperties\": false }"
    },
    {
        "device_invoke",
        "Call one method of one object. 'arguments' has one entry per "
        "parameter of the method, in the order device_inspect_capability "
        "lists them: { } for a parameter that only comes out (its place is "
        "where the answer is put), and { \"kind\": <the 'kind' the metadata "
        "gave>, \"value\": <the value> } for one that goes in. An Array "
        "additionally carries \"elementKind\" and \"items\". An Interface is "
        "given the number of an object already made, or null. The answer says "
        "whether the call was made, the ecode it answered with, and every "
        "parameter that comes out with the value it now holds - including "
        "objects it answered with, which are given numbers of their own. "
        "A call that the device refuses is answered here too: refusal says "
        "\"called\": false and why, and continuing after it is up to the "
        "caller.",
        "{ \"type\": \"object\", \"properties\": { "
        "    \"object\": { \"type\": \"integer\", "
        "      \"description\": \"the number of the object the call is asked "
        "of\" }, "
        "    \"capability\": { \"type\": \"string\", "
        "      \"description\": \"the capability the call is meant for; leave "
        "it out, or give an empty string, to mean the one the object is of\" "
        "}, "
        "    \"method\": { \"type\": \"string\", "
        "      \"description\": \"the name exactly as device_inspect_"
        "capability gave it\" }, "
        "    \"arguments\": { \"type\": \"array\", "
        "      \"description\": \"one entry per parameter, in order\" } }, "
        "  \"required\": [ \"object\", \"method\" ], "
        "  \"additionalProperties\": false }"
    },
    {
        "device_runtime_account",
        "What the server process holds: how much memory, how many open files, "
        "how many threads, how many objects have been made since it started "
        "and how many it is still holding. An agent cannot see any of this "
        "through the other tools, and it is what tells you whether ten "
        "thousand calls left anything behind.",
        "{ \"type\": \"object\", \"properties\": {}, "
        "  \"additionalProperties\": false }"
    }
};

static const int TOOL_NUMBER = (int)(sizeof(TOOLS) / sizeof(TOOLS[0]));

Json SchemaOf(
    /* [in] */ const char* schema)
{
    Json j;
    std::string err;
    if (! Json::Parse(schema, j, &err)) {
        return JObj();
    }
    return j;
}

Json ToolsList()
{
    Json tools = JArr();
    for (int t = 0; t < TOOL_NUMBER; t++) {
        Json tool = JObj();
        JSet(tool, "name", JStr(TOOLS[t].name));
        JSet(tool, "description", JStr(TOOLS[t].about));
        JSet(tool, "inputSchema", SchemaOf(TOOLS[t].schema));
        JPush(tools, tool);
    }

    Json answer = JObj();
    JSet(answer, "tools", tools);
    return answer;
}

//------------------------------------------------------------ the resources --

/**
 * What a caller can read without calling anything, which for this server is
 * the same six answers the tools give, named by URI. Their reason for being
 * here rather than only among the tools: an agent given a resource has been
 * given the answer, not a way to ask.
 */
Json ResourcesList(
    /* [in] */ Bridge& bridge)
{
    Json list = JArr();

    Json top = JObj();
    JSet(top, "uri", JStr("device://capabilities"));
    JSet(top, "name", JStr("what the device can do"));
    JSet(top, "mimeType", JStr("application/json"));
    JPush(list, top);

    Json catalog = JObj();
    std::string err;
    if (Json::Parse(bridge.ListCapabilities(), catalog, &err)) {
        const Json* caps = catalog.Get("capabilities");
        if ((nullptr != caps) && (Json::Array == caps->kind)) {
            for (size_t i = 0; i < caps->items.size(); i++) {
                const Json* n = caps->items[i].Get("capability");
                if (nullptr == n) {
                    continue;
                }
                Json one = JObj();
                JSet(one, "uri", JStr("device://capability/" + n->text));
                JSet(one, "name", JStr("what " + n->text + " can do"));
                JSet(one, "mimeType", JStr("application/json"));
                JPush(list, one);
            }
        }
    }

    Json account = JObj();
    JSet(account, "uri", JStr("device://runtime"));
    JSet(account, "name", JStr("what this server is holding"));
    JSet(account, "mimeType", JStr("application/json"));
    JPush(list, account);

    Json answer = JObj();
    JSet(answer, "resources", list);
    return answer;
}

Json RuntimeAccount(
    /* [in] */ Bridge& bridge)
{
    Ledger ledger = Ledger::Read();

    Json memory = JObj();
    JSet(memory, "rssKb", JNum((double)ledger.rssKb));
    JSet(memory, "files", JNum((double)ledger.files));
    JSet(memory, "threads", JNum((double)ledger.threads));

    Json objects = JObj();
    JSet(objects, "held", JNum((double)bridge.ObjectsHeld()));
    JSet(objects, "made", JNum((double)bridge.ObjectsMade()));

    Json answer = JObj();
    JSet(answer, "attached", JBool(bridge.IsAttached()));
    JSet(answer, "process", memory);
    JSet(answer, "objects", objects);
    return answer;
}

/**
 * Read one resource: the same answers the tools give, keyed by URI. An
 * unknown URI is an error here, as asking for an unknown tool is.
 */
std::string ResourceRead(
    /* [in] */ Bridge& bridge,
    /* [in] */ const std::string& uri,
    /* [out] */ bool& found)
{
    found = true;

    if ("device://capabilities" == uri) {
        return bridge.ListCapabilities();
    }

    if ("device://runtime" == uri) {
        return RuntimeAccount(bridge).Write();
    }

    static const char* CAPABILITY = "device://capability/";
    if (0 == strncmp(uri.c_str(), CAPABILITY, strlen(CAPABILITY))) {
        return bridge.InspectCapability(uri.substr(strlen(CAPABILITY)));
    }

    static const char* TYPE = "device://type/";
    if (0 == strncmp(uri.c_str(), TYPE, strlen(TYPE))) {
        return bridge.InspectType(uri.substr(strlen(TYPE)));
    }

    found = false;
    return "";
}

//----------------------------------------------------------------- a tool ---

/**
 * One tool asked for by name, and answered the way MCP answers a tool: text
 * plus whether the call itself went wrong. What the DEVICE says - a method it
 * refused, a capability there is none of - is not a failure of the tool; it
 * is the answer, and it comes back as text like any other.
 */
Json CallTool(
    /* [in] */ Bridge& bridge,
    /* [in] */ const std::string& name,
    /* [in] */ const Json& given)
{
    Json text = JObj();

    if ("device_list_capabilities" == name) {
        JSet(text, "text", JStr(bridge.ListCapabilities()));
        return text;
    }

    if ("device_runtime_account" == name) {
        JSet(text, "text", JStr(RuntimeAccount(bridge).Write()));
        return text;
    }

    if ("device_inspect_capability" == name) {
        const Json* a = given.Get("capability");
        if ((nullptr == a) || (Json::Text != a->kind)) {
            JSet(text, "error", JStr("device_inspect_capability asks for "
                                     "'capability', a piece of text"));
            return text;
        }
        JSet(text, "text", JStr(bridge.InspectCapability(a->text)));
        return text;
    }

    if ("device_inspect_type" == name) {
        const Json* a = given.Get("type");
        if ((nullptr == a) || (Json::Text != a->kind)) {
            JSet(text, "error", JStr("device_inspect_type asks for 'type', "
                                     "a piece of text"));
            return text;
        }
        JSet(text, "text", JStr(bridge.InspectType(a->text)));
        return text;
    }

    if ("device_create_object" == name) {
        const Json* a = given.Get("capability");
        if ((nullptr == a) || (Json::Text != a->kind)) {
            JSet(text, "error", JStr("device_create_object asks for "
                                     "'capability', a piece of text"));
            return text;
        }
        std::string answer;
        (void)bridge.CreateObject(a->text, &answer);
        JSet(text, "text", JStr(answer));
        return text;
    }

    if ("device_release_object" == name) {
        const Json* a = given.Get("object");
        if ((nullptr == a) || (Json::Number != a->kind)) {
            JSet(text, "error", JStr("device_release_object asks for "
                                     "'object', the number of one"));
            return text;
        }
        Json released = JObj();
        JSet(released, "released", JBool(bridge.ReleaseObject((int)a->number)));
        JSet(text, "text", JStr(released.Write()));
        return text;
    }

    if ("device_invoke" == name) {
        const Json* object = given.Get("object");
        if ((nullptr == object) || (Json::Number != object->kind)) {
            JSet(text, "error", JStr("device_invoke asks for 'object', the "
                                     "number device_create_object gave"));
            return text;
        }
        const Json* method = given.Get("method");
        if ((nullptr == method) || (Json::Text != method->kind)) {
            JSet(text, "error", JStr("device_invoke asks for 'method', the "
                                     "name of one"));
            return text;
        }

        /**
         * The capability the call is meant for is optional: leaving it out
         * means the one the object already is of, and giving one that the
         * object is not of is answered by the device - it is exactly what an
         * agent that has mixed two capabilities up asks for.
         */
        std::string capability;
        const Json* c = given.Get("capability");
        if ((nullptr != c) && (Json::Text == c->kind)) {
            capability = c->text;
        }

        Json arguments = JArr();
        const Json* a = given.Get("arguments");
        if ((nullptr != a) && (Json::Array == a->kind)) {
            arguments = *a;
        }

        JSet(text, "text", JStr(bridge.Invoke((int)object->number, capability,
                                              method->text, arguments)));
        return text;
    }

    Json unknown = JObj();
    char buf[256];
    snprintf(buf, sizeof(buf), "no tool by the name '%s': what there is is "
                               "what tools/list answers with", name.c_str());
    JSet(unknown, "error", JStr(buf));
    return unknown;
}

//------------------------------------------------------------- json-rpc -----

Json Result(
    /* [in] */ const Json& id,
    /* [in] */ const Json& result)
{
    Json answer = JObj();
    JSet(answer, "jsonrpc", JStr("2.0"));
    JSet(answer, "id", id);
    JSet(answer, "result", result);
    return answer;
}

Json Failure(
    /* [in] */ const Json& id,
    /* [in] */ int code,
    /* [in] */ const std::string& message)
{
    Json error = JObj();
    JSet(error, "code", JNum((double)code));
    JSet(error, "message", JStr(message));

    Json answer = JObj();
    JSet(answer, "jsonrpc", JStr("2.0"));
    JSet(answer, "id", id);
    JSet(answer, "error", error);
    return answer;
}

/**
 * One request answered. A method the server has no answer for is an error
 * object; a notification (a request with no id) is answered with nothing, as
 * JSON-RPC asks.
 */
Json Answer(
    /* [in] */ Bridge& bridge,
    /* [in] */ const Json& request)
{
    Json noId = JNull();
    const Json* id = request.Get("id");
    if (nullptr == id) {
        id = &noId;
    }

    const Json* methodAsked = request.Get("method");
    if ((nullptr == methodAsked) || (Json::Text != methodAsked->kind)) {
        return Failure(*id, -32600, "the request has no 'method'");
    }
    std::string method = methodAsked->text;

    Json params = JObj();
    const Json* p = request.Get("params");
    if (nullptr != p) {
        params = *p;
    }

    if ("initialize" == method) {
        Json tools = JObj();
        JSet(tools, "listChanged", JBool(false));
        Json resources = JObj();
        JSet(resources, "subscribe", JBool(false));
        JSet(resources, "listChanged", JBool(false));

        Json ability = JObj();
        JSet(ability, "tools", tools);
        JSet(ability, "resources", resources);

        Json server = JObj();
        JSet(server, "name", JStr("como-device"));
        JSet(server, "version", JStr("0.1.0"));

        Json answer = JObj();
        JSet(answer, "protocolVersion", JStr(PROTOCOL_VERSION));
        JSet(answer, "capabilities", ability);
        JSet(answer, "serverInfo", server);
        JSet(answer, "instructions", JStr("Ask device_list_capabilities "
                        "first, then device_inspect_capability for the one "
                        "you want, then device_inspect_type for any argument "
                        "of kind Enum, then device_create_object to get an "
                        "object, then device_invoke. Nothing else is known "
                        "about the device, and every name you need comes out "
                        "of those answers."));
        return Result(*id, answer);
    }

    if ("ping" == method) {
        return Result(*id, JObj());
    }

    if ("tools/list" == method) {
        return Result(*id, ToolsList());
    }

    if ("resources/list" == method) {
        return Result(*id, ResourcesList(bridge));
    }

    if ("tools/call" == method) {
        const Json* name = params.Get("name");
        if ((nullptr == name) || (Json::Text != name->kind)) {
            return Failure(*id, -32602, "tools/call asks for 'name'");
        }

        Json arguments = JObj();
        const Json* a = params.Get("arguments");
        if ((nullptr != a) && (Json::Object == a->kind)) {
            arguments = *a;
        }

        Json called = CallTool(bridge, name->text, arguments);

        Json content = JArr();
        bool refused = false;

        const Json* why = called.Get("error");
        if (nullptr != why) {
            Json one = JObj();
            JSet(one, "type", JStr("text"));
            JSet(one, "text", JStr(why->text));
            JPush(content, one);
            refused = true;
        }
        else {
            Json one = JObj();
            JSet(one, "type", JStr("text"));
            JSet(one, "text", JStr(called.Get("text")->text));
            JPush(content, one);
        }

        Json answer = JObj();
        JSet(answer, "content", content);
        JSet(answer, "isError", JBool(refused));
        return Result(*id, answer);
    }

    if ("resources/read" == method) {
        const Json* uri = params.Get("uri");
        if ((nullptr == uri) || (Json::Text != uri->kind)) {
            return Failure(*id, -32602, "resources/read asks for 'uri'");
        }

        bool found = false;
        std::string body = ResourceRead(bridge, uri->text, found);
        if (! found) {
            return Failure(*id, -32602, "no resource at that uri");
        }

        Json one = JObj();
        JSet(one, "uri", JStr(uri->text));
        JSet(one, "mimeType", JStr("application/json"));
        JSet(one, "text", JStr(body));

        Json contents = JArr();
        JPush(contents, one);

        Json answer = JObj();
        JSet(answer, "contents", contents);
        return Result(*id, answer);
    }

    /**
     * A notification: answered with nothing at all, and therefore never with
     * anything written to the pipe. This is where an MCP client's
     * notifications/initialized and $/cancelled come to rest.
     */
    if (0 == strncmp(method.c_str(), "notifications/", 14)) {
        Json nothing = JNull();
        return nothing;
    }

    return Failure(*id, -32601, "no such method: " + method);
}

} // namespace

//------------------------------------------------------------------ main ----

/**
 * The two pipes are all this process has, and one of them carries nothing but
 * JSON-RPC. The runtime writes its own log to stdout, which would land in the
 * middle of a message and leave the caller unable to read either - so the
 * channel is taken aside onto its own descriptor and stdout is afterwards
 * nobody's. Stderr stays what it was, which is where a human being reads what
 * went wrong.
 */
int main(int argc, char** argv)
{
    Logger::SetLevel(Logger::ERROR);

    int saved = dup(STDOUT_FILENO);
    FILE* channel = nullptr;
    if (0 <= saved) {
        channel = fdopen(saved, "w");
    }
    if (nullptr == channel) {
        fprintf(stderr, "mcpDeviceServer: the standard output could not be "
                        "taken aside\n");
        return 1;
    }

    /**
     * The descriptor itself is given to nobody, and not merely stdout: what
     * the runtime writes its log to is not this FILE, so a wish expressed to
     * the FILE alone is a wish kept anywhere else. Anything in this process
     * that writes to descriptor 1 from here on writes nowhere.
     */
    int nowhere = open("/dev/null", O_WRONLY);
    if (0 > nowhere) {
        fprintf(stderr, "mcpDeviceServer: /dev/null could not be opened\n");
        fclose(channel);
        return 1;
    }
    (void)dup2(nowhere, STDOUT_FILENO);
    close(nowhere);

    /**
     * The device is given as its path, which is all there is to go on; a
     * server started for another component is simply given the other path.
     */
    std::string path = "DeviceCapability.so";
    if (2 <= argc) {
        path = argv[1];
    }
    else {
        const char* given = getenv("LLMDEVICE_PATH");
        if ((nullptr != given) && ('\0' != given[0])) {
            path = given;
        }
    }

    Bridge bridge;
    ECode ec = bridge.Attach(path);
    if (FAILED(ec)) {
        fprintf(stderr, "mcpDeviceServer: %s could not be opened: 0x%x\n",
                            path.c_str(), (unsigned)ec);
        fclose(channel);
        return 1;
    }

    if (nullptr != getenv("LLMDEVICE_SERVER_LOG")) {
        Json catalog;
        std::string err;
        if (Json::Parse(bridge.ListCapabilities(), catalog, &err)) {
            const Json* count = catalog.Get("count");
            if (nullptr != count) {
                fprintf(stderr, "mcpDeviceServer: %s, %d capabilities\n",
                                    path.c_str(), (int)count->number);
            }
        }
    }

    /**
     * One request per line until the caller closes the pipe, which is how an
     * MCP stdio session ends. Nothing here is started, threaded or waited
     * for: each line is answered before the next is read, so an answer can
     * never be about anything but the request it follows.
     */
    std::string line;
    while (true) {
        int c = getchar();
        if (EOF == c) {
            break;
        }

        if ('\r' == c) {
            continue;
        }

        if ('\n' != c) {
            line += (char)c;
            continue;
        }

        if (line.empty()) {
            continue;
        }

        Json request;
        std::string err;
        Json answer = Json::Parse(line, request, &err) ?
                        Answer(bridge, request) :
                        Failure(JNull(), -32700, "what was sent was not JSON");

        if (Json::Null != answer.kind) {
            fprintf(channel, "%s\n", answer.Write().c_str());
            fflush(channel);
        }

        line.clear();
    }

    bridge.Detach();
    fclose(channel);
    return 0;
}
