#pragma once
#include "LauncherResource.h"
#include <windows.h>
#include <objbase.h>
#include <filesystem>
#include <fstream>
#include <string>

// A new workspace per request keeps the installed launcher, release ZIP and
// downloaded scripts separate. Only a verified action can request handoff.
namespace MetroVR {
class Maintenance {
    std::filesystem::path workspace;
    HANDLE worker = nullptr;

    bool Extract(int id, const wchar_t* name) const {
        const auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
        if (!resource) return false;
        const DWORD size = SizeofResource(nullptr, resource);
        const auto data = LockResource(LoadResource(nullptr, resource));
        if (!data || !size) return false;
        std::ofstream file(workspace / name, std::ios::binary);
        file.write(static_cast<const char*>(data), size);
        file.close();
        return file.good();
    }

public:
    std::wstring installed, available;
    bool handingOff = false;
    bool checking = false;
    bool Busy() const { return worker && !checking; }
    bool Running() const { return worker && WaitForSingleObject(worker, 0) == WAIT_TIMEOUT; }
    ~Maintenance() { Finish(); }

    void Finish() {
        // If Play or Close wins the race, the worker cleans its own temporary
        // directory. It cannot start replacement without the approval file.
        bool cleanup = !handingOff && !Running();
        if (worker) CloseHandle(worker);
        worker = nullptr;
        if (cleanup && !workspace.empty()) {
            std::error_code ec;
            std::filesystem::remove_all(workspace, ec);
        }
        workspace.clear();
        checking = false;
    }

    bool Start(const std::filesystem::path& game, const std::wstring& action) {
        if (worker || game.empty()) return false;
        wchar_t temp[MAX_PATH], system[MAX_PATH], id[40]{};
        GUID guid{};
        auto length = GetTempPathW(MAX_PATH, temp);
        if (!length || length >= MAX_PATH || !GetSystemDirectoryW(system, MAX_PATH) ||
            FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid, id, 40)) return false;
        const auto dir = std::filesystem::path(temp) / (L"MetroVR-" + std::wstring(id+1,36));
        if (!CreateDirectoryW(dir.c_str(), nullptr)) return false;
        workspace = dir;
        checking = action == L"Check";
        if (!Extract(IDR_MAINTENANCE, L"ModMaintenance.ps1") ||
            (!checking && (!Extract(IDR_UNINSTALL, L"Uninstall-Metro2033ReduxVR.ps1") ||
                           !Extract(IDR_DISCOVERY, L"StoreDiscovery.ps1")))) {
            Finish();
            return false;
        }
        const auto shell = std::filesystem::path(system) / L"WindowsPowerShell\\v1.0\\powershell.exe";
        std::wstring args = L"\"" + shell.wstring() + L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" +
            (dir / L"ModMaintenance.ps1").wstring() + L"\" -GamePath \"" + game.wstring() +
            L"\" -LauncherPid " + std::to_wstring(GetCurrentProcessId()) + L" -Action " + action;
        if (!checking) args += L" -Expected " + installed;
        if (action == L"Update") args += L" -Target " + available;
        STARTUPINFOW si{sizeof(si)};
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(shell.c_str(), args.data(), nullptr, nullptr, FALSE,
                CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, temp, &si, &process)) {
            Finish();
            return false;
        }
        CloseHandle(process.hThread);
        worker = process.hProcess;
        return true;
    }

    std::wstring Status() const {
        std::ifstream input(workspace / L"status.txt", std::ios::binary);
        wchar_t line[2048]{};
        input.read(reinterpret_cast<char*>(line), sizeof(line)-sizeof(wchar_t));
        return line[0] == 0xfeff ? line+1 : line;
    }

    bool Approve() {
        const auto file = CreateFileW((workspace / L"approved").c_str(), GENERIC_WRITE, 0,
            nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        CloseHandle(file);
        handingOff = true;
        return true;
    }
};
}
