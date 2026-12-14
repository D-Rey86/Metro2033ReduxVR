#define NOMINMAX
#define METRO_SHARED_BODY_GRAB 1
#include <Windows.h>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentBodyFrame.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualMount.h"
#include "../ThirdParty/3Dmigoto/DirectX11/FilterTime.h"
static const BYTE* const sGasMaskDamageModule=nullptr;
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabGeometry.h"
static EquipmentLayout::Layout sEquipmentLayout;
static SRWLOCK sEquipmentGrabLock=SRWLOCK_INIT;
static EquipmentGrab::Settings sEquipmentGrabSettings;
static LONG sGasMaskVisualReady=1;
static bool sGasMaskVisualHeld=false;
static SRWLOCK sEquipmentLayoutLock=SRWLOCK_INIT;
static bool IsEquipmentCalibrationActive(){return false;}
static bool EquipmentMount(unsigned id,const EquipmentBody::Frame& body,EquipmentBody::Point anchor,float out[12]){
    (void)id;return body.ItemTransform(anchor,out); // neutral pose fixture; calibrated layouts have separate tests
}
struct Globals{unsigned frame_no=1;float vrEyeOffsetView[2][3]={};} globalState,*G=&globalState;
struct EquipmentSnapshot{EquipmentBody::Frame body;float head[12]={},left[12]={},right[12]={};bool leftValid=true,rightValid=true;unsigned frame=1,recenter=1;};
static EquipmentSnapshot sample;
static bool gameplay=true,menu=false,contactHit=true;
static float contactDepth=0;
namespace VRMenu{struct Settings{bool gamepadMode=false;};static Settings settings;bool IsOpen(){return menu;}Settings& GetSettings(){return settings;}}
static bool IsGameplayModeActive(){return gameplay;}
static bool GetEquipmentSnapshot(EquipmentSnapshot& s){s=sample;return true;}
static float TrackingWorldScale(){return 1;}
static bool IsLeftHandNearWeapon(){return false;}
static bool UpdateNativeFilterGesture(bool){return false;}
struct HandContactDescriptor{bool prologue=false;bool valid=true;unsigned frame=1,recenter=1,device=1;unsigned long long epoch=1;float controllerFromModel[12]={};float eyeOffset[3]={};};
static HandContactDescriptor sRenderedContact;
static SRWLOCK sRenderedContactLock=SRWLOCK_INIT;
static unsigned sChargerInputLeftIndex=1,sHealingInputRightIndex=2,sGasMaskVisualFrame=1;
static bool sGasMaskVisualKnown=true,sGasMaskVisualWorn=true;
static volatile PVOID sGasMaskStatePlayer=(void*)1;
static volatile LONG sPendingNativeFilterAction=0;
namespace FilterContactFixture {
static EquipmentBody::Point ContactHalfSize(bool prologue=false){return ChargerHandleGrab::ContactHalfSize(prologue);}
static bool ContactInHandle(const float*,const float*,const float*,const float*,float* r,bool=false){for(int i=0;i<12;++i)r[i]=(i==0||i==5||i==10)?1.f:0.f;r[11]=contactDepth;return contactHit;}
}
static bool EquipmentGrabHit(unsigned id,const float relative[12],EquipmentBody::Point half){return EquipmentGrab::Hit(id,relative,half,TrackingWorldScale(),EquipmentGrab::Settings());}
// Input-state fixture supplies a contact result. Submitted-palm conversion and
// provenance are tested independently in test_shared_body_grab.cpp.
static bool SharedRightBodyContactHit(const EquipmentSnapshot&,unsigned,EquipmentBody::Point,float* depth=nullptr){
    if(depth)*depth=contactDepth;
    return contactHit;
}
static bool TouchesVisibleGasMask(const EquipmentSnapshot&,bool,float*){return false;}
static bool SharedRightHandBox(const EquipmentSnapshot& s,float box[12],EquipmentBody::Point& half){
    std::memcpy(box,s.right,sizeof(s.right));half=ChargerHandleGrab::ContactHalfSize(false);return s.rightValid;
}
#define ChargerHandleGrab FilterContactFixture
bool GetFilterVisualTransform(float out[12],bool* grabbed,bool* selectedRight=nullptr);
#include "../ThirdParty/3Dmigoto/DirectX11/FilterVisualInput.inl"
#undef ChargerHandleGrab
static unsigned checks=0;
static void check_impl(bool b,int line){++checks;if(!b){std::printf("FAIL %u line %d\n",checks,line);std::exit(1);}}
#define check(b) check_impl((b),__LINE__)
static void chest(){const float m[12]={1,0,0,-.15f,0,1,0,1.45f,0,0,1,-.1f};memcpy(sample.left,m,sizeof(m));}
static bool tick(bool grip,bool blocked=false){++G->frame_no;sample.frame=sRenderedContact.frame=sGasMaskVisualFrame=G->frame_no;return UpdateFilterVisualInput(grip,blocked);}
int main(int argc,char** argv){
 check(!FilterTakesGrip(sample,true,true));
 sample.body.valid=true;sample.body.epoch=1;sample.body.origin={0,1.7f,0};
 const float h[12]={1,0,0,0,0,1,0,1.7f,0,0,1,0};memcpy(sample.head,h,sizeof(h));chest();SetFilterVisualReady(true);
 check(!tick(false));
 check(FilterTakesGrip(sample,true,false)&&!FilterTakesGrip(sample,true,true));
 // The mask wins a tie and loses when the filter lies deeper.
 check(MaskWinsFilterContact(sample,true,contactDepth));
 check(!MaskWinsFilterContact(sample,true,contactDepth+.01f));
 check(tick(true));bool held=false;float pose[12];check(GetFilterVisualTransform(pose,&held)&&held);
 check(sPendingNativeFilterAction==0);check(tick(true));check(sPendingNativeFilterAction==0);
 sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));check(sPendingNativeFilterAction==0);
 float angle=25.f*3.14159265f/180.f;sample.left[0]=sample.left[10]=cosf(angle);sample.left[2]=sinf(angle);sample.left[8]=-sinf(angle);
 check(tick(true));check(sPendingNativeFilterAction==1);check(!GetFilterVisualTransform(pose,&held));
 sPendingNativeFilterAction=0;check(tick(true));check(sPendingNativeFilterAction==0);
 check(!tick(false));check(GetFilterVisualTransform(pose,&held)&&!held);
 chest();check(tick(true));check(!tick(true,true));check(!tick(true));check(!tick(false));
 contactHit=false;check(!tick(true));check(!tick(false));contactHit=true;
 check(tick(true));menu=true;check(!tick(true));menu=false;check(!tick(true));check(!tick(false));
 check(tick(true));sample.body.epoch=2;sRenderedContact.epoch=2;check(!tick(true));check(!tick(false));
 check(tick(true));sGasMaskVisualKnown=false;check(!tick(true));sGasMaskVisualKnown=true;check(!tick(true));check(!tick(false));
 sGasMaskVisualKnown=false;check(!tick(true));check(!tick(false));
 sGasMaskVisualKnown=true;sGasMaskStatePlayer=nullptr;check(!tick(true));check(!tick(false));
 sGasMaskStatePlayer=(void*)1;
 sGasMaskVisualWorn=false;check(tick(true));check(sPendingNativeFilterAction==0);
 check(GetFilterVisualTransform(pose,&held)&&held);
 sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
 sample.left[0]=sample.left[10]=cosf(angle);sample.left[2]=sinf(angle);sample.left[8]=-sinf(angle);
 check(tick(true));check(sPendingNativeFilterAction==0); // bare face cannot consume a spare
 check(!tick(false));check(GetFilterVisualTransform(pose,&held)&&!held);
 sGasMaskVisualWorn=true;
 auto reset=[&](){tick(false);sPendingNativeFilterAction=0;memcpy(sample.head,h,sizeof(h));chest();contactDepth=0;};
 auto turn=[](float* m,float degrees){const float a=degrees*3.14159265f/180.f;m[0]=m[10]=cosf(a);m[2]=sinf(a);m[8]=-sinf(a);};
 const int scenario=argc>1?atoi(argv[1]):0;
 if(!scenario||scenario==1){
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
  // Equal head and hand yaw must not cancel a real wrist turn.
  turn(sample.head,25);turn(sample.left,25);check(tick(true));check(sPendingNativeFilterAction==1);
 }
 if(!scenario||scenario==2){
  reset();sample.left[7]-=.06f;check(tick(true));sample.left[7]=1.50f;sample.left[11]=-.2f;check(tick(true));
  // The held item is 6cm above the controller, inside the mouth volume.
  turn(sample.left,25);check(tick(true));check(sPendingNativeFilterAction==1);
 }
 if(!scenario||scenario==3){
  reset();contactDepth=.08f;check(tick(true));check(GetFilterVisualTransform(pose,&held)&&held);
  reset();contactDepth=-.06f;check(!tick(true));
  reset();contactDepth=.10f;check(!tick(true)); // resized bounds preserve their original centre
 }
 if(!scenario||scenario==4){
  reset();check(tick(true));sample.left[7]=1.535f;sample.left[11]=-.2f;check(tick(true));
  // Small positional drift while twisting must not require another insertion.
  sample.left[7]=1.51f;turn(sample.left,25);check(tick(true));check(sPendingNativeFilterAction==1);
 }
 if(!scenario||scenario==5){
  reset();check(tick(true));sample.left[7]=1.515f;sample.left[11]=-.2f;check(tick(true));
  turn(sample.left,25);check(tick(true));check(sPendingNativeFilterAction==0);
  sample.left[7]=1.6f;check(tick(true));check(sPendingNativeFilterAction==1);
 }
 if(!scenario){
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
  turn(sample.head,25);check(tick(true));check(sPendingNativeFilterAction==0); // head turn alone
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
  sample.left[7]=1.2f;turn(sample.left,30);check(tick(true));check(sPendingNativeFilterAction==0); // away from mouth
 }
 if(!scenario){
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
  turn(sample.left,-25);check(tick(true));check(sPendingNativeFilterAction==1);
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;turn(sample.left,25);
  check(tick(true));check(sPendingNativeFilterAction==1); // crossing and twist in the same frame
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
  ++sample.recenter;turn(sample.left,25);check(!tick(true));check(sPendingNativeFilterAction==0);
  sRenderedContact.recenter=sample.recenter;
  reset();check(tick(true));sample.leftValid=false;check(!tick(true));sample.leftValid=true;
  check(!tick(true));check(sPendingNativeFilterAction==0);
  reset();check(tick(true));sample.left[7]=1.6f;sample.left[11]=-.2f;check(tick(true));
  ++sChargerInputLeftIndex;turn(sample.left,25);check(!tick(true));check(sPendingNativeFilterAction==0);
 }
 if(!scenario){
  reset();check(!tick(false));memcpy(sample.right,sample.left,sizeof(sample.right));sample.leftValid=false;
  auto rightTick=[&](bool grip,bool blocked=false){++G->frame_no;sample.frame=sGasMaskVisualFrame=G->frame_no;return UpdateFilterVisualInput(grip,blocked,-1,true);};
  check(!rightTick(false));check(rightTick(true));check(GetFilterVisualTransform(pose,&held)&&held);
  const float initialX=pose[3];sample.right[3]+=.2f;check(rightTick(true));
  check(GetFilterVisualTransform(pose,&held)&&std::abs(pose[3]-initialX-.2f)<1e-5f);
  sample.right[3]=-.15f;sample.right[7]=1.6f;sample.right[11]=-.2f;
  check(rightTick(true));turn(sample.right,25);check(rightTick(true));check(sPendingNativeFilterAction==2);
  sPendingNativeFilterAction=0;check(rightTick(true));check(sPendingNativeFilterAction==0);
  check(!rightTick(false));chest();memcpy(sample.right,sample.left,sizeof(sample.right));check(rightTick(true));
  ++sHealingInputRightIndex;check(!rightTick(true));check(!rightTick(false));check(rightTick(true));
  sample.rightValid=false;check(!rightTick(true));sample.rightValid=true;check(!rightTick(true));
  check(!rightTick(false));check(rightTick(true));check(!rightTick(true,true));check(!rightTick(true));check(!rightTick(false));
 }
 std::printf("PASS %u actual filter input acquisition/twist/one-shot/cancellation checks\n",checks);
}
