#include "LaunchSettings.h"
#include "LauncherResource.h"
#include "ModMaintenance.h"
#include "LegacyLaunch.h"
#include "LogBundle.h"
#include "LogUpload.h"
#include "OfxrSettings.h"
#include "PracticeProfile.h"
#include "../../ThirdParty/3Dmigoto/DirectX11/DiagnosticsRequest.h"
#ifdef METRO_VR_DEV_SAVE_PICKER
#include "DevSavePicker.h"
#include "DevSavePickerResource.h"
#endif

#include <array>
#include <memory>
#include <shellapi.h>
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")
#include "RunningProcess.h"
#include <string>
#include <thread>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

bool PrepareNativeMenuIndexes(const std::filesystem::path& directory)
{
    constexpr std::array<UCHAR, 32> stockDigest{
        0x5e,0x8e,0x80,0x28,0xeb,0x2e,0x50,0x26,0xf6,0x65,0x93,0x20,0xe3,0x50,0x93,0xbd,
        0x99,0x7a,0x7d,0xe3,0x7c,0x29,0xaf,0xac,0xa7,0xdb,0x20,0x0a,0x86,0xc9,0xa9,0x91
    };
    const auto stock = directory / L"content.vfx";
    std::error_code error;
    bool verifiedStock = false;
    for (const auto* name : {L"optsvr.vfx", L"range.vfx"}) {
        const auto index = directory / name;
        const bool exists = std::filesystem::exists(index, error);
        if (error) return false;
        if (!exists) continue;
        const auto stockTime = std::filesystem::last_write_time(stock, error);
        if (error) return false;
        const auto indexTime = std::filesystem::last_write_time(index, error);
        if (error) return false;
        if (stockTime == indexTime) continue;
        // Explorer cannot set the exact timestamp from the player's stock index.
        // Only repair the mod indexes while the supported stock contents match.
        if (!verifiedStock && !MetroVR::MatchesLegacyFile(stock.wstring(), 3612952, stockDigest))
            return false;
        verifiedStock = true;
        std::filesystem::last_write_time(index, stockTime, error);
        if (error) return false;
        const auto updatedTime = std::filesystem::last_write_time(index, error);
        if (error || updatedTime != stockTime) return false;
    }
    return true;
}

constexpr UINT_PTR startupTimer = 1;
constexpr int designWidth = 692;
constexpr int supportLinksId = 203;
#ifdef METRO_VR_DEV_SAVE_PICKER
constexpr int savePickerId = 200;
constexpr int renameSaveId = 201;
constexpr int deleteSaveId = 202;
#endif
constexpr int optionsExtra = 40;
constexpr int playOffset = 60 + optionsExtra;
constexpr int designHeight = 570 + playOffset;

enum ButtonId {
    steamButton = 100, openXRButton, stereoButton, aerButton,
    lowButton, mediumButton, defaultButton, qualityButton, maxButton,
    rightHandButton, leftHandButton, swapButton, seatedButton, reloadButton, ofxrButton, ofxrSettingsButton,
    visibilityButton, gamepadButton, diagnosticsButton, reportIssuesButton, sendLogsButton, playButton, skipIntroButton, backgroundButton, dofButton,
#ifndef METRO_VR_DEV_SAVE_PICKER
    updateButton, reinstallButton, uninstallButton,
#endif
    pastLastButton
};

constexpr COLORREF background = RGB(22, 24, 24);
constexpr COLORREF panel = RGB(32, 35, 34);
constexpr COLORREF border = RGB(75, 75, 65);
constexpr COLORREF ivory = RGB(244, 237, 219);
constexpr COLORREF muted = RGB(184, 182, 167);
constexpr COLORREF amber = RGB(238, 178, 88);

struct Launcher {
    std::filesystem::path directory;
    MetroVR::LaunchOptions options;
    VRDiagnostics::Mode diagnostics = VRDiagnostics::Mode::Off;
#ifdef METRO_VR_DEV_SAVE_PICKER
    MetroVR::DevSavePicker devSaves{directory};
    HWND savePicker = nullptr;
    HWND renameSave = nullptr;
    HWND deleteSave = nullptr;
#endif
    std::array<HWND, pastLastButton - steamButton> buttons{};
    HWND activeRuntime = nullptr;
    HWND stickRoles = nullptr;
    HWND resolution = nullptr;
    HWND ofxrHint = nullptr;
    HWND status = nullptr;
#ifndef METRO_VR_DEV_SAVE_PICKER
    MetroVR::Maintenance maintenance;
    HWND version = nullptr;
    HWND updateNotice = nullptr;
#endif
    HFONT font = nullptr;
    HFONT headingFont = nullptr;
    HFONT titleFont = nullptr;
    UINT layoutDpi = 96;
    bool extractedPayload = false;
    bool resolutionSelected = false;
    bool highContrast = false;
    bool handoffFocus = false;
    bool uploadingLogs = false;
    ULONGLONG launchStarted = 0;

    HWND Button(int id) const { return buttons[id - steamButton]; }
    int Scale(int size) const { return MulDiv(size, layoutDpi, 96); }
    COLORREF Color(COLORREF themed, int systemColor) const {
        return highContrast ? GetSysColor(systemColor) : themed;
    }
};

constexpr VRDiagnostics::Mode diagnosticChoices[] = {
    VRDiagnostics::Mode::Off, VRDiagnostics::Mode::Compatibility,
    VRDiagnostics::Mode::FramePacing, VRDiagnostics::Mode::InputTracking,
    VRDiagnostics::Mode::StereoAlignment
};

INT_PTR CALLBACK DiagnosticsDialog(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    auto* ui = reinterpret_cast<Launcher*>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (message == WM_INITDIALOG) {
        ui = reinterpret_cast<Launcher*>(lparam);
        SetWindowLongPtrW(dialog, DWLP_USER, lparam);
        for (int n = 0; n < static_cast<int>(std::size(diagnosticChoices)); ++n) {
            if (diagnosticChoices[n] == ui->diagnostics)
                CheckRadioButton(dialog, IDC_DIAGNOSTICS_OFF, IDC_DIAGNOSTICS_STEREO, IDC_DIAGNOSTICS_OFF + n);
        }
        return TRUE;
    }
    if (message != WM_COMMAND || !ui)
        return FALSE;
    switch (LOWORD(wparam)) {
    case IDC_DIAGNOSTICS_FOLDER: {
        const auto folder = ui->directory / VRDiagnostics::reportFolder;
        std::error_code error;
        std::filesystem::create_directory(folder, error);
        if (error || reinterpret_cast<INT_PTR>(ShellExecuteW(dialog, L"open",
                folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
            MessageBoxW(dialog, L"Couldn't open the diagnostics folder.", L"Metro VR Diagnostics", MB_OK | MB_ICONERROR);
        return TRUE;
    }
    case IDOK:
        for (int n = 0; n < static_cast<int>(std::size(diagnosticChoices)); ++n)
            if (IsDlgButtonChecked(dialog, IDC_DIAGNOSTICS_OFF + n) == BST_CHECKED)
                ui->diagnostics = diagnosticChoices[n];
        EndDialog(dialog, IDOK);
        return TRUE;
    case IDCANCEL:
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    default:
        return FALSE;
    }
}

std::filesystem::path ActiveOpenXRManifest();
std::wstring RuntimeLabel(const std::filesystem::path& manifest);
void RefreshControls(Launcher& ui);

std::string LogReportSummary(const Launcher& ui)
{
    const auto& options = ui.options;
    const auto legacy = MetroVR::CheckLegacyInstall(ui.directory.wstring());
    const char* status = "ready";
    switch (legacy.status) {
    case MetroVR::LegacyLaunchStatus::Ready: break;
    case MetroVR::LegacyLaunchStatus::MissingGame: status = "metro.exe missing from launcher folder"; break;
    case MetroVR::LegacyLaunchStatus::UnreadableGame: status = "metro.exe unreadable"; break;
    case MetroVR::LegacyLaunchStatus::MissingContent: status = "content.vfx unavailable"; break;
    case MetroVR::LegacyLaunchStatus::UnsupportedExecutable: status = "Legacy graphics layout missing"; break;
    }
    const auto manifest = ActiveOpenXRManifest();
    std::string text;
    text += "Launcher build: " __DATE__ " " __TIME__ "\r\n";
    if (MetroVR::InExtractedPayload(ui.directory))
        text += "Launcher location: extracted Payload folder\r\n";
    else text += std::string("Store: ") + (legacy.store == MetroVR::LegacyStore::Gog ? "GOG" : "Steam") +
        " (" + status + ")\r\n";
    text += std::string("Launcher runtime: ") + (options.backend == MetroVR::Backend::OpenXR ? "OpenXR" : "SteamVR") + "\r\n";
    text += "Active OpenXR runtime: " + (manifest.empty() ? std::string("none")
        : MetroVR::LogBundleDetail::Utf8(RuntimeLabel(manifest))) + "\r\n";
    text += std::string("Render mode: ") + (options.alternateEye ? "AER" : "True Stereo") + "\r\n";
    text += std::string("Dominant hand: ") + (options.leftDominant ? "left" : "right") + "\r\n";
    text += std::string("Gamepad head aim: ") + (options.gamepadHeadAim ? "on" : "off") + "\r\n";
    text += std::string("OFXR: ") + (options.ofxr ? "on" : "off") + "\r\n";
    return text;
}

struct SendLogsRequest {
    bool upload = false;
    bool attachDump = false;
    MetroVR::CrashReport crash;
    std::wstring name, issue;
};

constexpr UINT logUploadDone = WM_APP + 41;
struct LogUploadJob {
    std::filesystem::path zip;
    bool includesDump = false;
    MetroVR::LogUploadResult result;
};

std::wstring DialogText(HWND dialog, int id)
{
    const int length = GetWindowTextLengthW(GetDlgItem(dialog, id));
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    text.resize(static_cast<std::size_t>(GetDlgItemTextW(dialog, id, text.data(), length + 1)));
    const auto first = text.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos)
        return {};
    return text.substr(first, text.find_last_not_of(L" \t\r\n") - first + 1);
}

INT_PTR CALLBACK SendLogsDialog(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_INITDIALOG) {
        SetWindowLongPtrW(dialog, DWLP_USER, lparam);
        const auto& request = *reinterpret_cast<const SendLogsRequest*>(lparam);
        CheckDlgButton(dialog, IDC_SEND_LOGS_DUMP, BST_UNCHECKED);
        if (request.crash.bytes.empty()) {
            EnableWindow(GetDlgItem(dialog, IDC_SEND_LOGS_DUMP), FALSE);
            SetDlgItemTextW(dialog, IDC_SEND_LOGS_PRIVACY,
                L"Some crashes and freezes leave no dump. You can still send logs.");
        } else {
            const auto stamp = MetroVR::LogBundleDetail::Stamp(request.crash.when);
            auto label = L"Include minidump from " + std::wstring(stamp.begin(), stamp.end());
            SetDlgItemTextW(dialog, IDC_SEND_LOGS_DUMP, label.c_str());
        }
        if (request.upload) {
            SetDlgItemTextW(dialog, IDOK, L"Send");
            SetDlgItemTextW(dialog, IDC_SEND_LOGS_INFO, L"Send shares your name, description, logs, settings, diagnostics and crash details with the mod author. "
                L"Text logs filter your Windows user name, profile path and PC name. A ZIP stays in vr_reports.");
        }
        SendDlgItemMessageW(dialog, IDC_SEND_LOGS_ISSUE, EM_SETLIMITTEXT, MetroVR::logIssueLimit, 0);
        SendDlgItemMessageW(dialog, IDC_SEND_LOGS_NAME, EM_SETLIMITTEXT, MetroVR::logBundleNameLimit, 0);
        return TRUE;
    }
    if (message != WM_COMMAND)
        return FALSE;
    auto* request = reinterpret_cast<SendLogsRequest*>(GetWindowLongPtrW(dialog, DWLP_USER));
    switch (LOWORD(wparam)) {
    case IDOK:
        request->name = DialogText(dialog, IDC_SEND_LOGS_NAME);
        request->issue = DialogText(dialog, IDC_SEND_LOGS_ISSUE);
        request->attachDump = !request->crash.bytes.empty() &&
            IsDlgButtonChecked(dialog, IDC_SEND_LOGS_DUMP) == BST_CHECKED;
        if (request->name.empty()) {
            MessageBoxW(dialog, L"Enter your name so the report can be matched to you.",
                L"Send Logs", MB_OK | MB_ICONINFORMATION);
            SetFocus(GetDlgItem(dialog, IDC_SEND_LOGS_NAME));
            return TRUE;
        }
        EndDialog(dialog, IDOK);
        return TRUE;
    case IDCANCEL:
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    default:
        return FALSE;
    }
}

void ShowLogReport(HWND window, const std::filesystem::path& zip)
{
    const auto select = L"/select,\"" + zip.wstring() + L"\"";
    ShellExecuteW(window, L"open", L"explorer.exe", select.c_str(), nullptr, SW_SHOWNORMAL);
}

void SendLogs(HWND window, Launcher& ui)
{
    if (ui.uploadingLogs)
        return;
    const auto url = MetroVR::LogUploadUrl(ui.directory / MetroVR::settingsName);
    SendLogsRequest request;
    request.upload = !url.empty();
    request.crash = MetroVR::RecentDump(ui.directory);
    if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_SEND_LOGS), window,
            SendLogsDialog, reinterpret_cast<LPARAM>(&request)) != IDOK)
        return;
    SetWindowTextW(ui.status, L"Collecting logs…");
    UpdateWindow(ui.status);
    const HCURSOR previous = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    auto report = MetroVR::CreateLogBundle(ui.directory, request.name, LogReportSummary(ui), request.issue,
        request.crash, request.attachDump, request.upload);
    SetCursor(previous);
    if (!report.ok) {
        SetWindowTextW(ui.status, L"Couldn't collect the logs.");
        MessageBoxW(window, report.error.c_str(), L"Send Logs", MB_OK | MB_ICONERROR);
        return;
    }
    if (!request.upload) {
        SetWindowTextW(ui.status, L"Log report saved in the vr_reports folder.");
        ShowLogReport(window, report.zip);
        return;
    }
    ui.uploadingLogs = true;
    RefreshControls(ui);
    SetWindowTextW(ui.status, L"Sending logs…");
    auto job = std::make_unique<LogUploadJob>();
    job->zip = report.zip;
    job->includesDump = request.attachDump;
    std::thread([window, url, name = MetroVR::LogBundleDetail::Utf8(request.name),
                    bytes = std::move(report.uploadBytes), textOnly = std::move(report.textOnly), job = job.release()] {
        job->result = MetroVR::UploadLogBundle(url, job->zip, name, bytes, textOnly);
        if (!PostMessageW(window, logUploadDone, 0, reinterpret_cast<LPARAM>(job)))
            delete job;
    }).detach();
}

void FinishLogUpload(HWND window, Launcher& ui, std::unique_ptr<LogUploadJob> job)
{
    ui.uploadingLogs = false;
    RefreshControls(ui);
    if (job->result.ok) {
        const auto reference = job->result.reference.empty() ? std::wstring(L"(none)") : job->result.reference;
        SetWindowTextW(ui.status, (L"Logs sent. Reference " + reference + L".").c_str());
        auto text = L"Your logs were sent to the mod author.\n\nReference code: " + reference +
            L"\n\nMention this code when you describe the problem.";
        if (job->includesDump && !job->result.dumpSent)
            text += L"\n\nOnly text logs were sent. The server did not confirm minidump support. "
                    L"Share this ZIP privately if needed:\n" + job->zip.wstring();
        else if (job->result.dumpSent)
            text += L"\n\nYour selected crash minidump was included.";
        MessageBoxW(window, text.c_str(), L"Send Logs", MB_OK | MB_ICONINFORMATION);
        return;
    }
    SetWindowTextW(ui.status, L"Couldn't send the logs. The report is saved in vr_reports.");
    const auto text = job->result.error + L"\n\nThe report is saved here:\n" + job->zip.wstring() +
        (job->includesDump ? L"\n\nThis ZIP contains private memory. Share it privately or send logs again with the minidump unchecked."
                           : L"\n\nYou can attach it to your issue report instead.");
    MessageBoxW(window, text.c_str(), L"Send Logs", MB_OK | MB_ICONWARNING);
    ShowLogReport(window, job->zip);
}

std::filesystem::path ActiveOpenXRManifest()
{
    wchar_t value[32768];
    DWORD bytes = sizeof(value);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime",
            RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, value, &bytes) != ERROR_SUCCESS)
        return {};
    std::filesystem::path path(value);
    std::error_code error;
    return path.is_absolute() && std::filesystem::is_regular_file(path, error) ? path : std::filesystem::path{};
}

std::wstring RuntimeLabel(const std::filesystem::path& manifest)
{
    const auto name = manifest.stem().wstring();
    if (_wcsicmp(name.c_str(), L"steamxr_win64") == 0)
        return L"SteamVR";
    if (_wcsicmp(name.c_str(), L"virtualdesktop-openxr") == 0)
        return L"Virtual Desktop (VDXR)";
    if (_wcsicmp(name.c_str(), L"oculus_openxr_64") == 0)
        return L"Meta Link";
    return name;
}

void RefreshRuntime(Launcher& ui)
{
    if (ui.options.backend != MetroVR::Backend::OpenXR) {
        SetWindowTextW(ui.activeRuntime, L"Uses the SteamVR runtime.");
        return;
    }
    const auto manifest = ActiveOpenXRManifest();
    const auto text = manifest.empty() ? L"No active OpenXR runtime detected."
        : L"Active runtime: " + RuntimeLabel(manifest);
    SetWindowTextW(ui.activeRuntime, text.c_str());
}

#ifdef METRO_VR_DEV_SAVE_PICKER
const MetroVR::DevCheckpoint* SelectedSave(const Launcher& ui)
{
    const auto selected = SendMessageW(ui.savePicker, CB_GETCURSEL, 0, 0);
    return selected > 0 && static_cast<std::size_t>(selected) <= ui.devSaves.entries.size()
        ? &ui.devSaves.entries[selected - 1] : nullptr;
}

void RefreshSaveButtons(const Launcher& ui)
{
    EnableWindow(ui.savePicker, !ui.launchStarted && !ui.devSaves.entries.empty() &&
        (ui.devSaves.Configured() || ui.devSaves.CanEdit()));
    const bool canEdit = !ui.launchStarted && ui.devSaves.CanEdit() && SelectedSave(ui);
    EnableWindow(ui.renameSave, canEdit);
    EnableWindow(ui.deleteSave, canEdit);
}

void PopulateSavePicker(const Launcher& ui, const std::filesystem::path& selection = {})
{
    SendMessageW(ui.savePicker, CB_RESETCONTENT, 0, 0);
    SendMessageW(ui.savePicker, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Current Continue"));
    LRESULT selected = 0;
    for (const auto& save : ui.devSaves.entries) {
        const auto row = SendMessageW(ui.savePicker, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(save.label.c_str()));
        if (save.path == selection && row >= 0)
            selected = row;
    }
    SendMessageW(ui.savePicker, CB_SETCURSEL, selected, 0);
    RefreshSaveButtons(ui);
}

void ReportSaveEditError(HWND owner, MetroVR::DevSavePicker::EditResult result)
{
    using Result = MetroVR::DevSavePicker::EditResult;
    const wchar_t* message = L"Could not write the dev launcher's named save list.";
    switch (result) {
    case Result::Saved: return;
    case Result::InvalidName: message = L"Enter a name between 1 and 100 characters."; break;
    case Result::DuplicateName: message = L"That name is already in use. Enter a different name."; break;
    case Result::CheckpointChanged: message = L"This checkpoint changed on disk. Select it again to edit it."; break;
    case Result::StorageError: break;
    }
    MessageBoxW(owner, message, MetroVR::devLauncherTitle, MB_OK | MB_ICONWARNING);
}

struct SaveRenameDialog {
    MetroVR::DevSavePicker& saves;
    std::size_t index;
    MetroVR::DevSavePicker::EditResult result = MetroVR::DevSavePicker::EditResult::StorageError;
};

INT_PTR CALLBACK RenameSaveDialogProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_INITDIALOG: {
        const auto* edit = reinterpret_cast<const SaveRenameDialog*>(lparam);
        SetWindowLongPtrW(dialog, DWLP_USER, lparam);
        SetDlgItemTextW(dialog, IDC_DEV_SAVE_NAME, edit->saves.entries[edit->index].name.c_str());
        SendDlgItemMessageW(dialog, IDC_DEV_SAVE_NAME, EM_SETLIMITTEXT, MetroVR::DevSavePicker::maxNameLength, 0);
        SendDlgItemMessageW(dialog, IDC_DEV_SAVE_NAME, EM_SETSEL, 0, -1);
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wparam) == IDCANCEL) {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        if (LOWORD(wparam) == IDOK) {
            using Result = MetroVR::DevSavePicker::EditResult;
            auto& edit = *reinterpret_cast<SaveRenameDialog*>(GetWindowLongPtrW(dialog, DWLP_USER));
            wchar_t text[MetroVR::DevSavePicker::maxNameLength + 1]{};
            GetDlgItemTextW(dialog, IDC_DEV_SAVE_NAME, text, static_cast<int>(std::size(text)));
            edit.result = edit.saves.Edit(edit.index, text);
            if (edit.result == Result::Saved)
                EndDialog(dialog, IDOK);
            else {
                ReportSaveEditError(dialog, edit.result);
                if (edit.result == Result::CheckpointChanged || edit.result == Result::StorageError)
                    EndDialog(dialog, IDCANCEL);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void EditSelectedSave(HWND window, Launcher& ui, bool rename)
{
    using Result = MetroVR::DevSavePicker::EditResult;
    const auto* save = SelectedSave(ui);
    if (!save || ui.launchStarted || !ui.devSaves.CanEdit())
        return;
    const auto index = static_cast<std::size_t>(save - ui.devSaves.entries.data());
    const auto path = save->path;
    Result result;
    if (rename) {
        SaveRenameDialog edit{ui.devSaves, index};
        const auto dialog = DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_RENAME_DEV_SAVE),
            window, RenameSaveDialogProc, reinterpret_cast<LPARAM>(&edit));
        result = edit.result;
        if (dialog == -1)
            MessageBoxW(window, L"Could not open the rename dialog.", MetroVR::devLauncherTitle, MB_OK | MB_ICONWARNING);
        if (dialog != IDOK && result != Result::CheckpointChanged)
            return;
    } else {
        const auto prompt = L"Delete \"" + save->label + L"\" from the dev launcher list?\n\n"
            L"The original checkpoint file will be kept.";
        if (MessageBoxW(window, prompt.c_str(), L"Delete named save",
                MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
            return;
        result = ui.devSaves.Edit(index, std::nullopt);
        ReportSaveEditError(window, result);
    }
    if (result == Result::CheckpointChanged) {
        ui.devSaves.Reload();
        PopulateSavePicker(ui);
    } else if (result == Result::Saved) {
        PopulateSavePicker(ui, rename ? path : std::filesystem::path{});
        SetWindowTextW(ui.status, rename ? L"Named save renamed." : L"Named save removed from the list.");
        SetFocus(ui.savePicker);
    }
}
#endif

void RefreshControls(Launcher& ui)
{
    RefreshRuntime(ui);
    SetWindowTextW(ui.stickRoles, ui.options.gamepadHeadAim
        ? L"Native gamepad layout  ·  Head aim"
        : ui.options.MoveWithLeftStick()
            ? L"Select this to move with right stick.\r\nTurn with left stick."
            : L"Deselect this to move with left stick.\r\nTurn with right stick.");
    wchar_t label[64] = L"Resolution";
    if (ui.options.resolution == -1)
        swprintf_s(label, L"Resolution  ·  Custom %.2f×", ui.options.customResolution);
    SetWindowTextW(ui.resolution, label);
    const bool hasOfxr = MetroVR::HasBundledOfxr(ui.directory);
    SetWindowTextW(ui.ofxrHint, !hasOfxr ? L"Optional OFXR package is missing." :
        !ui.options.OfxrCompatible() ? L"Requires OpenXR and True Stereo." : L"");
    for (int id = steamButton; id < pastLastButton; ++id) {
        const bool motionOption = id == rightHandButton || id == leftHandButton
            || id == swapButton || id == seatedButton || id == reloadButton;
        EnableWindow(ui.Button(id), !ui.launchStarted &&
#ifndef METRO_VR_DEV_SAVE_PICKER
            !ui.maintenance.Busy() &&
            (id < updateButton || (!ui.extractedPayload && !ui.uploadingLogs && !ui.maintenance.checking &&
                (id == updateButton || !ui.maintenance.installed.empty()))) &&
#endif
            (!motionOption || !ui.options.gamepadHeadAim) &&
            (id != ofxrButton || (hasOfxr && ui.options.OfxrCompatible())) &&
            (id != ofxrSettingsButton || hasOfxr) &&
            (id != sendLogsButton || !ui.uploadingLogs));
        InvalidateRect(ui.Button(id), nullptr, FALSE);
    }
#ifdef METRO_VR_DEV_SAVE_PICKER
    RefreshSaveButtons(ui);
#endif
}

void UpdateChoice(Launcher& ui, int id)
{
    auto& options = ui.options;
    switch (id) {
    case steamButton: options.backend = MetroVR::Backend::SteamVR; break;
    case openXRButton: options.backend = MetroVR::Backend::OpenXR; break;
    case stereoButton: options.alternateEye = false; break;
    case aerButton: options.alternateEye = true; break;
    case rightHandButton: options.leftDominant = false; break;
    case leftHandButton: options.leftDominant = true; break;
    case swapButton: options.swapSticks = !options.swapSticks; break;
    case seatedButton: options.seated = !options.seated; break;
    case reloadButton: options.manualReload = !options.manualReload; break;
    case visibilityButton: options.expandedVisibility = !options.expandedVisibility; break;
    case backgroundButton: options.runInBackground = !options.runInBackground; break;
    case dofButton: options.disableDepthOfField = !options.disableDepthOfField; break;
    case skipIntroButton: options.skipIntro = !options.skipIntro; break;
    case gamepadButton: options.gamepadHeadAim = !options.gamepadHeadAim; break;
    case ofxrButton: options.ofxr = !options.ofxr; break;
    default:
        options.resolution = id - lowButton;
        ui.resolutionSelected = true;
        break;
    }
    SetWindowTextW(ui.status, L"Settings apply on launch.");
    RefreshControls(ui);
}

HWND FindMetroWindow(const std::filesystem::path& executable)
{
    struct Search {
        const std::wstring& path;
        HWND result = nullptr;
    };
    const auto expected = executable.wstring();
    Search search{expected};
    EnumWindows([](HWND candidate, LPARAM data) -> BOOL {
        auto& search = *reinterpret_cast<Search*>(data);
        if (!IsWindowVisible(candidate) || IsIconic(candidate) || GetWindow(candidate, GW_OWNER)
            || !GetWindowTextLengthW(candidate)) return TRUE;
        wchar_t windowClass[32]{};
        GetClassNameW(candidate, windowClass, static_cast<int>(std::size(windowClass)));
        if (wcscmp(windowClass, L"#32770") == 0) return TRUE;

        DWORD pid = 0;
        GetWindowThreadProcessId(candidate, &pid);
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!process) return TRUE;
        std::wstring path(32768, L'\0');
        DWORD length = static_cast<DWORD>(path.size());
        const bool read = QueryFullProcessImageNameW(process, 0, path.data(), &length) != FALSE;
        CloseHandle(process);
        if (read && _wcsicmp(path.c_str(), search.path.c_str()) == 0) {
            search.result = candidate;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.result;
}

void Launch(HWND window, Launcher& ui)
{
    if (ui.launchStarted)
        return;
    if (MetroVR::ProcessRunning(L"metro.exe") || MetroVR::ProcessRunning(MetroVR::practiceProcessName)) {
        SetWindowTextW(ui.status, L"Exit Metro before starting another VR session.");
        return;
    }
    if (MetroVR::InExtractedPayload(ui.directory)) {
        MessageBoxW(window,
            L"You opened the launcher inside the extracted Payload folder.\n\n"
            L"Already installed? In Steam, choose Manage > Browse local files. In GOG GALAXY, "
            L"choose Manage installation > Show folder. Open Metro 2033 Redux VR.exe beside metro.exe.\n\n"
            L"If the VR launcher is missing there, close this window and run Install.cmd "
            L"one folder above Payload. Then open the installed launcher in the game folder.",
            L"Open the installed VR launcher", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto legacy = MetroVR::CheckLegacyInstall(ui.directory.wstring());
    const bool gog = legacy.store == MetroVR::LegacyStore::Gog;
    const auto backend = ui.options.backend;
#ifdef METRO_VR_DEV_SAVE_PICKER
    const auto checkpoint = SendMessageW(ui.savePicker, CB_GETCURSEL, 0, 0);
    if (checkpoint == CB_ERR || checkpoint > static_cast<LRESULT>(ui.devSaves.entries.size()) ||
            (checkpoint > 0 && !ui.devSaves.Configured())) {
        SetWindowTextW(ui.status, L"The dev save picker is unavailable. Check its configuration.");
        return;
    }
#endif
    if (legacy.status != MetroVR::LegacyLaunchStatus::Ready) {
        SetWindowTextW(ui.status, MetroVR::LegacyLaunchMessage(legacy.status));
        MetroVR::ShowLegacyLaunchBlock(window, legacy, ui.directory.wstring());
        return;
    }
    if (backend == MetroVR::Backend::OpenXR && ActiveOpenXRManifest().empty()) {
        RefreshRuntime(ui);
        SetWindowTextW(ui.status, L"Windows could not find an active OpenXR runtime.");
        return;
    }
    std::error_code error;
    if (!std::filesystem::is_regular_file(ui.directory / L"metro.exe", error) ||
        !std::filesystem::is_regular_file(ui.directory / L"openvr_api.dll", error) ||
        !std::filesystem::is_regular_file(ui.directory / MetroVR::BackendLibrary(backend), error)) {
        SetWindowTextW(ui.status, L"Install the launcher and its VR libraries in the game folder.");
        return;
    }
    if (!PrepareNativeMenuIndexes(ui.directory)) {
        SetWindowTextW(ui.status, L"Could not prepare the VR menu. Check Legacy game files and write access.");
        return;
    }
    MetroVR::StagedLaunchFile runtime(ui.directory / MetroVR::settingsName);
    MetroVR::StagedLaunchFile menu(ui.directory / MetroVR::menuSettingsName);
    const auto name = backend == MetroVR::Backend::OpenXR ? L"OpenXR" : L"SteamVR";
    if (!runtime.Load() || !menu.Load() || !runtime.Stage(runtime.original) ||
        !menu.Stage(MetroVR::UpdateMenuFile(menu.original, ui.options, ui.resolutionSelected)) ||
        !WritePrivateProfileStringW(MetroVR::settingsSection, MetroVR::runtimeKey, name, runtime.staged.c_str())) {
        SetWindowTextW(ui.status, L"Could not save VR settings. Check write access to the game folder.");
        return;
    }
    if (backend == MetroVR::Backend::OpenXR) {
        const bool enabled = ui.options.OfxrCompatible() && ui.options.ofxr && MetroVR::HasBundledOfxr(ui.directory);
        if (!WritePrivateProfileStringW(MetroVR::settingsSection, MetroVR::bundledOfxrKey,
                enabled ? L"1" : L"0", runtime.staged.c_str())) {
            SetWindowTextW(ui.status, L"Could not save the OFXR setting.");
            return;
        }
    }
    if (!runtime.Commit()) {
        SetWindowTextW(ui.status, L"Could not replace the runtime settings file.");
        return;
    }
    if (!menu.Commit()) {
        const bool restored = runtime.Restore();
        SetWindowTextW(ui.status, restored ? L"Could not replace the VR menu settings file."
            : L"Could not save VR menu settings or restore the previous runtime file.");
        return;
    }

    const bool capture = ui.diagnostics != VRDiagnostics::Mode::Off;
    MetroVR::StagedLaunchFile diagnostics(ui.directory / VRDiagnostics::requestFile);
    if (!capture)
        DeleteFileW(diagnostics.path.c_str());
    if (capture && (!diagnostics.Stage(std::string(1, static_cast<char>(ui.diagnostics))) ||
            !diagnostics.Commit())) {
        const bool runtimeRestored = runtime.Restore();
        const bool menuRestored = menu.Restore();
        SetWindowTextW(ui.status, runtimeRestored && menuRestored
            ? L"Couldn't arm VR diagnostics. Check access to the game folder."
            : L"Couldn't arm diagnostics or restore previous VR settings.");
        return;
    }

    const auto game = ui.directory / L"metro.exe";
    const wchar_t* starting = gog ? L"Starting Metro…" : L"Starting Metro through Steam…";
    const wchar_t* failed = gog ? L"Couldn't start Metro. Verify the game files in GOG GALAXY."
        : L"Couldn't start Metro through Steam. Open Steam and try again.";
    bool started;
    ui.handoffFocus = false;
#ifdef METRO_VR_DEV_SAVE_PICKER
    if (checkpoint > 0) {
        started = ui.devSaves.Start(ui.devSaves.entries[checkpoint - 1], ui.directory, gog);
        starting = L"Preparing the named save in a test profile…";
        failed = L"Couldn't start the isolated save helper. Check the dev launcher configuration.";
    } else
#endif
    {
        ui.handoffFocus = GetForegroundWindow() == window;
        const auto result = gog
            ? ShellExecuteW(window, L"open", game.c_str(), nullptr, ui.directory.c_str(), SW_SHOWNORMAL)
            : ShellExecuteW(window, L"open", L"steam://run/286690", nullptr, nullptr, SW_SHOWNORMAL);
        started = reinterpret_cast<INT_PTR>(result) > 32;
    }
    if (!started) {
        if (capture)
            DeleteFileW(diagnostics.path.c_str());
        const bool restoredRuntime = runtime.Restore();
        const bool restoredMenu = menu.Restore();
        SetWindowTextW(ui.status, !restoredRuntime || !restoredMenu
            ? L"Metro could not start. Check the saved VR settings before trying again." : failed);
        return;
    }
    SetWindowTextW(ui.status, starting);
    ui.launchStarted = GetTickCount64();
    RefreshControls(ui);
    SetTimer(window, startupTimer, 400, nullptr);
}

RECT Area(const Launcher& ui, int x, int y, int width, int height)
{
    return { ui.Scale(x), ui.Scale(y), ui.Scale(x + width), ui.Scale(y + height) };
}

void Fill(HDC dc, const RECT& rect, COLORREF color)
{
    SetDCBrushColor(dc, color);
    FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void Frame(HDC dc, const RECT& rect, COLORREF color)
{
    SetDCBrushColor(dc, color);
    FrameRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void PaintBackground(HWND window, const Launcher& ui)
{
    PAINTSTRUCT ps{};
    const HDC dc = BeginPaint(window, &ps);
    const auto base = ui.Color(background, COLOR_WINDOW);
    const auto card = ui.Color(panel, COLOR_WINDOW);
    const auto rim = ui.Color(border, COLOR_WINDOWTEXT);
    Fill(dc, ps.rcPaint, base);
    for (const auto box : {Area(ui, 24, 118, 316, 323), Area(ui, 352, 118, 316, 323),
            Area(ui, 24, 453, 644, 48 + optionsExtra)}) {
        Fill(dc, box, card);
        Frame(dc, box, rim);
    }
    const auto pickerPanel = Area(ui, 24, 513 + optionsExtra, 644, 48);
    Fill(dc, pickerPanel, card);
    Frame(dc, pickerPanel, rim);
    Fill(dc, Area(ui, 0, 0, designWidth, 102), ui.Color(RGB(36, 38, 36), COLOR_WINDOW));
    if (!ui.highContrast) {
        // Quiet, fine lines give the heading a painted-metal finish.
        for (int y = 2; y < 102; y += 4)
            Fill(dc, Area(ui, 490, y, designWidth - 490, 1), RGB(40, 42, 40));
    }
    Fill(dc, Area(ui, 24, 23, 3, 54), ui.Color(amber, COLOR_HIGHLIGHT));
    Fill(dc, Area(ui, 0, 102, designWidth, 1), rim);
    EndPaint(window, &ps);
}

bool Selected(const Launcher& ui, UINT id)
{
    const auto& options = ui.options;
    switch (id) {
    case steamButton: return options.backend == MetroVR::Backend::SteamVR;
    case openXRButton: return options.backend == MetroVR::Backend::OpenXR;
    case stereoButton: return !options.alternateEye;
    case aerButton: return options.alternateEye;
    case rightHandButton: return !options.leftDominant;
    case leftHandButton: return options.leftDominant;
    case swapButton: return options.swapSticks;
    case seatedButton: return options.seated;
    case reloadButton: return options.manualReload;
    case visibilityButton: return options.expandedVisibility;
    case backgroundButton: return options.runInBackground;
    case dofButton: return options.disableDepthOfField;
    case skipIntroButton: return options.skipIntro;
    case gamepadButton: return options.gamepadHeadAim;
    case diagnosticsButton: return ui.diagnostics != VRDiagnostics::Mode::Off;
    case ofxrButton: return options.ofxr && IsWindowEnabled(ui.Button(ofxrButton));
    default: return id >= lowButton && id <= maxButton && static_cast<int>(id) - lowButton == options.resolution;
    }
}

void DrawButton(const Launcher& ui, const DRAWITEMSTRUCT& item)
{
    const HDC dc = item.hDC;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool primary = item.CtlID == playButton
#ifndef METRO_VR_DEV_SAVE_PICKER
        || (item.CtlID == updateButton && !ui.maintenance.available.empty())
#endif
        ;
    const bool toggle = item.CtlID == skipIntroButton || item.CtlID == backgroundButton || item.CtlID == dofButton ||
        (item.CtlID >= swapButton && item.CtlID <= visibilityButton && item.CtlID != ofxrSettingsButton);
    const bool selected = Selected(ui, item.CtlID);
    const auto enabledText = ui.Color(ivory, COLOR_WINDOWTEXT);
    const auto mutedText = ui.Color(muted, COLOR_GRAYTEXT);
    const auto highlight = ui.Color(amber, COLOR_HIGHLIGHT);
    const auto rim = ui.Color(border, COLOR_WINDOWTEXT);
    const auto accentText = ui.Color(RGB(32, 26, 17), COLOR_HIGHLIGHTTEXT);
    RECT text = item.rcItem;
    if (toggle) {
        Fill(dc, item.rcItem, ui.Color(pressed ? RGB(49, 50, 43) : panel, COLOR_WINDOW));
        const RECT marker = Area(ui, 1, 7, 17, 17);
        Fill(dc, marker, selected ? highlight : ui.Color(background, COLOR_WINDOW));
        Frame(dc, marker, selected ? highlight : rim);
        if (selected) {
            const POINT tick[] = {{ui.Scale(5), ui.Scale(15)}, {ui.Scale(8), ui.Scale(18)}, {ui.Scale(14), ui.Scale(11)}};
            const HPEN pen = CreatePen(PS_SOLID, ui.Scale(2), accentText);
            const auto previous = SelectObject(dc, pen);
            Polyline(dc, tick, static_cast<int>(std::size(tick)));
            SelectObject(dc, previous);
            DeleteObject(pen);
        }
        text.left += ui.Scale(28);
    } else {
        const auto face = primary && !disabled ? (pressed ? ui.Color(RGB(212, 152, 68), COLOR_HIGHLIGHT) : highlight) :
            ui.Color(selected ? RGB(64, 51, 32) : pressed ? RGB(53, 53, 45) : RGB(40, 42, 39), COLOR_WINDOW);
        Fill(dc, item.rcItem, face);
        Frame(dc, item.rcItem, (selected || (primary && !disabled)) ? highlight : rim);
    }
    wchar_t label[100]{};
    GetWindowTextW(item.hwndItem, label, static_cast<int>(std::size(label)));
    const auto previousFont = SelectObject(dc, primary ? ui.headingFont : ui.font);
    SetTextColor(dc, disabled ? mutedText : primary ? accentText : enabledText);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, label, -1, &text, (toggle ? DT_LEFT : DT_CENTER) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, previousFont);
    if ((item.itemState & ODS_FOCUS) != 0) {
        RECT focus = item.rcItem;
        InflateRect(&focus, -ui.Scale(3), -ui.Scale(3));
        DrawFocusRect(dc, &focus);
    }
}

#ifndef METRO_VR_DEV_SAVE_PICKER
constexpr UINT_PTR maintenanceTimer = 2;

void BeginMaintenance(HWND window, Launcher& ui, int id)
{
    auto& job = ui.maintenance;
    const bool remove = id == uninstallButton;
    const bool repair = id == reinstallButton;
    const bool check = !remove && !repair && job.available.empty();
    if (ui.launchStarted || job.Running() || (!check && ui.uploadingLogs)) return;
    if (!check) {
        if (job.installed.empty() || MetroVR::ProcessRunning(L"metro.exe")) {
            MessageBoxW(window, L"Close Metro before changing this installation.",
                L"Mod management", MB_OK | MB_ICONINFORMATION);
            return;
        }
        std::wstring prompt = remove ? L"Uninstall Metro 2033 Redux VR?" :
            repair ? L"Reinstall " + job.installed + L" from GitHub?" :
                     L"Update from " + job.installed + L" to " + job.available + L"?";
        prompt += L"\r\n\r\n" + ui.directory.wstring() +
            L"\r\n\r\nThe launcher will close. Your saved settings and calibration will be kept.";
        if (MessageBoxW(window, prompt.c_str(), L"Mod management",
                MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return;
    }
    if (!SetTimer(window, maintenanceTimer, 250, nullptr) ||
        !job.Start(ui.directory, check ? L"Check" : remove ? L"Uninstall" : repair ? L"Reinstall" : L"Update")) {
        KillTimer(window, maintenanceTimer);
        SetWindowTextW(ui.version, L"Maintenance unavailable");
    } else {
        SetWindowTextW(ui.version, check ? L"Checking for updates…" : L"Checking installation…");
    }
    RefreshControls(ui);
}

void PollMaintenance(HWND window, Launcher& ui)
{
    auto& job = ui.maintenance;
    const bool running = job.Running();
    const auto status = job.Status();
    if (running) {
        if (job.Busy() && status == L"Ready" && job.Approve()) {
            KillTimer(window, maintenanceTimer);
            DestroyWindow(window);
        } else if (status == L"Downloading") SetWindowTextW(ui.version, L"Downloading from GitHub…");
        else if (status == L"Verifying") SetWindowTextW(ui.version, L"Verifying extracted files…");
        return;
    }
    KillTimer(window, maintenanceTimer);
    const bool check = job.checking;
    job.Finish();
    if (check) {
        job.installed.clear();
        job.available.clear();
        std::wstring text = L"Update check unavailable";
        const auto split = status.find(L'|', 10);
        if (status.rfind(L"Installed|", 0) == 0 && split != std::wstring::npos) {
            job.installed = status.substr(10, split - 10);
            const auto newest = status.substr(split + 1);
            text = L"Installed  " + job.installed + L"\r\n";
            if (newest == L"Current") text += L"Up to date";
            else if (newest == L"Offline") text += L"Update check unavailable";
            else {
                job.available = newest;
                text += L"Available  " + newest;
            }
        } else if (status.rfind(L"Error|No installer record", 0) == 0) text = L"Manual install";
        else if (status.rfind(L"Error|Local ", 0) == 0) text = L"Local build protected";
        SetWindowTextW(ui.updateNotice, job.available.empty() ? L"VR Launcher" : L"Update available");
        SetWindowTextW(ui.version, text.c_str());
        SetWindowTextW(ui.Button(updateButton), job.available.empty() ? L"Check for updates" : L"Update");
    } else {
        SetWindowTextW(ui.version, L"Operation stopped");
    }
    RefreshControls(ui);
    if (!check) {
        MessageBoxW(window, status.rfind(L"Error|", 0) == 0 ? status.c_str()+6 :
            L"The maintenance helper stopped before installation.", L"Mod management", MB_ICONWARNING);
    }
}
#endif

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    auto* ui = reinterpret_cast<Launcher*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message) {
    case WM_NCCREATE: {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        break;
    }
    case WM_CREATE: {
        const auto font = [&](int pixels, int weight, const wchar_t* face) {
            return CreateFontW(-ui->Scale(pixels), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
        };
        ui->font = font(15, FW_NORMAL, L"Segoe UI");
        ui->headingFont = font(18, FW_SEMIBOLD, L"Segoe UI");
        ui->titleFont = font(36, FW_SEMIBOLD, L"Bahnschrift SemiCondensed");
        const auto control = [&](const wchar_t* type, const wchar_t* text, DWORD style, int id,
                                 int x, int y, int width, int height, HFONT face) {
            const auto rect = Area(*ui, x, y, width, height);
            const HWND child = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style,
                rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(child, WM_SETFONT,
                reinterpret_cast<WPARAM>(face ? face : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            return child;
        };
        const auto label = [&](const wchar_t* value, int x, int y, int width, int height,
                               HFONT face = nullptr, DWORD style = 0) {
            return control(L"STATIC", value, SS_LEFT | SS_NOPREFIX | style,
                0, x, y, width, height, face ? face : ui->font);
        };
        const auto button = [&](int id, const wchar_t* value, int x, int y, int width, int height = 32) {
            ui->buttons[id - steamButton] = control(L"BUTTON", value, WS_TABSTOP | BS_OWNERDRAW,
                id, x, y, width, height, ui->font);
        };

        label(L"METRO 2033 REDUX", 40, 22, 446, 43, ui->titleFont);
#ifdef METRO_VR_DEV_SAVE_PICKER
        label(L"VR Launcher   Development", 41, 67, 233, 23);
#else
        ui->updateNotice = label(L"VR Launcher", 41, 67, 233, 23);
#endif
        const HWND links = control(WC_LINK, L"<a>Support My Work</a>     <a>Patreon</a>",
            WS_TABSTOP, supportLinksId, 282, 67, 212, 24, ui->font);
        for (int index = 0; index < 2; ++index) {
            LITEM item{};
            item.mask = LIF_ITEMINDEX | LIF_STATE;
            item.iLink = index;
            item.state = item.stateMask = LIS_DEFAULTCOLORS;
            SendMessageW(links, LM_SETITEM, 0, reinterpret_cast<LPARAM>(&item));
        }
        label(L"Display", 40, 132, 280, 25, ui->headingFont);
        label(L"VR runtime", 40, 169, 280, 22);
        button(steamButton, L"SteamVR", 40, 191, 134);
        button(openXRButton, L"OpenXR", 180, 191, 143);
        ui->activeRuntime = label(L"", 40, 228, 283, 23, nullptr, SS_ENDELLIPSIS);
        label(L"Render mode", 40, 259, 280, 22);
        button(stereoButton, L"True Stereo", 40, 281, 134);
        button(aerButton, L"AER", 180, 281, 143);
        ui->resolution = label(L"", 40, 326, 284, 22);
        constexpr const wchar_t* scales[] = {L"0.50×", L"0.75×", L"1.00×", L"1.50×", L"2.00×"};
        for (int i = 0; i < static_cast<int>(std::size(scales)); ++i)
            button(lowButton + i, scales[i], 40 + i * 58, 348, 51, 30);
        button(ofxrButton, L"Frame generation", 40, 385, 154);
        button(ofxrSettingsButton, L"OFXR settings…", 200, 385, 123);
        ui->ofxrHint = label(L"", 68, 415, 254, 20);

        label(L"Controls", 368, 132, 284, 25, ui->headingFont);
        label(L"Dominant hand", 368, 169, 284, 22);
        button(rightHandButton, L"Right", 368, 191, 134);
        button(leftHandButton, L"Left", 508, 191, 143);
        button(swapButton, L"Swap movement and turn sticks", 368, 241, 283);
        ui->stickRoles = label(L"", 396, 273, 265, 40);
        button(seatedButton, L"Seated mode", 368, 315, 283);
        button(reloadButton, L"Manual reload", 368, 355, 283);
        button(gamepadButton, L"Gamepad head aim", 368, 395, 283);

        button(skipIntroButton, L"Skip intro", 40, 460, 134);
        button(visibilityButton, L"Expanded visibility", 188, 460, 184);
        label(L"Can lower FPS.", 380, 466, 116, 24);
        button(dofButton, L"Disable Depth of Field", 40, 500, 230);
        button(backgroundButton, L"Run in Background", 368, 500, 283);
        button(diagnosticsButton, L"Diagnostics…", 508, 460, 143);
        button(reportIssuesButton, L"Report Issues", 508, 16, 143);
        button(sendLogsButton, L"Send Logs…", 508, 56, 143);
#ifdef METRO_VR_DEV_SAVE_PICKER
        label(L"Continue from", 40, 524 + optionsExtra, 142, 24, ui->headingFont);
        ui->savePicker = control(L"COMBOBOX", L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
            savePickerId, 188, 523 + optionsExtra, 290, 240, ui->font);
        SendMessageW(ui->savePicker, CB_SETDROPPEDWIDTH, ui->Scale(463), 0);
        ui->renameSave = control(L"BUTTON", L"Rename…", WS_TABSTOP | BS_OWNERDRAW, renameSaveId, 485, 521 + optionsExtra, 80, 30, ui->font);
        ui->deleteSave = control(L"BUTTON", L"Delete…", WS_TABSTOP | BS_OWNERDRAW, deleteSaveId, 571, 521 + optionsExtra, 80, 30, ui->font);
        PopulateSavePicker(*ui);
#else
        ui->version = label(L"Checking for updates…", 40, 517 + optionsExtra, 216, 41);
        button(updateButton, L"Check for updates", 264, 521 + optionsExtra, 151);
        button(reinstallButton, L"Reinstall…", 423, 521 + optionsExtra, 110);
        button(uninstallButton, L"Uninstall…", 541, 521 + optionsExtra, 110);
#endif
        ui->status = label(L"Settings apply on launch.", 24, 526 + playOffset, 484, 40);
        button(playButton, L"Play", 516, 515 + playOffset, 152, 39);
#ifndef METRO_VR_DEV_SAVE_PICKER
        ui->extractedPayload = MetroVR::InExtractedPayload(ui->directory);
        if (ui->extractedPayload) {
            SetWindowTextW(ui->version, L"Extracted Payload folder");
            SetWindowTextW(ui->status, L"Open the launcher beside metro.exe.");
            SetWindowTextW(ui->Button(playButton), L"Setup help");
        } else {
            BeginMaintenance(window, *ui, updateButton);
        }
#endif
        RefreshControls(*ui);
        return 0;
    }
    case WM_PAINT:
        PaintBackground(window, *ui);
        return 0;
    case WM_DRAWITEM: {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lparam);
        DrawButton(*ui, *item);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        POINT point{};
        MapWindowPoints(reinterpret_cast<HWND>(lparam), window, &point, 1);
        const auto dc = reinterpret_cast<HDC>(wparam);
        const auto surface = point.y < ui->Scale(102) ? RGB(36, 38, 36) :
            point.y >= ui->Scale(515 + playOffset) ? background : panel;
        SetDCBrushColor(dc, ui->Color(surface, COLOR_WINDOW));
        SetBkMode(dc, TRANSPARENT);
        const bool secondary = point.y == ui->Scale(67) ||
            reinterpret_cast<HWND>(lparam) == ui->activeRuntime ||
            reinterpret_cast<HWND>(lparam) == ui->ofxrHint || reinterpret_cast<HWND>(lparam) == ui->stickRoles;
        const bool link = GetDlgCtrlID(reinterpret_cast<HWND>(lparam)) == supportLinksId;
#ifndef METRO_VR_DEV_SAVE_PICKER
        if (reinterpret_cast<HWND>(lparam) == ui->updateNotice && !ui->maintenance.available.empty()) {
            SetTextColor(dc, ui->Color(amber, COLOR_HOTLIGHT));
            return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
#endif
        if (link) SetBkColor(dc, ui->Color(surface, COLOR_WINDOW));
        SetTextColor(dc, link ? ui->Color(amber, COLOR_HOTLIGHT)
                              : ui->Color(secondary ? muted : ivory, COLOR_WINDOWTEXT));
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_ACTIVATE:
        if (LOWORD(wparam) != WA_INACTIVE && ui->activeRuntime)
            RefreshControls(*ui);
        return 0;
    case WM_NOTIFY: {
        const auto* notice = reinterpret_cast<const NMHDR*>(lparam);
        if (notice && notice->idFrom == supportLinksId &&
            (notice->code == NM_CLICK || notice->code == NM_RETURN)) {
            const int index = reinterpret_cast<const NMLINK*>(lparam)->item.iLink;
            if (index != 0 && index != 1) return 0;
            const auto url = index == 0 ? L"https://ko-fi.com/drey813107" : L"https://www.patreon.com/D_Rey";
            if (reinterpret_cast<INT_PTR>(ShellExecuteW(window, L"open", url, nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
                MessageBoxW(window, L"Couldn't open the support page.", L"Metro 2033 Redux VR", MB_OK | MB_ICONERROR);
            return 0;
        }
        break;
    }
    case WM_COMMAND:
#ifdef METRO_VR_DEV_SAVE_PICKER
        if (LOWORD(wparam) == savePickerId && HIWORD(wparam) == CBN_SELCHANGE) {
            const auto selected = SendMessageW(ui->savePicker, CB_GETCURSEL, 0, 0);
            SetWindowTextW(ui->status, selected > 0 ? L"Continue will use an isolated test profile."
                : L"Continue will use your current playthrough.");
            RefreshSaveButtons(*ui);
            return 0;
        }
        if (HIWORD(wparam) == BN_CLICKED && (LOWORD(wparam) == renameSaveId || LOWORD(wparam) == deleteSaveId)) {
            EditSelectedSave(window, *ui, LOWORD(wparam) == renameSaveId);
            return 0;
        }
#endif
        if (const int id = LOWORD(wparam); HIWORD(wparam) == BN_CLICKED && id >= steamButton && id < pastLastButton) {
            if (!IsWindowEnabled(ui->Button(id))) return 0;
#ifndef METRO_VR_DEV_SAVE_PICKER
            if (id >= updateButton) {
                BeginMaintenance(window, *ui, id);
                return 0;
            }
#endif
            if (id == playButton)
                Launch(window, *ui);
            else if (IsWindowEnabled(ui->Button(id))) {
                if (id == ofxrSettingsButton)
                    MetroVR::ShowOfxrSettings(window, ui->Button(id), ui->status, ui->directory);
                else if (id == reportIssuesButton) {
                    if (reinterpret_cast<INT_PTR>(ShellExecuteW(window, L"open",
                            L"https://tinyurl.com/D-Rey-VR-Mods-Issues", nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
                        MessageBoxW(window, L"Couldn't open the issue reporting page.", L"Metro 2033 Redux VR", MB_OK | MB_ICONERROR);
                }
                else if (id == sendLogsButton)
                    SendLogs(window, *ui);
                else if (id == diagnosticsButton) {
                    DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_VR_DIAGNOSTICS),
                        window, DiagnosticsDialog, reinterpret_cast<LPARAM>(ui));
                    RefreshControls(*ui);
                }
                else
                    UpdateChoice(*ui, id);
            }
        }
        return 0;
    case logUploadDone:
        FinishLogUpload(window, *ui, std::unique_ptr<LogUploadJob>(reinterpret_cast<LogUploadJob*>(lparam)));
        return 0;
    case DM_GETDEFID:
        return MAKELONG(playButton, DC_HASDEFID);
    case DM_SETDEFID:
        return TRUE;
#ifndef METRO_VR_DEV_SAVE_PICKER
    case WM_CLOSE:
        if (ui->maintenance.Busy()) {
            KillTimer(window, maintenanceTimer);
            if (MessageBoxW(window,
                L"Cancel this operation and close the launcher?", L"Mod management",
                MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) {
                SetTimer(window, maintenanceTimer, 250, nullptr);
                return 0;
            }
        }
        break;
#endif
    case WM_TIMER:
#ifndef METRO_VR_DEV_SAVE_PICKER
        if (wparam == maintenanceTimer) {
            PollMaintenance(window, *ui);
            return 0;
        }
#endif
        if (wparam == startupTimer) {
            if (ui->handoffFocus && GetForegroundWindow() == window) {
                if (const HWND metro = FindMetroWindow(ui->directory / L"metro.exe")) {
                    if (GetForegroundWindow() == window)
                        SetForegroundWindow(metro);
                    DestroyWindow(window);
                    return 0;
                }
            } else if (MetroVR::ProcessRunning(L"metro.exe")) {
                DestroyWindow(window);
                return 0;
            }
            if (GetTickCount64() - ui->launchStarted >= 45000) {
                if (MetroVR::ProcessRunning(L"metro.exe")) {
                    DestroyWindow(window);
                    return 0;
                }
                KillTimer(window, startupTimer);
                ui->launchStarted = 0;
                SetWindowTextW(ui->status, L"Metro hasn't started yet. Check your game installation and try again.");
                RefreshControls(*ui);
            }
        }
        return 0;
    case WM_DESTROY:
        if (ui->font)
            DeleteObject(ui->font);
        if (ui->headingFont)
            DeleteObject(ui->headingFont);
        if (ui->titleFont)
            DeleteObject(ui->titleFont);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show)
{
    if (const auto busy = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\Metro2033ReduxVR.Maintenance")) {
        CloseHandle(busy);
        return 1;
    }
    const auto lock = CreateMutexW(nullptr, FALSE, L"Local\\Metro2033ReduxVR.Launcher");
    if (!lock || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (lock)
            CloseHandle(lock);
        return 1;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LINK_CLASS};
    InitCommonControlsEx(&controls);
    Launcher ui{MetroVR::ModuleDirectory(nullptr)};
#ifdef METRO_VR_DEV_SAVE_PICKER
    if (ui.devSaves.game.is_absolute())
        ui.directory = ui.devSaves.game;
#endif
    std::string savedMenu;
    bool hasMenu = false;
    MetroVR::ReadLaunchFile(ui.directory / MetroVR::menuSettingsName, savedMenu, hasMenu);
    ui.options = MetroVR::ReadLaunchOptions(ui.directory, savedMenu);
    HIGHCONTRASTW accessibility{sizeof(accessibility)};
    ui.highContrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(accessibility), &accessibility, 0) &&
        (accessibility.dwFlags & HCF_HIGHCONTRASTON) != 0;
    WNDCLASSW cls{};
    cls.lpfnWndProc = WindowProc;
    cls.hInstance = instance;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_METRO_VR));
    cls.lpszClassName = L"Metro2033ReduxVR.Launcher";
    RegisterClassW(&cls);
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    const UINT dpi = GetDpiForSystem();
    RECT workArea{};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0))
        workArea = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    RECT trim{};
    AdjustWindowRectExForDpi(&trim, style, FALSE, 0, dpi);
    ui.layoutDpi = static_cast<UINT>(std::max(1L, std::min({
        static_cast<LONG>(dpi),
        (workArea.right - workArea.left - (trim.right - trim.left) - 16) * 96 / designWidth,
        (workArea.bottom - workArea.top - (trim.bottom - trim.top) - 16) * 96 / designHeight
    })));
    RECT bounds = Area(ui, 0, 0, designWidth, designHeight);
    AdjustWindowRectExForDpi(&bounds, style, FALSE, 0, dpi);
    const auto width = bounds.right - bounds.left;
    const auto height = bounds.bottom - bounds.top;
    const auto window = CreateWindowExW(0, cls.lpszClassName,
#ifdef METRO_VR_DEV_SAVE_PICKER
        MetroVR::devLauncherTitle,
#else
        L"Metro 2033 Redux VR",
#endif
        style,
        workArea.left + (workArea.right - workArea.left - width) / 2,
        workArea.top + (workArea.bottom - workArea.top - height) / 2, width, height,
        nullptr, nullptr, instance, &ui);
    if (!window) {
        CloseHandle(lock);
        return 1;
    }
    ShowWindow(window, show);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    CloseHandle(lock);
    return static_cast<int>(msg.wParam);
}
