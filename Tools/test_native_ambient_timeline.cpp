#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualAmbientTimeline.h"
#include <cassert>
int main() {
 using namespace NativeVisualAmbientTimeline;
 Recorder r; Entry e;
 assert(r.Tick(true,1,0)==-1); r.Learn(100);
 assert(r.Tick(true,10,3099)==-1);
 assert(r.Tick(true,11,3100)==-1);
 assert(r.Tick(true,12,3110)==0);
 e.frame=11;r.Add(0,e);assert(r.Count(0)==0);
 e.frame=12;for(int i=0;i<257;++i)r.Add(0,e);
 assert(r.Count(0)==256);
 assert(r.Tick(true,13,3120)==-1);assert(!r.Done());
 assert(r.Tick(false,14,4000)==-1);
 assert(r.Tick(false,15,7000)==-1);
 assert(r.Tick(false,16,7010)==1);
 e.frame=16;r.Add(1,e);assert(r.Count(1)==1);
 assert(r.Tick(false,17,7020)==-1);assert(r.Done());
 assert(r.Write(L"Builds/native-ambient-timeline-20260926/test-timeline.json"));
 Recorder empty;empty.Learn(0);empty.Tick(true,1,3000);
 empty.Tick(true,3,4000);empty.Tick(false,4,5000);
 empty.Tick(false,5,8000);empty.Tick(false,7,9000);
 assert(empty.Done());assert(empty.Count(0)==0 && empty.Count(1)==0);
 Recorder timeout;timeout.Learn(0);timeout.Tick(true,1,120001);assert(timeout.Done());
 Recorder reset;reset.Learn(0);reset.Tick(false,1,1);reset.Tick(true,2,1000);
 reset.Tick(false,3,2000);assert(reset.Tick(false,4,4000)==-1);
 assert(reset.Tick(false,5,5000)==-1);assert(reset.Tick(false,6,5010)==1);
 std::puts("Ambient timeline timing, bounds, empty-frame, expiry and serialization tests passed.");
}
