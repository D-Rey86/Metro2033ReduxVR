#pragma once

namespace MetroVR {

constexpr wchar_t practiceRootVariable[] = L"METRO_VR_PRACTICE_PROFILE";
constexpr wchar_t practiceGuardModule[] = L"MetroVRPracticeProfile.dll";
constexpr wchar_t practiceProcessName[] = L"MetroVRPractice.exe";
constexpr wchar_t practiceIndexName[] = L"content_vr_market_arsenal.vfx";
constexpr wchar_t practiceArchiveName[] = L"content_vr_market_arsenal.vfs0";
constexpr char practiceGuardInitializer[] = "InitializePracticeProfile";
constexpr char practiceGuardStatus[] = "IsPracticeProfileReady";
constexpr wchar_t practiceReturnVariable[] = L"METRO_VR_PRACTICE_RETURN";
constexpr wchar_t practiceReturnFile[] = L"return-to-title";
// Only the requesting title process and its helper participate in this restart.
constexpr wchar_t practiceReadyEvent[] = L"Local\\MetroVR.Practice.Ready.%lu";
constexpr wchar_t practiceQuitEvent[] = L"Local\\MetroVR.Practice.Quit.%lu";

}
