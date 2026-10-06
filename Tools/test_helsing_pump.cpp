#include "../ThirdParty/3Dmigoto/DirectX11/HelsingPumpGeometry.h"
#include <cstdio>
#include <cstdlib>
static unsigned checks=0;
static void check(bool value){++checks;if(!value){std::fprintf(stderr,"check %u failed\n",checks);std::exit(1);}}
int main(){
 using namespace NativeVisualReplay;
 // Capture-derived rear mechanism and long sliding sleeve. Every measured
 // section acquires, follows its full travel and releases when moved away.
 float hand[12]={1,0,0,0,0,1,0,-.0168457f,0,0,1,.15472412f};
 const EquipmentBody::Point half={.003f,.003f,.003f};
 check(HelsingPump::Touches(hand,half));
 hand[7]=.0281982f;check(HelsingPump::Touches(hand,half));
 hand[7]=-.0168457f;hand[11]=.30f;check(HelsingPump::Touches(hand,half));
 const float acquisition[5]={.1300048828125f,.15472412f,.179443359375f,.30f,.4061279296875f};
 for(float startZ:acquisition)for(unsigned i=0;i<=100;++i){
  const float distance=HelsingPump::Travel*i/100;
  hand[11]=startZ+distance;
  check(HelsingPump::Touches(hand,half,distance));
  hand[3]=.08f;check(!HelsingPump::Touches(hand,half,distance));hand[3]=0;
  check(fabsf(HelsingPump::Distance(HelsingPump::Measure(distance))-distance)<1e-7f);
  const float root[12]={0,0,1,.2f,1,0,0,-.3f,0,1,0,.4f};
  float bone[12];memcpy(bone,root,sizeof(bone));HelsingPump::Slide(root,distance,bone);
  for(unsigned r=0;r<3;++r){check(fabsf(bone[r*4+3]-root[r*4+3]-root[r*4+2]*distance)<1e-7f);
   for(unsigned c=0;c<3;++c)check(bone[r*4+c]==root[r*4+c]);}
 }
 hand[11]=.43f;check(!HelsingPump::Touches(hand,half));
 hand[11]=.10f;check(!HelsingPump::Touches(hand,half));
 // The section union does not fill the space above the front sleeve or widen
 // the rear section to match the sleeve.
 hand[11]=.30f;hand[7]=.03f;check(!HelsingPump::Touches(hand,half));
 hand[11]=.15f;hand[7]=-.0168457f;hand[3]=.027f;check(!HelsingPump::Touches(hand,half));hand[3]=0;
 PneumaticPump::Stroke s;
 const float start=HelsingPump::Measure(.15472412f);
 check(!s.Update(true,true,true,start));check(s.held);
 check(!s.Update(true,true,true,start+HelsingPump::Measure(HelsingPump::Travel*.5f)));
 check(!s.Update(true,true,true,start));
 check(!s.Update(true,true,true,start+HelsingPump::Measure(HelsingPump::Travel)));
 check(s.Update(true,true,true,start));check(!s.Update(true,true,true,start));
 s.Update(true,true,true,start+HelsingPump::Measure(HelsingPump::Travel));s.Update(false,true,true,start);
 check(!s.held&&!s.opened);
 check(!s.Update(true,true,true,start));s.Update(true,false,true,start);check(!s.held);
 check(!s.Update(true,true,true,start));check(!s.held);
 std::printf("PASS %u Helsing geometry/interaction checks\n",checks);
}
