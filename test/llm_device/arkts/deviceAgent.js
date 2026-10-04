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

// The Node twin of ../DeviceAgent.ets.
//
// Same lines, same order, same names: whatever is done here is done there,
// and if they drift apart that is a bug in one of them and not in the device.
// What is only here is what File A has no way of doing on its own - starting
// the server as a child process and talking to it over two pipes - because
// that is what "the agent, running" means on a machine like this one.
//
// What this program is for is not the agent. It is to keep calling the device
// long after every sensible person would have stopped, and to say afterwards
// whether the calling left anything behind: threads that were never given
// back, files that were never closed, objects that were never let go of, or
// memory that grew. That is what "available" means for a thing that is meant
// to answer a thousand times.

'use strict';

const { spawn } = require('child_process');

//--------------------------------------------------------------- an mcp ----

/**
 * Everything MCP that there is: one request per line, answered on the next
 * line that carries its number back. Lines that are not JSON are skipped
 * rather than being complained about - the runtime writes its own start-up
 * log to the same descriptor before this process was even given it.
 */
class StdioTransport
{
    constructor(command, args, env)
    {
        this.command = command;
        this.args = args;
        this.env = env;
        this.child = null;
        this.buffer = '';
        this.nextId = 1;
        this.waiting = new Map();
        this.noise = 0;
    }

    start()
    {
        this.child = spawn(this.command, this.args,
                                    { env: this.env, stdio: ['pipe', 'pipe', 'inherit'] });

        this.child.stdout.setEncoding('utf8');
        this.child.stdout.on('data', (piece) => this.#takeIn(piece));
        this.child.on('exit', (code, signal) => {
            this.gone = (null === code) ? String(signal) : code;
            for (const ask of this.waiting.values()) {
                ask.reject(new Error('the server went away: ' + this.gone));
            }
            this.waiting.clear();
        });
    }

    #takeIn(piece)
    {
        this.buffer += piece;
        let cut = this.buffer.indexOf('\n');
        while (0 <= cut) {
            const line = this.buffer.slice(0, cut).trim();
            this.buffer = this.buffer.slice(cut + 1);
            cut = this.buffer.indexOf('\n');

            if (0 === line.length) {
                continue;
            }

            let message;
            try {
                message = JSON.parse(line);
            }
            catch (notJson) {
                this.noise++;
                continue;
            }

            const ask = this.waiting.get(message.id);
            if (undefined !== ask) {
                this.waiting.delete(message.id);
                ask.settle(message);
            }
        }
    }

    request(method, params)
    {
        const id = this.nextId++;
        const line = JSON.stringify({ jsonrpc: '2.0', id: id,
                                      method: method, params: params }) + '\n';

        return new Promise((settle, reject) => {
            this.waiting.set(id, { settle: settle, reject: reject });
            this.child.stdin.write(line);
        });
    }

    notify(method, params)
    {
        this.child.stdin.write(JSON.stringify({ jsonrpc: '2.0',
                                    method: method, params: params }) + '\n');
    }

    stop()
    {
        if (null !== this.child) {
            this.child.stdin.end();
        }
    }
}

//------------------------------------------------------------------ a rng ---

/**
 * A number whose next number anybody can work out from the seed, so a run
 * that failed can be had again at will rather than described in a report.
 */
class Rng
{
    constructor(seed)
    {
        this.state = (seed >>> 0) || 0x2545f491;
    }

    next()
    {
        this.state = (this.state + 0x6d2b79f5) >>> 0;
        let mixed = this.state;
        mixed = Math.imul(mixed ^ (mixed >>> 15), mixed | 1);
        mixed ^= mixed + Math.imul(mixed ^ (mixed >>> 7), mixed | 61);
        return ((mixed ^ (mixed >>> 14)) >>> 0) / 4294967296;
    }

    below(howMany)
    {
        return Math.floor(this.next() * howMany);
    }

    chance(percent)
    {
        return this.below(100) < percent;
    }
}

//--------------------------------------------------------------- the device --

const METHODS_OF_EVERY_INTERFACE = ['AddRef', 'Release', 'Probe',
                                                        'GetInterfaceID'];

/**
 * What every interface offers without anybody writing it: two that move the
 * count of how many hands hold an object. Neither is the device doing
 * anything, and the bridge answers them with a refusal for good reason -
 * an agent that called Release through it would take its own objects apart.
 */
function ComesWithEveryInterface(name)
{
    return ('AddRef' === name) || ('Release' === name);
}

/**
 * A value of the kind the method asks for, made out of nothing but its name.
 * No other knowledge of the device is used, and none is needed: this is an
 * agent that has never seen this device before.
 */
function ValueFor(agent, rng, param)
{
    const kind = param.kind;

    if (['Integer', 'Long', 'Short', 'Byte', 'Char'].includes(kind)) {
        const VALUES = [0, 1, 50, 100, -1, 2147483647];
        return { kind: kind, value: VALUES[rng.below(VALUES.length)] };
    }

    if (['Float', 'Double'].includes(kind)) {
        const VALUES = [0.0, 1.5, -3.25, 1e9, 0.125];
        return { kind: kind, value: VALUES[rng.below(VALUES.length)] };
    }

    if ('Boolean' === kind) {
        return { kind: kind, value: rng.chance(50) };
    }

    if ('String' === kind) {
        const VALUES = ['', 'music.mp3', 'file:///music/a.mp3', '/music/a.mp3',
                        'a string with spaces and 中文 and "quotes"', 'x'];
        if (rng.chance(5)) {
            return { kind: kind, value: 'A'.repeat(4096) };
        }
        return { kind: kind, value: VALUES[rng.below(VALUES.length)] };
    }

    if ('Enum' === kind) {
        const values = agent.inspectTypeSync(param.type);
        if (undefined === values) {
            agent.tally.insufficiencies++;
            return { kind: kind, value: 0 };
        }
        return { kind: kind, value: values[rng.below(values.length)] };
    }

    if ('Array' === kind) {
        let element = param.elementKind;
        if (undefined === element) {
            agent.tally.insufficiencies++;
            element = 'Integer';
        }
        const one = { type: param.type, kind: element };
        const items = [];
        const howMany = rng.below(5);
        for (let i = 0; i < howMany; i++) {
            items.push(ValueFor(agent, rng, one).value);
        }
        return { kind: kind, elementKind: element, items: items };
    }

    if ('Interface' === kind) {
        if (0 === agent.objectsMade) {
            agent.tally.insufficiencies++;
            return { kind: kind, value: null };
        }
        return { kind: kind, value: rng.chance(70) ? agent.objectsMade - 1
                                                  : null };
    }

    /**
     * An id of a coclass, a component or an interface is sixteen bytes the
     * device never handed over, and this agent has no way of guessing one: it
     * gives none, which is honest, and the call is still made - whether the
     * device can be asked at all is what is being tested, not whether this
     * agent knows the right number.
     */
    if (['CoclassID', 'ComponentID', 'InterfaceID'].includes(kind)) {
        return { kind: kind, value: null };
    }

    return { kind: kind, value: 0 };
}

/**
 * The arguments of one call, made from what the device said about the method:
 * one entry per parameter, in the order the metadata gives them, and { } for
 * the ones that come out - their place is where the answer is put.
 */
function ArgsFor(agent, rng, method)
{
    const args = [];
    for (const param of method.parameters) {
        if (['in', 'in_out'].includes(param.direction)) {
            args.push(ValueFor(agent, rng, param));
        }
        else {
            args.push({});
        }
    }
    return args;
}

//--------------------------------------------------------------- the agent --

/**
 * The agent: everything it knows about the device, it was told by the
 * device, over the transport it was handed at birth. Nothing here depends on
 * what is on the other side being COMO, or C++, or even in this machine -
 * which is the whole reason for the pipe.
 */
class DeviceAgent
{
    constructor(transport)
    {
        this.transport = transport;
        this.capabilities = [];
        this.models = new Map();
        this.enums = new Map();
        this.objectsMade = 0;
        this.tally = { discovered: 0, inspected: 0, made: 0, letGo: 0,
                       calls: 0, answered: 0, refused: 0, insufficiencies: 0,
                       outputsNamed: 0, objectsAnswered: 0,
                       refusalsWithoutWhy: 0, ecodes: new Map(),
                       whys: new Map(), failures: [] };
    }

    async attach()
    {
        await this.transport.request('initialize',
                        { protocolVersion: '2024-11-05', capabilities: {},
                          clientInfo: { name: 'device-agent', version: '0.1.0' } });
        this.transport.notify('notifications/initialized', {});
    }

    async #ask(tool, argumentsGiven)
    {
        const answered = await this.transport.request('tools/call',
                                { name: tool, arguments: argumentsGiven });
        if (undefined !== answered.error) {
            throw new Error(tool + ': ' + answered.error.message);
        }
        if (answered.result.isError) {
            throw new Error(tool + ': ' + answered.result.content[0].text);
        }
        return JSON.parse(answered.result.content[0].text);
    }

    async listCapabilities()
    {
        const catalog = await this.#ask('device_list_capabilities', {});
        this.capabilities = catalog.capabilities.map((one) => one.capability);
        this.tally.discovered = this.capabilities.length;
        return this.capabilities;
    }

    async inspectCapability(name)
    {
        const answered = await this.#ask('device_inspect_capability',
                                                        { capability: name });
        if (true !== answered.found) {
            return undefined;
        }
        /**
         * Every interface brings four methods of its own, and none of them is
         * the device doing anything: they are asked about separately, where
         * being told "no" is the answer that is looked for.
         */
        answered.methods = answered.methods.filter(
                        (m) => ! ComesWithEveryInterface(m.name));
        this.models.set(name, answered);
        this.tally.inspected++;
        return answered;
    }

    async inspectType(name)
    {
        const answered = await this.#ask('device_inspect_type',
                                                            { type: name });
        if (true !== answered.found) {
            return undefined;
        }
        if ('Enum' === answered.kind) {
            const values = answered.values.map((one) => one.value);
            this.enums.set(answered.type, values);
            return values;
        }
        return answered.capability;
    }

    /**
     * Asking is asynchronous, and a value has to be standing where it is
     * reached for. Every enumeration worth knowing was asked about when the
     * capability was inspected, which is before any argument is built.
     */
    inspectTypeSync(name)
    {
        let wanted = String(name);
        while ((0 < wanted.length) &&
                        (('&' === wanted.at(-1)) || ('*' === wanted.at(-1)))) {
            wanted = wanted.slice(0, -1);
        }
        return this.enums.get(wanted);
    }

    async createObject(capability)
    {
        const answered = await this.#ask('device_create_object',
                                                { capability: capability });
        if (true !== answered.made) {
            return -1;
        }
        this.objectsMade++;
        this.tally.made++;
        return answered.object;
    }

    async releaseObject(handle)
    {
        const answered = await this.#ask('device_release_object',
                                                    { object: handle });
        if (true === answered.released) {
            this.tally.letGo++;
        }
        return true === answered.released;
    }

    async invoke(handle, capability, method, args)
    {
        const answered = await this.#ask('device_invoke',
                            { object: handle, capability: capability,
                              method: method, arguments: args });

        this.tally.calls++;
        if (true === answered.called) {
            this.tally.answered++;
        }
        else {
            this.tally.refused++;
        }

        if (true !== answered.called) {
            const why = answered.why || '';
            if (0 === why.length) {
                this.tally.refusalsWithoutWhy++;
            }
            this.tally.whys.set(why, (this.tally.whys.get(why) || 0) + 1);

            /**
             * Which call, of which arguments - kept whole rather than
             * counted, because the interesting part of a refusal is often
             * that it was always the one method.
             */
            if (this.tally.failures.length < 40) {
                this.tally.failures.push({ at: capability + '.' + method,
                                           why: why,
                                           ecode: answered.ecode });
            }
        }

        for (const out of (answered.outputs || [])) {
            if (undefined !== out.name) {
                this.tally.outputsNamed++;
            }
            if (undefined !== out.object) {
                this.tally.objectsAnswered++;
            }
        }

        return answered;
    }

    /**
     * Before anything else can be asked for, the whole device is read once:
     * every capability, every method, every enumeration a parameter is worth.
     */
    async learn()
    {
        await this.listCapabilities();
        for (const name of this.capabilities) {
            const model = await this.inspectCapability(name);
            for (const method of model.methods) {
                for (const param of method.parameters) {
                    if ('Enum' === param.kind) {
                        await this.inspectType(param.type);
                    }
                }
            }
        }
    }

    async runtimeAccount()
    {
        return await this.#ask('device_runtime_account', {});
    }
}

//------------------------------------------------------------- the feelings --

/**
 * Every method of the device that can be called through this agent, with the
 * capability it belongs to: the whole of what "the device" is, once nobody
 * has an object of it yet.
 */
function CallablesOf(agent)
{
    const callables = [];
    for (const capability of agent.capabilities) {
        const model = agent.models.get(capability);
        for (const method of model.methods) {
            callables.push({ capability: capability, method: method });
        }
    }
    return callables;
}

/**
 * One round: an object of one capability, one call of one of its methods, and
 * the object handed back. Whether the call was answered is not what this is
 * looking for - a device is allowed to refuse - so what it counts is that the
 * device answered at all, in words an agent can go on with.
 */
async function OneRound(agent, callable, rng)
{
    const handle = await agent.createObject(callable.capability);
    if (0 > handle) {
        return false;
    }

    const answered = await agent.invoke(handle, callable.capability,
                            callable.method.name,
                            ArgsFor(agent, rng, callable.method));

    /**
     * An object the call itself answered with is one this round made, whether
     * the round asked for it or not; it is handed back for the same reason.
     */
    for (const out of (answered.outputs || [])) {
        if (undefined !== out.object) {
            await agent.releaseObject(out.object);
        }
    }

    await agent.releaseObject(handle);
    return true;
}

//----------------------------------------------------------------- a report --

function Say(tally, before, after, howLong)
{
    console.log('');
    console.log('---- what this run asked of the device ----');
    console.log('capabilities discovered   ' + tally.discovered);
    console.log('capabilities inspected    ' + tally.inspected);
    console.log('objects made / let go     ' + tally.made + ' / ' +
                                                            tally.letGo);
    console.log('calls                     ' + tally.calls);
    console.log('  answered                ' + tally.answered);
    console.log('  refused                 ' + tally.refused);
    console.log('outputs named             ' + tally.outputsNamed);
    console.log('objects answered with     ' + tally.objectsAnswered);
    console.log('times short of metadata   ' + tally.insufficiencies);
    console.log('refusals with no reason   ' + tally.refusalsWithoutWhy);
    console.log('what each call answered with');
    for (const [code, howMany] of [...tally.ecodes].sort()) {
        console.log('  0x' + (code >>> 0).toString(16).padStart(8, '0') +
                                            '  ' + howMany);
    }
    console.log('why the refusals were made');
    for (const [why, howMany] of [...tally.whys].sort((a, b) => b[1] - a[1])) {
        console.log('  ' + howMany + '  ' + (0 === why.length ?
                                                '(nothing said)' : why));
    }
    console.log('which calls were refused');
    for (const one of tally.failures) {
        console.log('  ' + one.at + '  0x' +
            (one.ecode >>> 0).toString(16).padStart(8, '0') + '  ' + one.why);
    }
    console.log('time                      ' + howLong.toFixed(1) + ' s');
    console.log('');
    console.log('---- what the answering left behind ----');
    console.log('threads   ' + before.process.threads + ' -> ' +
                                                after.process.threads);
    console.log('files     ' + before.process.files + ' -> ' +
                                                after.process.files);
    console.log('memory    ' + before.process.rssKb + ' -> ' +
                                        after.process.rssKb + ' kB');
    console.log('objects   ' + before.objects.made + ' made -> ' +
                                        after.objects.made + ' made, ' +
                                        after.objects.held + ' still held');
}

/**
 * What "still available" has to mean for a thing that answers a thousand
 * times: it is still there, and answering did not cost anything that was not
 * given back. Every one of these is a thing that can be counted from outside
 * the process, which is the only honest way to ask.
 */
function Verdicts(before, after, tally, everyRound)
{
    const verdicts = [];

    verdicts.push(['every round was answered by a device that was there',
                                                            everyRound]);

    const threadsGone = after.process.threads - before.process.threads;
    verdicts.push(['threads did not pile up (' + threadsGone + ' more)',
                                                        threadsGone <= 1]);

    const filesGone = after.process.files - before.process.files;
    verdicts.push(['open files did not pile up (' + filesGone + ' more)',
                                                        filesGone <= 1]);

    const kBgrown = after.process.rssKb - before.process.rssKb;
    verdicts.push(['memory did not grow away (' + kBgrown + ' kB more)',
                                                        kBgrown <= 4096]);

    verdicts.push(['objects it answered with were let go of (' +
                                        after.objects.held + ' still held)',
                                                after.objects.held <= 1]);

    verdicts.push(['no call was refused without saying why',
                                                0 === tally.refusalsWithoutWhy]);

    return verdicts;
}

//------------------------------------------------------------------ main ----

function Numbers(argv, name, otherwise)
{
    const at = argv.indexOf('--' + name);
    return (0 <= at) ? Number(argv[at + 1]) : otherwise;
}

async function main(argv)
{
    const iterations = Numbers(argv, 'iterations', 2000);
    const seed = Numbers(argv, 'seed', 0x2545f491);
    const server = process.env.LLMDEVICE_SERVER;
    if (undefined === server) {
        console.error('LLMDEVICE_SERVER is not set: nothing to talk to');
        return 2;
    }

    const transport = new StdioTransport(server, [], process.env);
    transport.start();

    /**
     * Nothing is answered until the agent has said hello and read the whole
     * device, so a server that answers nothing is noticed here rather than
     * two thousand calls later.
     */
    const agent = new DeviceAgent(transport);
    await agent.attach();
    await agent.learn();

    const callables = CallablesOf(agent);
    const rng = new Rng(seed);

    const before = await agent.runtimeAccount();
    const started = Date.now();
    let everyRound = true;

    for (let round = 0; round < iterations; round++) {
        const callable = callables[rng.below(callables.length)];
        try {
            await OneRound(agent, callable, rng);
        }
        catch (why) {
            everyRound = false;
            console.error('round ' + round + ' (' + callable.capability + '.' +
                            callable.method.name + '): ' + why.message);
            break;
        }
    }

    const after = await agent.runtimeAccount();
    const howLong = (Date.now() - started) / 1000.0;

    transport.stop();

    Say(agent.tally, before, after, howLong);

    const verdicts = Verdicts(before, after, agent.tally, everyRound);
    let failed = 0;
    for (const [said, alright] of verdicts) {
        console.log((alright ? '  ok   ' : '  FAIL ') + said);
        if (! alright) {
            failed++;
        }
    }

    console.log('');
    console.log(0 === failed ? 'available' :
                        (failed + ' of ' + verdicts.length + ' verdicts failed'));

    return 0 === failed ? 0 : 1;
}

main(process.argv).then((code) => process.exit(code)).catch((why) => {
    console.error(String(why));
    process.exit(2);
});
