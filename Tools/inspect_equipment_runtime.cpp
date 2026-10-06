// External read-only PDB-backed inspection; no debugger attach or target writes.
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <dbghelp.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
static HANDLE target;
static DWORD64 coordinator=0;
static bool localScope=false;
static DWORD64 gateAddress=0,startedAddress=0;
static BOOL CALLBACK inspect(PSYMBOL_INFO symbol, ULONG, PVOID) {
    if(!strcmp(symbol->Name,"ChargerCoordinatorProbe")){
        if(symbol->Tag==5||(symbol->Flags&SYMFLAG_FUNCTION))coordinator=symbol->Address;
    }
    if(!localScope&&!strstr(symbol->Name,"ChargerCoordinatorProbe") &&
       !strstr(symbol->Name,"sRenderedContact") &&
       !strstr(symbol->Name,"sEquipmentSnapshot"))return TRUE;
    if(symbol->Tag!=7 || !symbol->Size || symbol->Size>512 || symbol->Address<symbol->ModBase)return TRUE; // SymTagData
    if(localScope&&!strcmp(symbol->Name,"gate")&&symbol->Size==32)gateAddress=symbol->Address;
    if(localScope&&!strcmp(symbol->Name,"started")&&symbol->Size==8)startedAddress=symbol->Address;
    unsigned char bytes[512]{};SIZE_T got=0;
    if(!ReadProcessMemory(target,reinterpret_cast<void*>(symbol->Address),bytes,
        symbol->Size,&got)||got!=symbol->Size)return TRUE;
    std::printf("%s size=%lu rva=%llx bytes=",symbol->Name,symbol->Size,
        symbol->Address-symbol->ModBase);
    for(ULONG i=0;i<symbol->Size;++i)std::printf("%02x",bytes[i]);
    std::puts("");return TRUE;
}
int main(int argc,char**argv){
    if(argc!=3){std::puts("Usage: inspect_equipment_runtime PID SYMBOL_DIRECTORY");return 2;}
    const DWORD pid=static_cast<DWORD>(std::strtoul(argv[1],nullptr,10));
    target=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);
    if(!target)return 3;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,pid);
    if(snapshot==INVALID_HANDLE_VALUE){CloseHandle(target);return 4;}
    MODULEENTRY32W module{};module.dwSize=sizeof(module);bool found=false;
    if(Module32FirstW(snapshot,&module))do{
        if(!_wcsicmp(module.szModule,L"d3d11.dll") &&
            wcsstr(module.szExePath,L"Metro 2033 Redux")){found=true;break;}
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);
    if(!found){CloseHandle(target);return 5;}
    SymSetOptions(SYMOPT_UNDNAME|SYMOPT_DEFERRED_LOADS|SYMOPT_FAIL_CRITICAL_ERRORS|SYMOPT_EXACT_SYMBOLS);
    if(!SymInitialize(target,argv[2],FALSE)){CloseHandle(target);return 6;}
    const DWORD64 base=SymLoadModuleExW(target,nullptr,module.szExePath,nullptr,
        reinterpret_cast<DWORD64>(module.modBaseAddr),module.modBaseSize,nullptr,0);
    if(base)SymEnumSymbols(target,base,"__force_exact_pdb_load__",inspect,nullptr);
    IMAGEHLP_MODULE64 info{};info.SizeOfStruct=sizeof(info);
    if(!base||!SymGetModuleInfo64(target,base,&info)||info.SymType!=SymPdb){
        std::printf("Exact PDB unavailable: %lu\n",GetLastError());
        SymCleanup(target);CloseHandle(target);return 7;
    }
    std::printf("PID=%lu base=%llx PDB=%s age=%lu tick=%llu\n",pid,base,
        info.LoadedPdbName,info.PdbAge,GetTickCount64());
    const bool ok=SymEnumSymbols(target,base,"*",inspect,nullptr)!=FALSE;
    if(coordinator){IMAGEHLP_STACK_FRAME scope{};scope.InstructionOffset=coordinator;
        SymSetContext(target,&scope,nullptr);localScope=true;
        SymEnumSymbols(target,0,"*",inspect,nullptr);
    }
    if(gateAddress&&startedAddress){
        unsigned stable=0,completed=0;ULONGLONG started=0;SIZE_T got=0;
        ReadProcessMemory(target,reinterpret_cast<void*>(startedAddress),&started,8,&got);
        for(unsigned n=0;n<100;++n){
            unsigned char a[32]{},b[32]{};SIZE_T ga=0,gb=0;
            const bool read=ReadProcessMemory(target,reinterpret_cast<void*>(gateAddress),a,32,&ga)
                &&ReadProcessMemory(target,reinterpret_cast<void*>(gateAddress),b,32,&gb);
            if(read&&ga==32&&gb==32&&!memcmp(a,b,32)){
                ++stable;unsigned expected=0;memcpy(&expected,a+4,4);
                if(expected==4&&a[24]&&!a[25])++completed;
            }
            Sleep(20);
        }
        std::printf("gate_samples stable=%u completed_three_phases=%u elapsed_ms=%llu\n",
            stable,completed,started?GetTickCount64()-started:0);
    }
    SymCleanup(target);CloseHandle(target);return ok?0:8;
}
