// Run from an isolated output directory. Fixtures stay beside this executable.
#include "../ThirdParty/3Dmigoto/DirectX11/MetroHarnessServer.h"
#include <string>
#include <thread>
#include <cstdlib>

static void Check(bool ok, const char* message) {
    if (!ok) { fprintf(stderr,"FAIL: %s\n",message); exit(1); }
}
static std::string Read(const wchar_t* path) {
    FILE* f=nullptr;
    if (_wfopen_s(&f,path,L"rb") || !f) return {};
    char bytes[2048]={}; const size_t n=fread(bytes,1,sizeof(bytes),f);
    fclose(f); return std::string(bytes,n);
}
static unsigned long long Session(const std::string& json){
    const auto offset=json.find("\"session\":");Check(offset!=std::string::npos,"session field");
    return std::stoull(json.substr(offset+10));
}
int main() {
    wchar_t exe[MAX_PATH]={};
    Check(GetModuleFileNameW(nullptr,exe,MAX_PATH)>0,"module path");
    wchar_t* slash=wcsrchr(exe,L'\\'); Check(slash!=nullptr,"path separator"); *slash=0;
    const std::wstring root=std::wstring(exe)+L"\\VisualGestures";
    Check(CreateDirectoryW(root.c_str(),nullptr)!=0,"fresh isolated fixture directory required");
    const std::wstring marker=root+L"\\enable_metro_test_harness.txt";
    const std::wstring status=root+L"\\metro_harness.json";
    auto snapshot=[](bool& known,bool& out,uint64_t& player){known=true;out=false;player=123;return true;};
    int toggles=0;
    auto toggle=[&](){++toggles;return true;};
    MetroHarness::Server disabled;
    disabled.Poll(snapshot,toggle);
    Check(Read(status.c_str()).empty(),"no marker produces no heartbeat");
    FILE* f=nullptr;
    Check(!_wfopen_s(&f,marker.c_str(),L"wb")&&f,"create opt-in marker");
    fclose(f);
    disabled.Poll(snapshot,toggle);
    Check(Read(status.c_str()).empty(),"startup opt-in cannot activate late");
    MetroHarness::Server enabled;
    enabled.Poll(snapshot,toggle);
    const std::string first=Read(status.c_str());
    Check(first.find("\"build\":\"metro-harness-v1\"")!=std::string::npos,"real server writes status at executable path");
    Check(first.find("\"safe\":true")!=std::string::npos,"snapshot safety published");
    Check(toggles==0,"idle server issues no action");
    Sleep(275);
    bool otherThreadSnapshot=false;
    std::thread other([&](){enabled.Poll([&](bool&,bool&,uint64_t&){otherThreadSnapshot=true;return false;},toggle);});
    other.join();
    Check(!otherThreadSnapshot,"non-owner callback skipped");
    Check(Read(status.c_str())==first,"non-owner does not refresh heartbeat");
    enabled.Poll(snapshot,toggle);
    Check(Read(status.c_str())!=first,"owner refreshes heartbeat");
    Check(MoveFileW(marker.c_str(),(marker+L".disarmed").c_str())!=0,"disarm marker recoverably");
    Sleep(275);
    enabled.Poll(snapshot,toggle);
    Check(Read(status.c_str()).find("\"armed\":false")!=std::string::npos,"marker removal publishes disarmed status");
    Check(toggles==0,"no native action throughout read-only scenario");
    Check(MoveFileW((marker+L".disarmed").c_str(),marker.c_str())!=0,"rearm for new server fixture");
    MetroHarness::Server lifecycle;
    std::thread startup([&](){lifecycle.Poll(snapshot,toggle);});
    startup.join(); // Kernel thread object is now signaled, even if its ID is reused.
    const auto oldSession=Session(Read(status.c_str()));
    const auto request=root+L"\\metro_harness.request";
    Check(!_wfopen_s(&f,request.c_str(),L"wb")&&f,"create old-session command");
    fprintf(f,"%lu %llu 1 1\n",GetCurrentProcessId(),oldSession);fclose(f);
    Sleep(275);
    lifecycle.Poll(snapshot,toggle);
    const auto newSession=Session(Read(status.c_str()));
    Check(newSession>oldSession,"terminated owner rebind rotates session");
    Check(Read(status.c_str()).find("\"owner_changes\":1")!=std::string::npos,"owner recovery count published");
    Check(toggles==0,"old-session command cannot execute after rebind");
    Check(Read(status.c_str()).find("\"command_id\":0")!=std::string::npos,"old command discarded");
    Check(!_wfopen_s(&f,request.c_str(),L"wb")&&f,"create current-session command");
    fprintf(f,"%lu %llu 2 1\n",GetCurrentProcessId(),newSession);fclose(f);
    Sleep(275);lifecycle.Poll(snapshot,toggle);
    Check(toggles==1,"current-session command executes on replacement owner");
    Sleep(275);lifecycle.Poll(snapshot,toggle);
    Check(toggles==1,"replacement owner preserves one-toggle policy");
    puts("PASS: actual Windows server path, startup opt-in, heartbeat, thread ownership, and disarm integration checks");
}
