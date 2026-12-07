#pragma once

#include "LaunchSettings.h"

#include <shlobj.h>
#include <cwctype>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <system_error>
#include <vector>

namespace MetroVR {

inline constexpr wchar_t devLauncherTitle[] = L"Metro 2033 Redux VR Dev - Save Picker";
inline constexpr wchar_t checkpointName[] = L"2033_auto_save";

inline std::filesystem::path KnownFolder(REFKNOWNFOLDERID id)
{
    PWSTR value = nullptr;
    if (FAILED(SHGetKnownFolderPath(id, KF_FLAG_DONT_VERIFY, nullptr, &value)))
        return {};
    std::filesystem::path folder(value);
    CoTaskMemFree(value);
    return folder;
}

struct DevCheckpoint {
    std::filesystem::path path;
    std::wstring name;
    std::wstring label;
    std::filesystem::file_time_type written;
};

class DevSavePicker {
public:
    static constexpr int maxNameLength = 100;
    enum class EditResult { Saved, InvalidName, DuplicateName, CheckpointChanged, StorageError };

    explicit DevSavePicker(const std::filesystem::path& directory)
    {
        const auto config = directory / L"metrovr-dev.ini";
        const auto setting = [&](const wchar_t* name) -> std::filesystem::path {
            wchar_t value[32768];
            const DWORD count = GetPrivateProfileStringW(L"DevSavePicker", name, L"", value,
                static_cast<DWORD>(std::size(value)), config.c_str());
            return count < std::size(value) - 1 ? std::filesystem::path(value) : std::filesystem::path{};
        };
        game = setting(L"GameDirectory");
        work = setting(L"TestProfiles");
        python = setting(L"Python");
        frida = setting(L"FridaDirectory");
        worker = setting(L"Worker");
        const auto documents = KnownFolder(FOLDERID_Documents);
        const auto local = KnownFolder(FOLDERID_LocalAppData);
        if (!documents.empty())
            saves = documents / L"4A Games" / L"Metro 2033";
        if (!local.empty())
            settings = local / L"4A Games" / L"Metro 2033";
        backups = setting(L"BackupDirectory");
        projectBackups = setting(L"ProjectBackupDirectory");

        std::error_code error;
        if (work.is_absolute()) {
            const auto workspace = std::filesystem::weakly_canonical(work, error);
            if (!error && _wcsicmp(workspace.root_name().c_str(), L"D:") == 0)
                preferences = workspace / L"named-saves.txt";
        }
        Reload();
    }

    void Reload()
    {
        entries.clear();
        Preferences edits;
        ReadPreferences(edits);
        if (!saves.empty()) {
            ReadNamed(saves);
            Visit(saves, [&](const auto& entry) {
                if (Directory(entry.path()))
                    ReadNamed(entry.path());
            });
        }
        const auto readBackups = [&](const std::filesystem::path& backups) {
            if (!backups.is_absolute())
                return;
            ReadNamed(backups);
            Visit(backups, [&](const auto& entry) {
                if (Directory(entry.path()))
                    Add(entry.path() / checkpointName, entry.path().filename().wstring());
            });
        };
        readBackups(backups);
        readBackups(projectBackups);
        entries.erase(std::remove_if(entries.begin(), entries.end(), [&](DevCheckpoint& entry) {
            const auto found = edits.find(PreferenceKey(entry));
            if (found == edits.end())
                return false;
            if (found->second.empty())
                return true;
            entry.name = found->second;
            return false;
        }), entries.end());
        std::stable_sort(entries.begin(), entries.end(), [](const auto& left, const auto& right) {
            return left.written > right.written;
        });
        for (auto& save : entries) {
            if (std::count_if(entries.begin(), entries.end(),
                    [&](const auto& other) { return SameName(save.name, other.name); }) > 1)
                save.label = save.name + L" (" + (save.path.filename() == checkpointName
                    ? save.path.parent_path().filename().wstring() : save.path.filename().wstring().substr(8)) + L")";
            else
                save.label = save.name;
        }
    }

    bool CanEdit() const { return !preferences.empty(); }

    EditResult Edit(std::size_t index, std::optional<std::wstring> name)
    {
        if (index >= entries.size())
            return EditResult::CheckpointChanged;
        if (name) {
            const auto first = std::find_if_not(name->begin(), name->end(), [](wchar_t c) { return iswspace(c); });
            const auto last = std::find_if_not(name->rbegin(), name->rend(), [](wchar_t c) { return iswspace(c); }).base();
            if (first >= last || last - first > maxNameLength ||
                    std::any_of(first, last, [](wchar_t c) { return iswcntrl(c); }))
                return EditResult::InvalidName;
            *name = std::wstring(first, last);
            if (SameName(*name, L"Current Continue") ||
                    (!SameName(*name, entries[index].name) &&
                        std::any_of(entries.begin(), entries.end(), [&](const auto& entry) {
                            return SameName(*name, entry.name) || SameName(*name, entry.label);
                        })))
                return EditResult::DuplicateName;
        }
        const auto& entry = entries[index];
        std::error_code error;
        if (!IsCheckpoint(entry.path) || std::filesystem::last_write_time(entry.path, error) != entry.written || error)
            return EditResult::CheckpointChanged;

        Preferences edits;
        if (!CanEdit() || !ReadPreferences(edits))
            return EditResult::StorageError;
        std::ostringstream contents;
        try {
            edits[PreferenceKey(entry)] = name.value_or(L"");
            for (const auto& [key, value] : edits)
                contents << std::quoted(key) << ' ' << std::quoted(std::filesystem::path(value).u8string()) << '\n';
        } catch (const std::filesystem::filesystem_error&) {
            return EditResult::InvalidName;
        }
        std::filesystem::create_directories(preferences.parent_path(), error);
        const StagedLaunchFile target(preferences);
        if (error || !target.Stage(contents.str()) || !target.Commit())
            return EditResult::StorageError;
        Reload();
        return EditResult::Saved;
    }

    bool Configured() const
    {
        return work.is_absolute() && python.is_absolute() && worker.is_absolute() &&
            frida.is_absolute() && !saves.empty() && !settings.empty();
    }

    bool Start(const DevCheckpoint& checkpoint, const std::filesystem::path& gameDirectory, bool gog) const
    {
        // The worker starts the game only after its private profile and both
        // storage guards are ready. Keep the normal Steam/GOG path for row 0.
        std::wstring command;
        for (const auto& argument : {python, std::filesystem::path(L"-B"), worker, gameDirectory, checkpoint.path,
                saves, settings, work, frida, std::filesystem::path(gog ? L"gog" : L"steam")}) {
            const auto& value = argument.native();
            const auto last = value.find_last_not_of(L'\\');
            const auto trailingSlashes = last == std::wstring::npos ? value.size() : value.size() - last - 1;
            command += L"\"" + value + std::wstring(trailingSlashes, L'\\') + L"\" ";
        }
        STARTUPINFOW startup{sizeof(startup)};
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(python.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                nullptr, worker.parent_path().c_str(), &startup, &process))
            return false;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return true;
    }

    std::filesystem::path game;
    std::vector<DevCheckpoint> entries;

private:
    using Preferences = std::map<std::string, std::wstring>;
    std::filesystem::path saves, settings, work, python, frida, worker, backups, projectBackups, preferences;

    static bool SameName(const std::wstring& lhs, const std::wstring& rhs)
    {
        return CompareStringOrdinal(lhs.c_str(), -1, rhs.c_str(), -1, TRUE) == CSTR_EQUAL;
    }

    static std::string PreferenceKey(const DevCheckpoint& save)
    {
        // A new capture at the same bookmark path should be visible again.
        return std::to_string(save.written.time_since_epoch().count()) + ' ' + save.path.lexically_normal().u8string();
    }

    bool ReadPreferences(Preferences& edits) const
    {
        if (preferences.empty())
            return false;
        const DWORD attributes = GetFileAttributesW(preferences.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES &&
                (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
            return false;
        std::string text;
        bool exists = false;
        if (!ReadLaunchFile(preferences, text, exists))
            return false;
        std::istringstream input(text);
        Preferences parsed;
        for (std::string line; std::getline(input, line);) {
            std::istringstream row(line);
            std::string key, value;
            if (!(row >> std::quoted(key) >> std::quoted(value)) || (row >> std::ws).peek() != EOF)
                return false;
            try {
                parsed.insert_or_assign(std::move(key), std::filesystem::u8path(value).wstring());
            } catch (const std::filesystem::filesystem_error&) {
                return false;
            }
        }
        edits.swap(parsed);
        return true;
    }

    template<class Visitor>
    static void Visit(const std::filesystem::path& folder, Visitor visit)
    {
        std::error_code error;
        for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
            visit(*it);
    }

    static bool Directory(const std::filesystem::path& folder)
    {
        const DWORD attrs = GetFileAttributesW(folder.c_str());
        return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) &&
            !(attrs & FILE_ATTRIBUTE_REPARSE_POINT);
    }

    static bool IsCheckpoint(const std::filesystem::path& file)
    {
        const DWORD attrs = GetFileAttributesW(file.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
            return false;
        char magic[4]{};
        std::ifstream stream(file, std::ios::binary);
        return stream.read(magic, sizeof(magic)) && std::string_view(magic, sizeof(magic)) == "DEZP";
    }

    void Add(const std::filesystem::path& file, std::wstring name)
    {
        if (!IsCheckpoint(file) || std::any_of(entries.begin(), entries.end(), [&](const auto& entry) {
                return SameName(entry.path.lexically_normal().native(), file.lexically_normal().native());
            }))
            return;
        std::error_code error;
        const auto written = std::filesystem::last_write_time(file, error);
        if (!error)
            entries.push_back({file, std::move(name), {}, written});
    }

    void ReadNamed(const std::filesystem::path& folder)
    {
        Visit(folder, [&](const auto& entry) {
            const auto name = entry.path().filename().wstring();
            if (name.compare(0, 8, L"2033_vr_") != 0)
                return;
            auto label = name.substr(8);
            if (label.empty())
                return;
            if (label.size() > 23) {
                const auto stamp = label.substr(label.size() - 23);
                if (stamp[0] == L'_' && stamp[9] == L'_' && stamp[16] == L'_' &&
                    std::count_if(stamp.begin(), stamp.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; }) == 20)
                    label.resize(label.size() - 23);
            }
            std::replace(label.begin(), label.end(), L'_', L' ');
            label.front() = static_cast<wchar_t>(towupper(label.front()));
            Add(entry.path(), std::move(label));
        });
    }
};

}
