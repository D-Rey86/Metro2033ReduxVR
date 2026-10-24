#pragma once

// Next-Gen experiments are opt-in at build time. The accepted legacy build
// does not hash modules or add a branch to its render callbacks.
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
#include <Windows.h>
#include <wincrypt.h>
#include <cstring>
#pragma comment(lib, "advapi32.lib")
#endif

namespace NativeGameBuild {

inline bool ExperimentalNextGen()
{
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    static const bool supported = []() {
        const auto module = reinterpret_cast<const unsigned char *>(GetModuleHandleW(nullptr));
        if (!module) return false;
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(module);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 4096)
            return false;
        const auto pe = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(module + dos->e_lfanew);
        if (pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64
            || pe->FileHeader.TimeDateStamp != 0x6ADB4A67 || pe->OptionalHeader.SizeOfImage != 0x15A9000)
            return false;
        wchar_t path[32768] = {};
        const DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
        if (!length || length >= ARRAYSIZE(path)) return false;
        HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        HCRYPTPROV provider = 0;
        HCRYPTHASH hash = 0;
        bool valid = CryptAcquireContextW(&provider, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)
            && CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash);
        unsigned char bytes[65536];
        DWORD read = 0;
        while (valid) {
            if (!ReadFile(file, bytes, sizeof(bytes), &read, nullptr)) { valid = false; break; }
            if (!read) break;
            if (!CryptHashData(hash, bytes, read, 0)) valid = false;
        }
        unsigned char digest[32] = {};
        DWORD size = sizeof(digest);
        if (valid) valid = CryptGetHashParam(hash, HP_HASHVAL, digest, &size, 0) && size == sizeof(digest);
        if (hash) CryptDestroyHash(hash);
        if (provider) CryptReleaseContext(provider, 0);
        CloseHandle(file);
        static const unsigned char expected[32] = {
            0x7C,0x35,0x09,0x5F,0x27,0xBE,0xAB,0x83,0xB3,0x19,0x14,0x02,0x9E,0xCA,0x0D,0xA0,
            0x79,0x91,0xBB,0xA8,0x63,0x0E,0xC1,0x2B,0xA9,0x7E,0xEC,0x43,0xFF,0xC6,0x0C,0x38
        };
        return valid && std::memcmp(digest, expected, sizeof(expected)) == 0;
    }();
    return supported;
#else
    return false;
#endif
}

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
// Deliberately scoped to the camera port. Equipment/weapon callers of the
// legacy resolver must remain inert until their own ABI/field audit is done.
inline bool ReadExperimentalCameraPlayer(const unsigned char *base, void **out)
{
    __try {
        const auto root = *reinterpret_cast<const unsigned char *const *>(base + 0xFBD820);
        const auto holder = root ? *reinterpret_cast<const unsigned char *const *>(root + 0x38) : nullptr;
        void *reference = holder ? *reinterpret_cast<void *const *>(holder + 0xA0) : nullptr;
        if (!reference) return false;
        typedef void *(__fastcall *Resolve)(void **);
        void *player = reinterpret_cast<Resolve>(const_cast<unsigned char *>(base + 0x4D7B0))(&reference);
        if (out) *out = player;
        return player != nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

inline bool ResolveExperimentalCameraPlayer(void **out)
{
    if (out) *out = nullptr;
    if (!ExperimentalNextGen()) return false;
    const auto base = reinterpret_cast<const unsigned char *>(GetModuleHandleW(nullptr));
    static const bool verified = [base]() {
        static const unsigned char leaf[] = {0x48,0x8B,0x01,0x48,0x85,0xC0};
        return std::memcmp(base + 0x4D7B0, leaf, sizeof(leaf)) == 0;
    }();
    return verified && ReadExperimentalCameraPlayer(base, out);
}

// STATIC: +208A50 follows manager->state and calls +285EB0; that writer
// owns state+138/+139. LIVE: front-end 1, startup/gameplay 0, slot+128.
inline bool ReadExperimentalMenuMode(const unsigned char *module, int *mode, int *previous)
{
    __try {
        const auto manager = *reinterpret_cast<const unsigned char *const *>(module + 0xFBD7A8);
        const auto table = manager ? *reinterpret_cast<const unsigned char *const *const *>(manager) : nullptr;
        if (!table || table[0x128 / sizeof(void *)] != module + 0x208A50) return false;
        const auto state = *reinterpret_cast<const unsigned char *const *>(manager + 8);
        if (!state) return false;
        const unsigned current = state[0x138], prior = state[0x139];
        if (current > 3 || prior > 3) return false;
        if (mode) *mode = current;
        if (previous) *previous = prior;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
#endif

}
