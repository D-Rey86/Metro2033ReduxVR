#include "PracticeProfile.h"

#include <windows.h>
#include <shlobj.h>
#include <winternl.h>
#include <intrin.h>
#include <NktHookLib.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace {

constexpr NTSTATUS accessDenied = static_cast<NTSTATUS>(0xc0000022);
constexpr wchar_t metroProfile[] = L"\\4A Games\\Metro 2033";
std::wstring privateDocuments, privateLocal, campaignDocuments, campaignLocal;
std::wstring stockIndex, stockDirectory, practiceIndex;
std::wstring returnFile;
volatile LONG indexRedirected = 0;
volatile LONG chapterProtected = 0;
uintptr_t gameBegin = 0;
uintptr_t gameEnd = 0;
CNktHookLib hooks;
bool ready = false;

using FolderPath = decltype(&SHGetSpecialFolderPathW);
using CreateFileNative = decltype(&NtCreateFile);
using OpenFileNative = decltype(&NtOpenFile);
using SetFileInformationNative = NTSTATUS(NTAPI*)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, FILE_INFORMATION_CLASS);
using DeleteFileNative = NTSTATUS (NTAPI*)(POBJECT_ATTRIBUTES);
using QueryAttributesNative = NTSTATUS (NTAPI*)(POBJECT_ATTRIBUTES, PVOID);
FolderPath originalFolderPath = nullptr;
CreateFileNative originalCreateFile = nullptr;
OpenFileNative originalOpenFile = nullptr;
SetFileInformationNative originalSetFileInformation = nullptr;
DeleteFileNative originalDeleteFile = nullptr;
QueryAttributesNative originalQueryAttributes = nullptr;
QueryAttributesNative originalQueryFullAttributes = nullptr;
decltype(&CreateFileW) chapterCreateFile = nullptr;
decltype(&WriteFile) chapterWriteFile = nullptr;
decltype(&DeleteFileW) chapterDeleteFile = nullptr;

bool Under(std::wstring_view path, std::wstring_view root)
{
    return path.size() >= root.size() &&
        (path.size() == root.size() || path[root.size()] == L'\\') &&
        CompareStringOrdinal(path.data(), static_cast<int>(root.size()),
            root.data(), static_cast<int>(root.size()), TRUE) == CSTR_EQUAL;
}

bool IsPrivateDirectory(const std::wstring& path)
{
    const auto attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES &&
        (attr & FILE_ATTRIBUTE_DIRECTORY) && !(attr & FILE_ATTRIBUTE_REPARSE_POINT);
}

std::wstring_view StripNamespace(std::wstring_view path)
{
    if (path.substr(0, 4) == L"\\??\\" || path.substr(0, 4) == L"\\\\?\\")
        return path.substr(4);
    if (path.substr(0, 12) == L"\\DosDevices\\")
        return path.substr(12);
    return path;
}

bool IsCampaignPath(std::wstring_view path, HANDLE parent)
{
    path = StripNamespace(path);
    if (!parent || (!path.empty() && path.front() == L'\\') ||
            (path.size() > 1 && path[1] == L':'))
        return Under(path, campaignDocuments) || Under(path, campaignLocal);

    wchar_t base[MAX_PATH];
    const DWORD count = GetFinalPathNameByHandleW(parent, base, MAX_PATH, FILE_NAME_NORMALIZED);
    if (!count || count >= MAX_PATH)
        return true;
    auto parentPath = StripNamespace(std::wstring_view(base, count));
    std::wstring combined(parentPath);
    combined.push_back(L'\\');
    combined.append(path);
    wchar_t canonical[MAX_PATH];
    const DWORD length = GetFullPathNameW(combined.c_str(), MAX_PATH, canonical, nullptr);
    if (!length || length >= MAX_PATH)
        return true;
    return Under(std::wstring_view(canonical, length), campaignDocuments) ||
        Under(std::wstring_view(canonical, length), campaignLocal);
}

bool IsCampaignFile(const OBJECT_ATTRIBUTES* object)
{
    if (!object || !object->ObjectName || !object->ObjectName->Buffer)
        return false;
    return IsCampaignPath(std::wstring_view(object->ObjectName->Buffer,
        object->ObjectName->Length / sizeof(wchar_t)), object->RootDirectory);
}

bool ChapterProtected()
{
    return InterlockedCompareExchange(&chapterProtected, 0, 0) != 0;
}

bool WritesFile(ACCESS_MASK access)
{
    constexpr ACCESS_MASK write = GENERIC_WRITE | GENERIC_ALL | MAXIMUM_ALLOWED |
        FILE_WRITE_DATA | FILE_APPEND_DATA | FILE_WRITE_EA | FILE_WRITE_ATTRIBUTES |
        DELETE | WRITE_DAC | WRITE_OWNER | FILE_DELETE_CHILD;
    return (access & write) != 0;
}

POBJECT_ATTRIBUTES PracticeArchiveIndex(POBJECT_ATTRIBUTES object, OBJECT_ATTRIBUTES& redirect,
    UNICODE_STRING& filename)
{
    if (practiceIndex.empty() || !object || !object->ObjectName || !object->ObjectName->Buffer)
        return object;
    const auto path = StripNamespace(std::wstring_view(object->ObjectName->Buffer,
        object->ObjectName->Length / sizeof(wchar_t)));
    bool matches = path.size() == stockIndex.size() && Under(path, stockIndex);
    if (!matches && object->RootDirectory && path.size() == 11 && Under(path, L"content.vfx")) {
        wchar_t parent[MAX_PATH];
        const DWORD count = GetFinalPathNameByHandleW(object->RootDirectory, parent, MAX_PATH, FILE_NAME_NORMALIZED);
        if (count && count < MAX_PATH) {
            const auto folder = StripNamespace(std::wstring_view(parent, count));
            matches = folder.size() == stockDirectory.size() && Under(folder, stockDirectory);
        }
    }
    if (!matches)
        return object;
    const auto size = static_cast<USHORT>(practiceIndex.size() * sizeof(wchar_t));
    filename = {size, size, practiceIndex.data()};
    redirect = *object;
    redirect.ObjectName = &filename;
    redirect.RootDirectory = nullptr;
    InterlockedExchange(&indexRedirected, 1);
    return &redirect;
}

NTSTATUS NTAPI GuardedQueryAttributes(POBJECT_ATTRIBUTES object, PVOID result)
{
    OBJECT_ATTRIBUTES redirect{};
    UNICODE_STRING filename{};
    return originalQueryAttributes(PracticeArchiveIndex(object, redirect, filename), result);
}

NTSTATUS NTAPI GuardedQueryFullAttributes(POBJECT_ATTRIBUTES object, PVOID result)
{
    OBJECT_ATTRIBUTES redirect{};
    UNICODE_STRING filename{};
    return originalQueryFullAttributes(PracticeArchiveIndex(object, redirect, filename), result);
}

NTSTATUS NTAPI GuardedCreateFile(PHANDLE file, ACCESS_MASK access, POBJECT_ATTRIBUTES object,
    PIO_STATUS_BLOCK status, PLARGE_INTEGER allocation, ULONG attributes, ULONG share,
    ULONG disposition, ULONG options, PVOID eaBuffer, ULONG eaLength)
{
    if (ready && IsCampaignFile(object))
        return accessDenied;
    OBJECT_ATTRIBUTES redirect{};
    UNICODE_STRING filename{};
    return originalCreateFile(file, access, PracticeArchiveIndex(object, redirect, filename), status, allocation, attributes, share,
        disposition, options, eaBuffer, eaLength);
}

NTSTATUS NTAPI GuardedOpenFile(PHANDLE file, ACCESS_MASK access, POBJECT_ATTRIBUTES object,
    PIO_STATUS_BLOCK status, ULONG sharing, ULONG options)
{
    if (ready && IsCampaignFile(object))
        return accessDenied;
    OBJECT_ATTRIBUTES redirect{};
    UNICODE_STRING filename{};
    return originalOpenFile(file, access, PracticeArchiveIndex(object, redirect, filename), status, sharing, options);
}

NTSTATUS NTAPI GuardedDeleteFile(POBJECT_ATTRIBUTES object)
{
    return ready && IsCampaignFile(object) ? accessDenied : originalDeleteFile(object);
}

struct FileDestination {
    ULONG flags;
    HANDLE directory;
    ULONG length;
    wchar_t name[1];
};

NTSTATUS NTAPI GuardedSetFileInformation(HANDLE file, PIO_STATUS_BLOCK status, PVOID information,
    ULONG size, FILE_INFORMATION_CLASS kind)
{
    // Rename and hard-link requests can target a path without opening it.
    const bool destinationChange = kind == 10 || kind == 11 || kind == 65 || kind == 72;
    if (ready && destinationChange) {
        constexpr auto nameOffset = offsetof(FileDestination, name);
        if (!information || size < nameOffset)
            return accessDenied;
        const auto& destination = *static_cast<const FileDestination*>(information);
        if (destination.length > size - nameOffset || destination.length % sizeof(wchar_t) ||
            IsCampaignPath(std::wstring_view(destination.name,
                destination.length / sizeof(wchar_t)), destination.directory))
            return accessDenied;
    }
    return originalSetFileInformation(file, status, information, size, kind);
}

BOOL WINAPI PrivateFolderPath(HWND window, LPWSTR output, int folder, BOOL create)
{
    const int id = folder & 0xff;
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    if (caller < gameBegin || caller >= gameEnd || (id != CSIDL_PERSONAL && id != CSIDL_LOCAL_APPDATA))
        return originalFolderPath(window, output, folder, create);
    const auto& path = id == CSIDL_PERSONAL ? privateDocuments : privateLocal;
    return wcscpy_s(output, MAX_PATH, path.c_str()) == 0;
}

// Shipping Legacy calls the old Remote Storage getter. An empty storage view
// supports native reads and enumeration without forwarding anything to Steam.
UINT_PTR EmptyStorageResult() { return 0; }
const char* EmptyStorageFilename(void*, int, int* size)
{
    if (size)
        *size = 0;
    return "";
}
UINT64 EmptyStorageOpen() { return UINT64_MAX; }

struct OfflineStorage {
    void** vtable;
};

std::array<void*, 52> offlineTable;
OfflineStorage offlineStorage{offlineTable.data()};
void* OfflineRemoteStorage() { return &offlineStorage; }

template<class Function, class Replacement>
bool Hook(HMODULE module, const char* name, Function& trampoline, Replacement replacement)
{
    if (!module)
        return false;
    auto address = GetProcAddress(module, name);
    SIZE_T hookId = 0;
    void* original = nullptr;
    if (!address || hooks.Hook(&hookId, &original, reinterpret_cast<void*>(address),
            reinterpret_cast<void*>(replacement)) != ERROR_SUCCESS || !original)
        return false;
    trampoline = reinterpret_cast<Function>(original);
    return true;
}

bool IsChapterCampaignPath(LPCWSTR path)
{
    if (!path)
        return false;
    wchar_t full[MAX_PATH];
    const DWORD length = GetFullPathNameW(path, MAX_PATH, full, nullptr);
    return length && length < MAX_PATH &&
        IsCampaignPath(std::wstring_view(full, length), nullptr);
}

HANDLE WINAPI GuardChapterCreateFile(LPCWSTR path, DWORD access, DWORD share,
    LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    if (ChapterProtected() && (WritesFile(access) || disposition != OPEN_EXISTING ||
            (flags & FILE_FLAG_DELETE_ON_CLOSE)) && IsChapterCampaignPath(path)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    return chapterCreateFile(path, access, share, security, disposition, flags, templateFile);
}

BOOL WINAPI GuardChapterWriteFile(HANDLE file, LPCVOID buffer, DWORD size, LPDWORD written, LPOVERLAPPED overlap)
{
    if (ChapterProtected() && GetFileType(file) == FILE_TYPE_DISK) {
        wchar_t full[MAX_PATH];
        const DWORD length = GetFinalPathNameByHandleW(file, full, MAX_PATH, FILE_NAME_NORMALIZED);
        if (length && length < MAX_PATH && IsCampaignPath(std::wstring_view(full, length), nullptr)) {
            if (written)
                *written = 0;
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    return chapterWriteFile(file, buffer, size, written, overlap);
}

BOOL WINAPI GuardChapterDeleteFile(LPCWSTR path)
{
    if (ChapterProtected() && IsChapterCampaignPath(path)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return chapterDeleteFile(path);
}

template <class Function>
bool GuardChapterImport(BYTE* executable, size_t offset, Function expected, Function replacement, Function& original)
{
    auto* slot = reinterpret_cast<Function*>(executable + offset);
    if (*slot != expected)
        return false;
    DWORD protection;
    if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection))
        return false;
    original = expected;
    InterlockedExchangePointer(reinterpret_cast<PVOID volatile*>(slot), reinterpret_cast<PVOID>(replacement));
    DWORD ignored;
    VirtualProtect(slot, sizeof(*slot), protection, &ignored);
    return true;
}

bool InstallChapterFileProtection()
{
    wchar_t docs[MAX_PATH], local[MAX_PATH];
    if (!SHGetSpecialFolderPathW(nullptr, docs, CSIDL_PERSONAL, FALSE) ||
            !SHGetSpecialFolderPathW(nullptr, local, CSIDL_LOCAL_APPDATA, FALSE))
        return false;
    campaignDocuments = std::wstring(docs) + metroProfile;
    campaignLocal = std::wstring(local) + metroProfile;
    // Scope protection to the supported Metro executable's file imports.
    // The exclusive practice profile uses its own process-wide hooks.
    auto* game = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE)
        return false;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(game + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp != 0x5411a479 ||
            (nt->OptionalHeader.SizeOfImage != 0x1358000 && nt->OptionalHeader.SizeOfImage != 0x13ca000))
        return false;
    return GuardChapterImport(game, 0x9ca160, &CreateFileW, GuardChapterCreateFile, chapterCreateFile) &&
        GuardChapterImport(game, 0x9ca178, &WriteFile, GuardChapterWriteFile, chapterWriteFile) &&
        GuardChapterImport(game, 0x9ca188, &DeleteFileW, GuardChapterDeleteFile, chapterDeleteFile);
}

bool Prepare()
{
    wchar_t profile[MAX_PATH], docs[MAX_PATH], local[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(MetroVR::practiceRootVariable, profile, MAX_PATH);
    if (!length || length >= MAX_PATH || !IsPrivateDirectory(profile) ||
            !SHGetSpecialFolderPathW(nullptr, docs, CSIDL_PERSONAL, FALSE) ||
            !SHGetSpecialFolderPathW(nullptr, local, CSIDL_LOCAL_APPDATA, FALSE))
        return false;
    campaignDocuments = std::wstring(docs) + metroProfile;
    campaignLocal = std::wstring(local) + metroProfile;
    privateDocuments = std::wstring(profile) + L"\\documents";
    privateLocal = std::wstring(profile) + L"\\local";
    returnFile = std::wstring(profile) + L"\\" + MetroVR::practiceReturnFile;
    if (Under(profile, docs) || Under(profile, campaignLocal) ||
            privateDocuments.size() + 100 >= MAX_PATH || privateLocal.size() + 100 >= MAX_PATH ||
            !IsPrivateDirectory(privateDocuments) || !IsPrivateDirectory(privateLocal))
        return false;

    wchar_t executable[MAX_PATH];
    const DWORD exeLength = GetModuleFileNameW(nullptr, executable, MAX_PATH);
    if (!exeLength || exeLength >= MAX_PATH)
        return false;
    auto* basename = wcsrchr(executable, L'\\');
    if (!basename)
        return false;
    *++basename = L'\0';
    const std::wstring directory(executable);
    const auto index = directory + MetroVR::practiceIndexName;
    const auto archive = directory + MetroVR::practiceArchiveName;
    const DWORD indexAttributes = GetFileAttributesW(index.c_str());
    const DWORD archiveAttributes = GetFileAttributesW(archive.c_str());
    if (indexAttributes != INVALID_FILE_ATTRIBUTES) {
        constexpr DWORD invalidAttributes = FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT;
        if ((indexAttributes & invalidAttributes) || (archiveAttributes & invalidAttributes))
            return false;
        stockIndex = directory + L"content.vfx";
        stockDirectory = directory.substr(0, directory.size() - 1);
        practiceIndex = L"\\??\\" + index;
    }

    auto shell = GetModuleHandleW(L"shell32.dll");
    auto ntdll = GetModuleHandleW(L"ntdll.dll");
    auto steam = GetModuleHandleW(L"steam_api64.dll");
    const auto* game = reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0)
        return false;
    const auto* image = reinterpret_cast<const IMAGE_NT_HEADERS64*>(game + dos->e_lfanew);
    if (image->Signature != IMAGE_NT_SIGNATURE)
        return false;
    gameBegin = reinterpret_cast<uintptr_t>(game);
    gameEnd = gameBegin + image->OptionalHeader.SizeOfImage;
    offlineTable.fill(reinterpret_cast<void*>(&EmptyStorageResult));
    offlineTable[6] = reinterpret_cast<void*>(&EmptyStorageOpen);
    offlineTable[16] = reinterpret_cast<void*>(&EmptyStorageFilename);
    decltype(&OfflineRemoteStorage) originalStorage = nullptr;
    return Hook(shell, "SHGetSpecialFolderPathW", originalFolderPath, PrivateFolderPath) &&
        Hook(ntdll, "NtCreateFile", originalCreateFile, GuardedCreateFile) &&
        Hook(ntdll, "NtOpenFile", originalOpenFile, GuardedOpenFile) &&
        Hook(ntdll, "NtSetInformationFile", originalSetFileInformation, GuardedSetFileInformation) &&
        Hook(ntdll, "NtDeleteFile", originalDeleteFile, GuardedDeleteFile) &&
        (practiceIndex.empty() ||
            (Hook(ntdll, "NtQueryAttributesFile", originalQueryAttributes, GuardedQueryAttributes) &&
             Hook(ntdll, "NtQueryFullAttributesFile", originalQueryFullAttributes, GuardedQueryFullAttributes))) &&
        Hook(steam, "SteamRemoteStorage", originalStorage, OfflineRemoteStorage);
}

}

extern "C" __declspec(dllexport) BOOL WINAPI BeginPracticeChapter()
{
    if (ready)
        return FALSE;
    static const bool installed = InstallChapterFileProtection();
    if (!installed)
        return FALSE;
    InterlockedExchange(&chapterProtected, 1);
    return TRUE;
}

extern "C" __declspec(dllexport) void WINAPI EndPracticeChapter()
{
    InterlockedExchange(&chapterProtected, 0);
}

extern "C" __declspec(dllexport) DWORD WINAPI InitializePracticeProfile(void*)
{
    if (!ready) {
        try {
            ready = Prepare();
        } catch (...) {
            ready = false;
        }
    }
    if (!ready)
        TerminateProcess(GetCurrentProcess(), ERROR_ACCESS_DENIED);
    return ready ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
}

extern "C" __declspec(dllexport) BOOL WINAPI IsPracticeProfileReady()
{
    return ready;
}

extern "C" __declspec(dllexport) BOOL WINAPI IsPracticeArchiveActive()
{
    return InterlockedCompareExchange(&indexRedirected, 0, 0) != 0;
}

extern "C" __declspec(dllexport) BOOL WINAPI ReturnFromPracticeRange(BOOL requested)
{
    if (!ready)
        return FALSE;
    if (!requested)
        return DeleteFileW(returnFile.c_str());
    const auto marker = CreateFileW(returnFile.c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (marker == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_EXISTS;
    return CloseHandle(marker);
}
