#include "VRLauncher/LegacyLaunch.h"
#include "VRLauncher/LaunchSettings.h"

#include <cassert>
#include <cstdio>

using MetroVR::LegacyLaunchStatus;
using MetroVR::LegacyStore;

int main()
{
    for (bool left : {false, true}) {
        MetroVR::LaunchOptions controls;
        controls.leftDominant = left;
        assert(controls.MoveWithLeftStick());
        assert(!controls.skipIntro);
        controls.skipIntro = left;
        auto menu = MetroVR::UpdateMenuFile("trolley_body_turn=0\n", controls, false);
        assert(menu.find("trolley_body_turn=0") != std::string::npos);
        assert(MetroVR::ReadLaunchOptions(L".", menu).skipIntro == left);
        controls.skipIntro = !left;
        menu = MetroVR::UpdateMenuFile(menu, controls, false);
        assert(MetroVR::ReadLaunchOptions(L".", menu).skipIntro != left);
        controls.swapSticks = true;
        assert(!controls.MoveWithLeftStick());
    }

    wchar_t executable[MAX_PATH]{};
    assert(GetModuleFileNameW(nullptr, executable, MAX_PATH));
    const auto root = MetroVR::ParentPath(executable) + L"\\legacy-launch-" + std::to_wstring(GetCurrentProcessId());
    const auto apps = root + L"\\steamapps";
    const auto common = apps + L"\\common";
    const auto installation = common + L"\\Metro 2033 Redux";
    const auto manifest = apps + L"\\appmanifest_286690.acf";
    for (const auto* directory : { &root, &apps, &common, &installation })
        assert(CreateDirectoryW(directory->c_str(), nullptr));

    const auto check = [&] { return MetroVR::CheckLegacySteamInstall(installation); };
    const auto write = [&](const char* appId, const char* installDir, const char* selected,
                           const char* mounted, const char* target) {
        std::ofstream file(manifest.c_str(), std::ios::binary | std::ios::trunc);
        assert(file);
        file << "\"AppState\" { \"appid\" \"" << appId << "\" \"installdir\" \"" << installDir
             << "\" \"buildid\" \"3790582\" \"TargetBuildID\" \"" << target
             << "\" \"InstalledDepots\" { \"BetaKey\" \"metro_2033_redux_legacy\" }"
             << "\"UserConfig\" { \"BetaKey\" \"" << selected
             << "\" } \"MountedConfig\" { \"BetaKey\" \"" << mounted << "\" } }";
        assert(file);
    };
    constexpr auto legacy = MetroVR::legacyBranch;
    assert(check() == LegacyLaunchStatus::SteamInstallMissing);
    assert(MetroVR::CheckLegacyInstall(root).store == LegacyStore::Steam);
    const auto gogMarker = root + L"\\goggame-1436434037.info";
    const auto gogExecutable = root + L"\\metro.exe";
    {
        std::ofstream marker(gogMarker.c_str());
        std::ofstream exe(gogExecutable.c_str());
        assert(marker && exe);
        marker << "{\"gameId\":\"1436434037\"}";
        exe << "Unrecognized build";
    }
    const auto gog = MetroVR::CheckLegacyInstall(root);
    assert(gog.store == LegacyStore::Gog && gog.status == LegacyLaunchStatus::UnsupportedExecutable);
    assert(DeleteFileW(gogExecutable.c_str()));
    assert(DeleteFileW(gogMarker.c_str()));
    write("286690", "Other Directory", legacy, legacy, "3790582");
    assert(check() == LegacyLaunchStatus::SteamInstallMissing);
    write("287390", "Metro 2033 Redux", legacy, legacy, "3790582");
    assert(check() == LegacyLaunchStatus::SteamInstallMissing);
    write("286690", "Metro 2033 Redux", "", legacy, "3790582");
    assert(check() == LegacyLaunchStatus::SelectLegacy);
    write("286690", "Metro 2033 Redux", "public", legacy, "26159616");
    assert(check() == LegacyLaunchStatus::SelectLegacy);
    write("286690", "Metro 2033 Redux", legacy, "public", "3790582");
    assert(check() == LegacyLaunchStatus::AwaitLegacy);
    write("286690", "Metro 2033 Redux", legacy, legacy, "26159616");
    assert(check() == LegacyLaunchStatus::AwaitLegacy);
    write("286690", "Metro 2033 Redux", legacy, legacy, "3790582");
    assert(check() == LegacyLaunchStatus::UnsupportedExecutable);
    {
        std::ofstream file(manifest.c_str(), std::ios::binary | std::ios::trunc);
        file << "\"AppState\" { ";
    }
    assert(check() == LegacyLaunchStatus::SteamInstallMissing);

    assert(DeleteFileW(manifest.c_str()));
    for (const auto* directory : { &installation, &common, &apps, &root })
        assert(RemoveDirectoryW(directory->c_str()));
    std::puts("Legacy launch preflight rejects missing, wrong, pending and malformed installations.");
}
