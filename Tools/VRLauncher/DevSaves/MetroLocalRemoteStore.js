// Local implementation of Metro's synchronous Remote Storage file operations.
// File bytes stay unchanged. All paths are basenames beneath the private profile.
function createMetroLocalRemoteStore(root) {
    const kernel = Process.getModuleByName('kernel32.dll');
    function api(name, result, args) {
        return new NativeFunction(kernel.getExportByName(name), result, args);
    }
    const open = api('CreateFileW', 'pointer', ['pointer', 'uint', 'uint', 'pointer', 'uint', 'uint', 'pointer']);
    const read = api('ReadFile', 'int', ['pointer', 'pointer', 'uint', 'pointer', 'pointer']);
    const write = api('WriteFile', 'int', ['pointer', 'pointer', 'uint', 'pointer', 'pointer']);
    const close = api('CloseHandle', 'int', ['pointer']);
    const flush = api('FlushFileBuffers', 'int', ['pointer']);
    const move = api('MoveFileExW', 'int', ['pointer', 'pointer', 'uint']);
    const remove = api('DeleteFileW', 'int', ['pointer']);
    const attributes = api('GetFileAttributesExW', 'int', ['pointer', 'int', 'pointer']);
    const first = api('FindFirstFileW', 'pointer', ['pointer', 'pointer']);
    const next = api('FindNextFileW', 'int', ['pointer', 'pointer']);
    const findClose = api('FindClose', 'int', ['pointer']);
    const disk = api('GetDiskFreeSpaceExW', 'int', ['pointer', 'pointer', 'pointer', 'pointer']);
    const invalid = ptr(-1), limit = 100 * 1024 * 1024;
    let revision = 0, listedRevision = -1, entries = [], sequence = 0;
    const rootWide = Memory.allocUtf16String(root);
    function valid(name) {
        return typeof name === 'string' && /^[a-zA-Z0-9][a-zA-Z0-9_.-]{0,127}$/.test(name);
    }
    function path(name) { return Memory.allocUtf16String(root + '\\' + name); }
    function stat(name) {
        if (!valid(name)) return null;
        const data = Memory.alloc(36);
        if (!attributes(path(name), 0, data) || (data.readU32() & (0x10 | 0x400))) return null;
        const size = data.add(32).readU32() + data.add(28).readU32() * 4294967296;
        const ticks = data.add(20).readU32() + data.add(24).readU32() * 4294967296;
        return {size, timestamp: Math.floor(ticks / 10000000 - 11644473600)};
    }
    function writeFile(name, data, size) {
        if (!valid(name) || data.isNull() || size < 0 || size > limit) return false;
        const temporary = path('.__metro-write-' + Process.id + '-' + (++sequence) + '.tmp');
        let handle = open(temporary, 0x40000000, 0, ptr(0), 1, 0x80, ptr(0)), committed = false;
        if (handle.equals(invalid)) return false;
        try {
            const actual = Memory.alloc(4);
            let offset = 0;
            while (offset < size) {
                if (!write(handle, data.add(offset), size - offset, actual, ptr(0))) return false;
                const count = actual.readU32();
                if (!count || count > size - offset) return false;
                offset += count;
            }
            if (!flush(handle)) return false;
            close(handle); handle = invalid;
            // Atomic replacement never leaves a partially overwritten save.
            if (!move(temporary, path(name), 1 | 8)) return false;
            committed = true; ++revision; return true;
        } finally {
            if (!handle.equals(invalid)) close(handle);
            if (!committed) remove(temporary);
        }
    }
    function readFile(name, output, capacity) {
        const info = stat(name);
        if (!info || output.isNull() || capacity <= 0) return 0;
        const wanted = Math.min(info.size, capacity, limit);
        const handle = open(path(name), 0x80000000, 1, ptr(0), 3, 0x80, ptr(0));
        if (handle.equals(invalid)) return 0;
        let offset = 0;
        try {
            const actual = Memory.alloc(4);
            while (offset < wanted) {
                if (!read(handle, output.add(offset), wanted - offset, actual, ptr(0))) break;
                const count = actual.readU32();
                if (!count || count > wanted - offset) break;
                offset += count;
            }
            return offset;
        } finally { close(handle); }
    }
    function deleteFile(name) {
        if (!stat(name) || !remove(path(name))) return false;
        ++revision; return true;
    }
    function list() {
        if (listedRevision === revision) return entries;
        const found = [], data = Memory.alloc(592), handle = first(path('*'), data);
        if (!handle.equals(invalid)) {
            try {
                do {
                    const name = data.add(44).readUtf16String();
                    if (valid(name) && !(data.readU32() & (0x10 | 0x400))) {
                        const size = data.add(32).readU32() + data.add(28).readU32() * 4294967296;
                        found.push({name, size, pointer: Memory.allocUtf8String(name)});
                    }
                } while (next(handle, data));
            } finally { findClose(handle); }
        }
        found.sort((a, b) => a.name.localeCompare(b.name));
        entries = found; listedRevision = revision; return entries;
    }
    function quota() {
        const values = Memory.alloc(24);
        if (!disk(rootWide, values, values.add(8), values.add(16))) return null;
        return {available: values.readU64(), total: values.add(8).readU64()};
    }
    return {valid, stat, write: writeFile, read: readFile, remove: deleteFile, list, quota};
}
