#include "../ThirdParty/3Dmigoto/DirectX11/ChargerReleaseTrace.h"
#include <cassert>
int main(){
    ChargerReleaseTrace::Recorder r;
    r.Add(0,1,0,0,0,0);assert(!r.Started());r.Start(100);
    r.Add(100,1,1,1,0,1);r.Add(300,4,0,0,0,0);
    r.Tick(301,true,false);assert(!r.Done());r.Add(400,2,76,1,0,0);
    r.Tick(800,true,false);assert(!r.Done());r.Tick(801,true,false);assert(r.Done());
    r.Add(900,99,0,0,0,0);
    assert(r.Write(L"Builds/charger-release-trace-20260926/test-trace.json"));
    ChargerReleaseTrace::Recorder limit;limit.Start(0);
    for(int i=0;i<1100;++i)limit.Add(i,1,i,0,0,0);
    limit.Tick(30000,false,false);assert(limit.Done());
    assert(limit.Write(L"Builds/charger-release-trace-20260926/test-overflow.json"));
    std::puts("PASS: charger input trace arming, release tail, timeout and bounds");
}
