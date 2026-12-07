// Process-local ISteamRemoteStorage interfaces for the isolated launcher.
// Windows ABI: Valve's interface 012 (SDK 1.32) and 016 (SDK 1.64).
// No original Remote Storage method is forwarded and no account setting changes.
var metroRemoteStorageIsolation = (() => {
    const store = createMetroLocalRemoteStore(REMOTE_STORE_ROOT);
    const keep = [], seen = new Set(), hooked = new Set();
    let testing = false;
    let steamGuardArmed = false;
    const nt = Process.getModuleByName('ntdll.dll');
    const terminateRemote = new NativeFunction(nt.getExportByName('NtTerminateProcess'),
        'int', ['pointer', 'int']);
    function fail(reason) {
        send({event: 'isolation-failure', api: 'SteamRemoteStorage', error: reason});
        terminateRemote(ptr(-1), -1073741790);
        throw Error(reason);
    }
    function note(version, method) {
        if (testing) return;
        const key = version + ':' + method;
        if (!seen.has(key)) {
            seen.add(key);
            send({event: 'remote-storage-local', version, method});
        }
    }
    function callback(version, method, result, args, action) {
        const fn = new NativeCallback((...values) => {
            note(version, method);
            try { return action(...values); }
            catch (error) { return fail(method + ': ' + error); }
        }, result, args);
        keep.push(fn);
        return fn;
    }
    function make(version) {
        const modern = version === '016', count = modern ? 59 : 52;
        const table = Memory.alloc(count * Process.pointerSize), object = Memory.alloc(Process.pointerSize);
        const unexpected = new NativeCallback(() => fail('Unexpected offline interface method'),
            'void', ['pointer']);
        keep.push(table, object, unexpected);
        for (let i = 0; i < count; ++i) table.add(i * Process.pointerSize).writePointer(unexpected);
        object.writePointer(table);
        function method(slot, name, result, args, value, action) {
            table.add(slot * Process.pointerSize).writePointer(callback(version, name, result,
                ['pointer', ...args], action || (() => value)));
        }
        function filename(p) { return p.isNull() ? '' : p.readCString(); }
        method(0, 'FileWrite', 'uint8', ['pointer', 'pointer', 'int'], 0,
            (_self, name, data, size) => +store.write(filename(name), data, size));
        method(1, 'FileRead', 'int', ['pointer', 'pointer', 'int'], 0,
            (_self, name, output, capacity) => store.read(filename(name), output, capacity));
        if (modern) {
            method(2, 'FileWriteAsync', 'uint64', ['pointer', 'pointer', 'uint'], 0);
            method(3, 'FileReadAsync', 'uint64', ['pointer', 'uint', 'uint'], 0);
            method(4, 'FileReadAsyncComplete', 'uint8', ['uint64', 'pointer', 'uint'], 0);
        }
        const shift = modern ? 3 : 0;
        method(2 + shift, 'FileForget', 'uint8', ['pointer'], 0,
            (_self, name) => +!!store.stat(filename(name)));
        method(3 + shift, 'FileDelete', 'uint8', ['pointer'], 0,
            (_self, name) => +store.remove(filename(name)));
        method(4 + shift, 'FileShare', 'uint64', ['pointer'], 0);
        method(5 + shift, 'SetSyncPlatforms', 'uint8', ['pointer', 'int'], 0,
            (_self, name) => +!!store.stat(filename(name)));
        method(6 + shift, 'FileWriteStreamOpen', 'uint64', ['pointer'], new UInt64('0xffffffffffffffff'));
        method(7 + shift, 'FileWriteStreamWriteChunk', 'uint8', ['uint64', 'pointer', 'int'], 0);
        method(8 + shift, 'FileWriteStreamClose', 'uint8', ['uint64'], 0);
        method(9 + shift, 'FileWriteStreamCancel', 'uint8', ['uint64'], 0);
        method(10 + shift, 'FileExists', 'uint8', ['pointer'], 0,
            (_self, name) => +!!store.stat(filename(name)));
        method(11 + shift, 'FilePersisted', 'uint8', ['pointer'], 0);
        method(12 + shift, 'GetFileSize', 'int', ['pointer'], 0,
            (_self, name) => { const s = store.stat(filename(name)); return s ? s.size : 0; });
        method(13 + shift, 'GetFileTimestamp', 'int64', ['pointer'], 0,
            (_self, name) => { const s = store.stat(filename(name)); return s ? s.timestamp : 0; });
        method(14 + shift, 'GetSyncPlatforms', 'int', ['pointer'], 0,
            (_self, name) => store.stat(filename(name)) ? 1 : 0);
        method(15 + shift, 'GetFileCount', 'int', [], 0, () => store.list().length);
        method(16 + shift, 'GetFileNameAndSize', 'pointer', ['int', 'pointer'], null,
            (_self, index, size) => {
                const entries = store.list(), item = index >= 0 && index < entries.length ? entries[index] : null;
                if (!size.isNull()) size.writeS32(item ? item.size : 0);
                return item ? item.pointer : ptr(0);
            });
        method(17 + shift, 'GetQuota', 'uint8', ['pointer', 'pointer'], 0,
            (_self, total, available) => {
                const quota = store.quota();
                for (const [p, value] of [[total, quota ? quota.total : new UInt64(0)],
                    [available, quota ? quota.available : new UInt64(0)]]) if (!p.isNull()) {
                    if (modern) p.writeU64(value); else p.writeS32(Math.min(2147483647, value.toNumber()));
                }
                return quota ? 1 : 0;
            });
        method(18 + shift, 'IsCloudEnabledForAccount', 'uint8', [], 0);
        method(19 + shift, 'IsCloudEnabledForApp', 'uint8', [], 0);
        method(20 + shift, 'SetCloudEnabledForApp', 'void', ['uint8'], undefined);
        if (modern) {
            method(55, 'GetLocalFileChangeCount', 'int', [], 0);
            method(56, 'GetLocalFileChange', 'pointer', ['int', 'pointer', 'pointer'], null,
                (_self, _index, change, kind) => {
                    if (!change.isNull()) change.writeS32(0);
                    if (!kind.isNull()) kind.writeS32(0);
                    return ptr(0);
                });
            method(57, 'BeginFileWriteBatch', 'uint8', [], 0);
            method(58, 'EndFileWriteBatch', 'uint8', [], 0);
        }
        return object;
    }
    const interfaces = {'012': make('012'), '016': make('016')};
    function selftest() {
        let checks = 0;
        testing = true;
        try {
            for (const version of ['012', '016']) {
                const object = interfaces[version], table = object.readPointer();
                const modern = version === '016', shift = modern ? 3 : 0;
                function call(slot, result, types, args) {
                    return new NativeFunction(table.add(slot * Process.pointerSize).readPointer(),
                        result, ['pointer', ...types])(object, ...args);
                }
                function check(value) { if (!value) throw Error('Offline ABI check ' + checks); ++checks; }
                const testName = 'metro-isolation-selftest-' + Process.id + '-' + version + '.dat';
                const name = Memory.allocUtf8String(testName), bytes = Memory.alloc(32), output = Memory.alloc(40);
                const before = call(15 + shift, 'int', [], []);
                check(!store.stat(testName));
                bytes.writeByteArray(new Array(32).fill(0x5a));
                output.writeByteArray(new Array(40).fill(0x33));
                check(call(0, 'uint8', ['pointer', 'pointer', 'int'], [name, bytes, 32]) === 1);
                check(call(1, 'int', ['pointer', 'pointer', 'int'], [name, output, 40]) === 32);
                check(output.readU32() === 0x5a5a5a5a && output.add(32).readU32() === 0x33333333);
                check(bytes.readU32() === 0x5a5a5a5a);
                check(call(6 + shift, 'uint64', ['pointer'], [name]).toString(16) === 'ffffffffffffffff');
                check(call(15 + shift, 'int', [], []) === before + 1);
                let index = -1;
                for (let i = 0; i <= before; ++i) {
                    const text = call(16 + shift, 'pointer', ['int', 'pointer'], [i, bytes]);
                    if (!text.isNull() && text.readCString() === testName) index = i;
                }
                check(index >= 0);
                check(call(16 + shift, 'pointer', ['int', 'pointer'], [index, bytes]).readCString() === testName);
                check(bytes.readS32() === 32 && bytes.add(4).readU32() === 0x5a5a5a5a);
                check(call(17 + shift, 'uint8', ['pointer', 'pointer'], [bytes.add(8), bytes.add(20)]) === 1);
                check((modern ? bytes.add(8).readU64().toNumber() : bytes.add(8).readS32()) > 0);
                check((modern ? bytes.add(20).readU64().toNumber() : bytes.add(20).readS32()) > 0);
                check(bytes.add(modern ? 16 : 12).readU32() === 0x5a5a5a5a);
                check(bytes.add(modern ? 28 : 24).readU32() === 0x5a5a5a5a);
                check(call(18 + shift, 'uint8', [], []) === 0);
                check(call(19 + shift, 'uint8', [], []) === 0);
                call(20 + shift, 'void', ['uint8'], [1]);
                check(call(19 + shift, 'uint8', [], []) === 0);
                const invalidName = Memory.allocUtf8String('..\\user.cfg');
                check(call(0, 'uint8', ['pointer', 'pointer', 'int'], [invalidName, bytes, 32]) === 0);
                check(call(10 + shift, 'uint8', ['pointer'], [name]) === 1);
                check(call(3 + shift, 'uint8', ['pointer'], [name]) === 1);
                check(call(15 + shift, 'int', [], []) === before);
            }
        } finally { testing = false; }
        send({event: 'remote-storage-selftest', interfaces: 2, checks});
        return checks === 44;
    }
    function select(version) {
        const match = /^STEAMREMOTESTORAGE_INTERFACE_VERSION(012|016)$/.exec(version);
        if (!match) return fail('Unsupported Remote Storage interface: ' + version);
        note(match[1], 'interface-acquired');
        return interfaces[match[1]];
    }
    const accessors = {
        SteamRemoteStorage: callback('012', 'interface-acquired', 'pointer', [], () => interfaces['012']),
        SteamAPI_SteamRemoteStorage_v016: callback('016', 'interface-acquired', 'pointer', [], () => interfaces['016'])
    };
    // Metro also resolves its accessors dynamically. Replace the returned
    // accessor itself so even a previously cached SDK interface cannot escape.
    for (const moduleName of ['kernel32.dll', 'kernelbase.dll']) {
        const module = Process.getModuleByName(moduleName), address = module.getExportByName('GetProcAddress');
        if (hooked.has(address.toString())) continue;
        hooked.add(address.toString());
        keep.push(Interceptor.attach(address, {
            onEnter(args) {
                this.remoteAccessor = null;
                if (args[1].compare(ptr(0xffff)) <= 0) return;
                const name = args[1].readCString();
                if (Object.prototype.hasOwnProperty.call(accessors, name)) this.remoteAccessor = name;
            },
            onLeave(result) {
                if (this.remoteAccessor && !result.isNull()) result.replace(accessors[this.remoteAccessor]);
            }
        }));
    }
    function attach(module, name, versionIndex, fixedVersion) {
        const address = module.findExportByName(name);
        if (!address || hooked.has(address.toString())) return;
        hooked.add(address.toString());
        keep.push(Interceptor.attach(address, {
            onEnter(args) {
                this.remoteVersion = fixedVersion || null;
                if (versionIndex !== null) {
                    const version = args[versionIndex].isNull() ? '' : args[versionIndex].readCString();
                    if (version && version.startsWith('STEAMREMOTESTORAGE_INTERFACE_VERSION'))
                        this.remoteVersion = version;
                }
            },
            onLeave(result) {
                if (this.remoteVersion) result.replace(select(this.remoteVersion));
            }
        }));
    }
    const observer = Process.attachModuleObserver({onAdded(module) {
        if (module.name.toLowerCase() !== 'steam_api64.dll') return;
        const restart = module.findExportByName('SteamAPI_RestartAppIfNecessary');
        if (DEV_STEAM_LAUNCH && restart) {
            // A Steam relaunch would create a second process without this guard.
            const noRestart = new NativeCallback(() => 0, 'bool', ['uint']);
            keep.push(noRestart);
            Interceptor.replace(restart, noRestart);
        }
        attach(module, 'SteamRemoteStorage', null, 'STEAMREMOTESTORAGE_INTERFACE_VERSION012');
        attach(module, 'SteamAPI_SteamRemoteStorage_v016', null, 'STEAMREMOTESTORAGE_INTERFACE_VERSION016');
        for (const name of ['SteamInternal_FindOrCreateUserInterface',
            'SteamInternal_FindOrCreateGameServerInterface']) attach(module, name, 1, null);
        for (const name of ['SteamAPI_ISteamClient_GetISteamRemoteStorage',
            'SteamAPI_ISteamClient_GetISteamGenericInterface']) attach(module, name, 3, null);
        attach(module, 'SteamInternal_CreateInterface', 0, null);
        steamGuardArmed = true;
        send({event: 'remote-storage-guard-armed', module: module.path});
    }});
    keep.push(observer);
    return {interfaces, keep, ready(requireSteam) { return (!requireSteam || steamGuardArmed) && selftest(); }};
})();
