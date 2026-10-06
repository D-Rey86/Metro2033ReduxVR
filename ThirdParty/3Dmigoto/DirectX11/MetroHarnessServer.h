#pragma once
// Included only in explicitly opted-in development builds. No release polling.
#include "MetroHarnessPolicy.h"
#include <Windows.h>
#include <cstdio>

namespace MetroHarness {
class Server {
    SRWLOCK lock_=SRWLOCK_INIT;
    bool checked_=false,enabled_=false;
    DWORD owner_=0;ULONGLONG session_=0,next_=0;
    wchar_t marker_[MAX_PATH]={},request_[MAX_PATH]={},status_[MAX_PATH]={},temp_[MAX_PATH]={};
    ChargerCommand command_;
    HANDLE ownerHandle_=nullptr;
    ULONGLONG nextOwnerCheck_=0;
    DWORD ownerChanges_=0;
    bool BindOwner(DWORD thread){
        HANDLE handle=nullptr;
        if(!DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),
            &handle,SYNCHRONIZE,FALSE,0))return false;
        if(ownerHandle_){CloseHandle(ownerHandle_);++ownerChanges_;}
        ownerHandle_=handle;owner_=thread;
        const ULONGLONG now=GetTickCount64();
        session_=now>session_?now:session_+1;
        command_=ChargerCommand();next_=0;
        return true;
    }
    bool Path(wchar_t* dest,const wchar_t* name){
        wchar_t exe[MAX_PATH]={};const DWORD n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
        if(!n||n>=MAX_PATH)return false;
        wchar_t* slash=wcsrchr(exe,L'\\');if(!slash)return false;*slash=0;
        return swprintf_s(dest,MAX_PATH,L"%s\\VisualGestures\\%s",exe,name)>0;
    }
public:
    Server()=default;
    Server(const Server&)=delete;
    Server& operator=(const Server&)=delete;
    ~Server(){if(ownerHandle_)CloseHandle(ownerHandle_);}
    // Called on the existing native input dispatch thread. Never a worker-thread
    // native action. Other callers are rejected while the owner is alive. Metro
    // destroys its startup input thread; a signaled retained thread HANDLE is
    // required before rebinding on this same dispatch path (not a worker).
    template<class Snapshot,class Toggle>
    void Poll(Snapshot snapshot,Toggle toggle){
        if(!TryAcquireSRWLockExclusive(&lock_))return;
        struct Unlock { SRWLOCK* lock;~Unlock(){ReleaseSRWLockExclusive(lock);} } unlock{&lock_};
        const DWORD thread=GetCurrentThreadId();
        if(!checked_){
            checked_=true;
            enabled_=Path(marker_,L"enable_metro_test_harness.txt")
                &&Path(request_,L"metro_harness.request")&&Path(status_,L"metro_harness.json")
                &&Path(temp_,L"metro_harness.tmp")&&GetFileAttributesW(marker_)!=INVALID_FILE_ATTRIBUTES;
        }
        if(!enabled_)return;
        if(owner_==thread&&GetTickCount64()<next_)return;
        if(!ownerHandle_){if(!BindOwner(thread))return;}
        else if(owner_!=thread||WaitForSingleObject(ownerHandle_,0)==WAIT_OBJECT_0){
            // Include the signaled check for Windows thread-ID reuse. No timeout
            // or inactivity heuristic can transfer ownership from a live thread.
            const ULONGLONG checkNow=GetTickCount64();
            if(checkNow<nextOwnerCheck_)return;nextOwnerCheck_=checkNow+250;
            if(WaitForSingleObject(ownerHandle_,0)!=WAIT_OBJECT_0||!BindOwner(thread))return;
            // New session discards pending work and rejects the old request file.
        }
        const ULONGLONG now=GetTickCount64();if(now<next_)return;next_=now+250;
        const bool armed=GetFileAttributesW(marker_)!=INVALID_FILE_ATTRIBUTES;
        bool known=false,out=false;uint64_t player=0;
        const bool safe=armed&&snapshot(known,out,player);
        FILE*f=nullptr;
        if(!_wfopen_s(&f,request_,L"rb")&&f){
            unsigned long pid=0;unsigned long long session=0,id=0;unsigned action=99;char extra=0;
            char bytes[128]={};const size_t size=fread(bytes,1,sizeof(bytes)-1,f);
            const int fields=size<sizeof(bytes)-1?sscanf_s(bytes,"%lu %llu %llu %u %c",&pid,&session,&id,&action,&extra,1u):0;
            fclose(f);
            if(fields==4&&pid==GetCurrentProcessId()&&session==session_){
                if(action==2&&id==command_.Id())command_.Cancel();
                else if(action<2)command_.Begin(id,action==1,now,safe&&known,player);
            }
        }
        if(command_.Tick(now,safe,player,known,out)&&!toggle())command_.Refuse();
        if(!_wfopen_s(&f,temp_,L"wb")&&f){
            fprintf(f,"{\"schema\":1,\"build\":\"metro-harness-v1\",\"pid\":%lu,\"session\":%llu,\"owner_thread\":%lu,\"owner_changes\":%lu,\"tick_ms\":%llu,\"armed\":%s,\"safe\":%s,\"known\":%s,\"charger_out\":%s,\"command_id\":%llu,\"result\":\"%s\",\"toggle_requested\":%s}\n",
                GetCurrentProcessId(),session_,owner_,ownerChanges_,now,armed?"true":"false",safe?"true":"false",known?"true":"false",out?"true":"false",command_.Id(),Name(command_.State()),command_.Issued()?"true":"false");
            const bool ok=ferror(f)==0;const int closed=fclose(f);
            if(ok&&!closed)MoveFileExW(temp_,status_,MOVEFILE_REPLACE_EXISTING);
        }
        // Marker removal disarms for the remainder of this process.
        if(!armed)enabled_=false;
    }
};
}
