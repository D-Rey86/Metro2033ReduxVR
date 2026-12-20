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
        assert(controls.runInBackground);
        assert(controls.disableDepthOfField);
        assert(MetroVR::ReadLaunchOptions(L".", "trolley_body_turn=0\n").runInBackground);
        assert(MetroVR::ReadLaunchOptions(L".", "trolley_body_turn=0\n").disableDepthOfField);
        controls.runInBackground = left;
        controls.disableDepthOfField = !left;
        controls.skipIntro = left;
        auto menu = MetroVR::UpdateMenuFile("trolley_body_turn=0\n", controls, false);
        assert(menu.find("trolley_body_turn=0") != std::string::npos);
        assert(MetroVR::ReadLaunchOptions(L".", menu).skipIntro == left);
        assert(MetroVR::ReadLaunchOptions(L".", menu).runInBackground == left);
        assert(MetroVR::ReadLaunchOptions(L".", menu).disableDepthOfField != left);
        controls.runInBackground = !left;
        controls.disableDepthOfField = left;
        controls.skipIntro = !left;
        menu = MetroVR::UpdateMenuFile(menu, controls, false);
        assert(MetroVR::ReadLaunchOptions(L".", menu).skipIntro != left);
        assert(MetroVR::ReadLaunchOptions(L".", menu).runInBackground != left);
        assert(MetroVR::ReadLaunchOptions(L".", menu).disableDepthOfField == left);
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

    using Status = LegacyLaunchStatus;
    const auto payload = root + L"\\Payload";
    const auto installer = root + L"\\Install.cmd";
    assert(CreateDirectoryW(payload.c_str(), nullptr));
    assert(!MetroVR::InExtractedPayload(payload));
    std::ofstream(installer.c_str()) << "test";
    assert(MetroVR::InExtractedPayload(payload));
    assert(MetroVR::CheckLegacyInstall(payload).status == Status::MissingGame);
    std::ofstream((payload + L"\\metro.exe").c_str()) << "invalid";
    assert(!MetroVR::InExtractedPayload(payload));
    assert(MetroVR::CheckLegacyInstall(payload).status == Status::UnsupportedExecutable);
    assert(DeleteFileW((payload + L"\\metro.exe").c_str()));
    assert(DeleteFileW(installer.c_str()));
    assert(RemoveDirectoryW(payload.c_str()));

    // Minimal on-disk PE fixture with the actual command and name in separate sections.
    IMAGE_DOS_HEADER dos{};
    dos.e_magic = IMAGE_DOS_SIGNATURE;
    dos.e_lfanew = sizeof dos;
    IMAGE_NT_HEADERS64 nt{};
    nt.Signature = IMAGE_NT_SIGNATURE;
    nt.FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64;
    nt.FileHeader.SizeOfOptionalHeader = sizeof nt.OptionalHeader;
    nt.FileHeader.NumberOfSections = 2;
    nt.OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt.OptionalHeader.ImageBase = 0x140000000ull;
    IMAGE_SECTION_HEADER sections[2]{};
    sections[0].VirtualAddress = 0xcf4000;
    sections[1].VirtualAddress = 0xbd0000;
    sections[0].PointerToRawData = 512;
    sections[1].PointerToRawData = 1024;
    sections[0].SizeOfRawData = sections[1].SizeOfRawData = 512;
    const auto exe = installation + L"\\metro.exe";
    const auto index = installation + L"\\content.vfx";
    const auto marker = installation + L"\\goggame-1436434037.info";
    auto write = [&](const char* name) {
        std::ofstream f(exe.c_str(), std::ios::binary);
        ULONGLONG command[] = {nt.OptionalHeader.ImageBase + 0xc0b470, nt.OptionalHeader.ImageBase + 0xbd0000};
        f.write(reinterpret_cast<const char*>(&dos), sizeof dos);
        f.write(reinterpret_cast<const char*>(&nt), sizeof nt);
        f.write(reinterpret_cast<const char*>(sections), sizeof sections);
        f.seekp(512 + 0x188);
        f.write(reinterpret_cast<const char*>(command), sizeof command);
        f.seekp(1024);
        f.write(name, 16);
        assert(f);
    };
    auto check = [&] { return MetroVR::CheckLegacyInstall(installation); };
    assert(check().status == Status::MissingGame);
    write("r_quality_level");
    assert(check().status == Status::MissingContent);
    std::ofstream(index.c_str()) << "test";
    assert(check().store == LegacyStore::Steam && check().status == Status::Ready);
    for (auto metadata : {"", "malformed", "\"AppState\" { \"appid\" \"other\" }",
                          "\"AppState\" { \"UserConfig\" { \"BetaKey\" \"public\" } }"}) {
        std::ofstream(manifest.c_str()) << metadata;
        assert(check().status == Status::Ready);
    }
    std::ofstream(marker.c_str()) << "{}";
    assert(check().store == LegacyStore::Gog && check().status == Status::Ready);
    nt.FileHeader.TimeDateStamp++;
    write("r_quality_level");
    assert(check().status == Status::Ready);
    write("x_quality_level");
    assert(check().status == Status::UnsupportedExecutable);
    nt.FileHeader.Machine = IMAGE_FILE_MACHINE_I386;
    write("r_quality_level");
    assert(check().status == Status::UnsupportedExecutable);
    auto locked = CreateFileW(exe.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(locked != INVALID_HANDLE_VALUE);
    assert(check().status == Status::UnreadableGame);
    CloseHandle(locked);
    for (const auto* f : {&exe, &marker, &index, &manifest}) assert(DeleteFileW(f->c_str()));
    for (const auto* directory : { &installation, &common, &apps, &root })
        assert(RemoveDirectoryW(directory->c_str()));
    std::puts("Legacy file, folder, metadata and graphics layout checks passed.");
}
