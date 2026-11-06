#pragma once
#include <windows.h>

namespace WorldStaticResourceAccess {
using Operation = void(*)(void*);

// Draw callbacks already own Metro's render lock. Its streaming worker can
// own the archive lock while waiting for that render lock. Never wait for
// archive OR cache ownership here; native lookup re-enters both recursively.
// SEH cleanup matters: GatherGuarded catches native access faults outside us.
inline bool Try(CRITICAL_SECTION* archive, CRITICAL_SECTION* cache,
    Operation operation, void* context) {
    if (!TryEnterCriticalSection(archive)) return false;
    __try {
        if (!TryEnterCriticalSection(cache)) return false;
        __try { operation(context); }
        __finally { LeaveCriticalSection(cache); }
    }
    __finally { LeaveCriticalSection(archive); }
    return true;
}
}
