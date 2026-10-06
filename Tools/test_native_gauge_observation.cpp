#include "../ThirdParty/3Dmigoto/DirectX11/NativeGaugeObservation.h"
#include <cassert>
int main(){
    NativeGaugeObservation::Recorder r;NativeGaugeObservation::Sample s;
    assert(!r.Due(0));r.Start(1000);assert(r.Due(1000));
    s.valid=true;s.needle[0]=1;s.root[0]=1;r.Add(1000,s);
    assert(r.Count()==1);assert(!r.Due(1099));assert(r.Due(1100));r.Add(1100,s);
    r.Tick(true,1200);assert(!r.Done());r.Tick(false,1300);assert(r.Done());
    assert(!r.Due(1500));assert(r.Write(L"Builds/native-charger-gauge-observation-20260926/test-gauge.json"));
    NativeGaugeObservation::Recorder bounded;bounded.Start(0);
    for(unsigned i=0;i<400;++i){bounded.Tick(true,i*100);bounded.Add(i*100,s);}
    assert(bounded.Done());assert(bounded.Count()==300);
    std::puts("PASS: gauge timing, holster, timeout, bounds and serialization tests");
}
