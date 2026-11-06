#define NOMINMAX
#include "../ThirdParty/3Dmigoto/DirectX11/WorldStaticNative.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"resource access check %u failed\n",checks);std::exit(1);}}
struct Locks {CRITICAL_SECTION render,archive,cache;};
static void Increment(void* p){++*static_cast<unsigned*>(p);}
static void Fault(void*){RaiseException(0xe0424242,0,0,nullptr);}
static bool FaultTest(Locks& l){
    __try {WorldStaticResourceAccess::Try(&l.archive,&l.cache,Fault,nullptr);}
    __except(GetExceptionCode()==0xe0424242?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){return true;}
    return false;
}
static bool OtherThreadCanEnter(CRITICAL_SECTION& section){
    bool result=false;std::thread t([&](){result=TryEnterCriticalSection(&section)!=0;if(result)LeaveCriticalSection(&section);});t.join();return result;
}
struct Token {unsigned char prefix[8]={};LONG references=1;};
static Token tokens[2];static void* loadedObject=nullptr;static unsigned loads=0;
static void* Lookup(void*,void** result,const void*){++loads;*result=loadedObject;if(loadedObject)InterlockedIncrement(reinterpret_cast<LONG*>(static_cast<unsigned char*>(loadedObject)+0xc));return result;}
struct Callback {void* opaque;void(*call)(void*,const unsigned char*);};
static bool SpatialQuery(const void*,const Callback* callback,unsigned,unsigned,const void*,const void*){
    auto& cache=*static_cast<WorldStaticNative::Cache*>(callback->opaque);
    for(auto& token:tokens){WorldStaticNative::Candidate c;InterlockedIncrement(&token.references);c.name=&token;cache.candidates[cache.count++]=c;}
    return true;
}
static void Jump(unsigned char* at,void* target){at[0]=0x48;at[1]=0xb8;std::memcpy(at+2,&target,8);at[10]=0xff;at[11]=0xe0;}

int main(){
    Locks l;InitializeCriticalSection(&l.render);InitializeCriticalSection(&l.archive);InitializeCriticalSection(&l.cache);
    unsigned calls=0;
    Check(WorldStaticResourceAccess::Try(&l.archive,&l.cache,Increment,&calls)&&calls==1);
    EnterCriticalSection(&l.archive);EnterCriticalSection(&l.cache);
    Check(WorldStaticResourceAccess::Try(&l.archive,&l.cache,Increment,&calls)&&calls==2);
    Check(l.archive.RecursionCount==1&&l.cache.RecursionCount==1);
    LeaveCriticalSection(&l.cache);LeaveCriticalSection(&l.archive);
    // Recreate the captured cycle deterministically: the render owner tries
    // loading while a streaming worker owns archive and wants render.
    for(unsigned trial=0;trial<100;++trial){
        HANDLE held=CreateEventW(nullptr,TRUE,FALSE,nullptr),done=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        Check(held&&done);EnterCriticalSection(&l.render);
        std::thread streaming([&](){EnterCriticalSection(&l.archive);SetEvent(held);EnterCriticalSection(&l.render);LeaveCriticalSection(&l.render);LeaveCriticalSection(&l.archive);SetEvent(done);});
        Check(WaitForSingleObject(held,2000)==WAIT_OBJECT_0);
        const auto before=calls;Check(!WorldStaticResourceAccess::Try(&l.archive,&l.cache,Increment,&calls)&&calls==before);
        LeaveCriticalSection(&l.render);Check(WaitForSingleObject(done,2000)==WAIT_OBJECT_0);streaming.join();
        Check(WorldStaticResourceAccess::Try(&l.archive,&l.cache,Increment,&calls)&&calls==before+1);
        CloseHandle(held);CloseHandle(done);
    }
    HANDLE held=CreateEventW(nullptr,TRUE,FALSE,nullptr),release=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    std::thread cacheOwner([&](){EnterCriticalSection(&l.cache);SetEvent(held);WaitForSingleObject(release,2000);LeaveCriticalSection(&l.cache);});
    Check(WaitForSingleObject(held,2000)==WAIT_OBJECT_0);
    Check(!WorldStaticResourceAccess::Try(&l.archive,&l.cache,Increment,&calls));
    Check(OtherThreadCanEnter(l.archive));SetEvent(release);cacheOwner.join();CloseHandle(held);CloseHandle(release);
    Check(FaultTest(l));Check(OtherThreadCanEnter(l.archive)&&OtherThreadCanEnter(l.cache));

    // Execute the actual production Gather retry/cache logic with bounded
    // native stubs; no game/runtime is needed for this synchronization fixture.
    auto image=static_cast<unsigned char*>(VirtualAlloc(nullptr,0xe00000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));Check(image!=nullptr);
    Jump(image+0x73b810,reinterpret_cast<void*>(&Lookup));Jump(image+0x8f4d90,reinterpret_cast<void*>(&SpatialQuery));
    auto archive=reinterpret_cast<CRITICAL_SECTION*>(image+0xd04268);InitializeCriticalSection(archive);
    alignas(8) unsigned char manager[0x110]={},nativeCache[0x40]={},player[0x20]={},space[8]={},object[0x30]={};
    auto cacheLock=reinterpret_cast<CRITICAL_SECTION*>(nativeCache+0x10);InitializeCriticalSection(cacheLock);
    *reinterpret_cast<void**>(image+0xd02310)=manager;*reinterpret_cast<void**>(manager+0x108)=nativeCache;
    *reinterpret_cast<void**>(player+0x18)=space;*reinterpret_cast<void**>(space)=image+0xc1a6d0;
    WorldCollisionNative::Context native;native.game=image;native.player=player;native.scene.object=space;
    auto cache=new WorldStaticNative::Cache;cache->game=image;cache->attempted=cache->supported=true;cache->space=space;cache->scene=space;
    auto refs=reinterpret_cast<LONG*>(object+0xc);*refs=2;
    // A cached resource must remain usable when a DIFFERENT resource is busy.
    cache->resources[0].name=&tokens[0];InterlockedIncrement(&tokens[0].references);
    cache->resources[0].object=object;cache->resources[0].ready=true;
    WorldStaticContact::Bounds region;region.Include({0,0,0},1);
    held=CreateEventW(nullptr,TRUE,FALSE,nullptr);release=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    std::thread busy([&](){EnterCriticalSection(archive);SetEvent(held);WaitForSingleObject(release,2000);LeaveCriticalSection(archive);});
    Check(WaitForSingleObject(held,2000)==WAIT_OBJECT_0);
    Check(cache->Gather(native,1,region,0));Check(loads==0);
    Check(cache->candidates[0].resource==object&&cache->candidates[1].resource==nullptr);
    Check(!cache->resources[1].ready&&cache->resources[1].name==&tokens[1]);
    Check(cache->Gather(native,1,region,0)&&loads==0); // same-frame reuse
    SetEvent(release);busy.join();CloseHandle(held);CloseHandle(release);
    loadedObject=object;
    Check(cache->Gather(native,2,region,0)&&loads==1&&cache->resources[1].ready);
    Check(cache->candidates[1].resource==object&&*refs==3);
    Check(cache->Gather(native,3,region,0)&&loads==1);
    cache->Reset();Check(*refs==1&&tokens[0].references==1&&tokens[1].references==1);
    Check(cache->count==0&&!cache->space&&!cache->scene);
    // A completed missing-file lookup IS negative cached, unlike contention.
    loadedObject=nullptr;
    Check(cache->Gather(native,4,region,0)&&loads==3&&cache->resources[0].ready&&cache->resources[1].ready);
    Check(cache->Gather(native,5,region,0)&&loads==3);
    cache->Reset();Check(tokens[0].references==1&&tokens[1].references==1);
    delete cache;DeleteCriticalSection(cacheLock);DeleteCriticalSection(archive);VirtualFree(image,0,MEM_RELEASE);
    DeleteCriticalSection(&l.cache);DeleteCriticalSection(&l.archive);DeleteCriticalSection(&l.render);
    std::printf("World static resource access: %u checks passed\n",checks);
}
