#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerAnimationObservation.h"
#include <cassert>
int main(){
    using NativeChargerAnimationObservation::Recorder;
    float palette[160]={};Recorder r;
    r.Frame(0,0,true,false,false,0);assert(!r.NeedBody());
    r.Frame(100,1,true,true,false,0);assert(r.NeedBody());
    r.Pass(0);r.Body(0,palette,sizeof(palette));assert(r.NeedBody());
    r.Body(1,palette,sizeof(palette));assert(!r.NeedBody());
    r.Pass(5);r.Frame(150,2,true,true,true,1);assert(r.Count()==1&&!r.NeedBody());
    r.Frame(200,3,true,true,false,1);assert(r.NeedBody());
    r.Frame(300,4,true,false,false,1);assert(!r.Done());
    r.Frame(3299,5,true,false,false,1);assert(!r.Done());
    r.Frame(3300,6,true,false,false,1);assert(r.Done());
    assert(r.Write(L"Builds/native-visual-replay-tests/animation-observer-test.json"));
    Recorder bounded;
    for(unsigned i=0;i<=301;++i)bounded.Frame(i*100,i,true,true,false,i?1:0);
    assert(bounded.Done()&&bounded.Count()==300);
    // Reproduce short no-pump session: it must not consume the capture.
    Recorder early;early.Frame(0,0,false,false,false,0);
    early.Frame(100,1,true,true,false,0);early.Frame(1700,2,true,false,false,0);
    early.Frame(4800,3,true,false,false,0);assert(!early.Done()&&early.Count()==0);
    // A native serial change detects a pump even if trigger samples miss it.
    early.Frame(10000,4,true,true,false,0);early.Frame(11000,5,true,true,false,1);
    early.Frame(12000,6,true,false,false,1);early.Frame(14000,7,true,true,false,1);
    early.Frame(15500,8,true,true,false,2);assert(!early.Done());
    early.Frame(16000,9,true,false,false,2);early.Frame(18999,10,true,false,false,2);
    assert(!early.Done());early.Frame(19000,11,true,false,false,2);assert(early.Done());
    Recorder idle;idle.Frame(0,0,false,true,false,0);assert(!idle.NeedBody());
    idle.Frame(100,1,true,true,false,0);idle.Frame(30100,2,true,true,false,0);
    assert(!idle.Done()&&idle.Count()==0);
    std::puts("PASS: animation freshness/bounds; premature-session, native-pump, redraw-tail and unknown-state regressions.");
}
