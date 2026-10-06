#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerPhaseObservation.h"
#include <cstdlib>
#include <memory>
using namespace NativeChargerPhaseObservation;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
static void Learn(Recorder& r){for(unsigned i=0;i<6;++i)r.Native(1,i,100);}
int main(){
    std::unique_ptr<Recorder> r(new Recorder);
    Check(r->Tick(true,true,1,5000)==-1);
    r->Native(1,0,100);for(unsigned i=1;i<6;++i)r->Native(2,i,100);
    Check(r->Tick(true,true,3,5000)==-1); // mixed-frame acquisition cannot arm
    r.reset(new Recorder);Learn(*r);
    Check(r->Tick(true,true,3,3100)==-1);
    Check(r->Tick(true,true,4,3110)==0);
    Entry e;e.frame=4;r->Add(0,e);Check(r->Count(0)==1);
    Check(r->Tick(true,true,5,3120)==-1);
    Check(r->Tick(true,false,6,4000)==-1);
    Check(r->Tick(true,true,7,4800)==-1); // redraw cancels away timer
    Check(r->Tick(true,false,8,4900)==-1);
    Check(r->Tick(true,false,9,5899)==-1);
    Check(r->Tick(true,false,10,5900)==-1);
    Check(r->Tick(true,false,11,5910)==1);
    e.frame=11;r->Add(1,e);
    Check(r->Tick(true,false,12,5920)==-1&&r->Done());
    Check(r->Count(1)==1&&!r->Changed(0)&&!r->Changed(1));
    FILE*f=nullptr;Check(tmpfile_s(&f)==0&&f);Check(r->Write(f));std::fclose(f);
    r.reset(new Recorder);Learn(*r);r->Tick(true,true,2,3100);
    Check(r->Tick(false,false,3,3110)==-1&&r->Changed(0));
    e.frame=3;for(unsigned i=0;i<8193;++i)r->Add(0,e);
    Check(r->Count(0)==8192&&r->Overflow(0));
    Check(r->Tick(true,true,4,90200)==-1&&r->Done());
    r.reset(new Recorder);Learn(*r);
    Check(r->Tick(true,false,5,5000)==-1); // no early away sample
    Check(!r->Write(nullptr));
    std::printf("PASS: %u bounded phase-observer checks\n",checks);
}
