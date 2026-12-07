#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <initializer_list>
#include "../ThirdParty/3Dmigoto/DirectX11/HealingGeometry.h"
#if defined(METRO_SHARED_BODY_GRAB)
#include "../ThirdParty/3Dmigoto/DirectX11/HealingRightGrip.h"
#endif
#include "../ThirdParty/3Dmigoto/DirectX11/PrologueHandContact.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayout.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabGeometry.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRTutorials.h"
static void QueueTutorial(VRTutorials::Tip){}
#include "../ThirdParty/3Dmigoto/DirectX11/GameplayHaptics.h"
static void QueueInteractionHaptic(unsigned,GameplayHaptics::Interaction){}
static bool IsEquipmentCalibrationActive(){return false;}
static bool EquipmentMount(unsigned id,const EquipmentBody::Frame& body,EquipmentBody::Point anchor,float out[12]){
    static EquipmentLayout::Layout layout;return EquipmentLayout::Pose(layout,id,body,anchor,out);
}
struct Globals{unsigned frame_no=1;float vrEyeOffsetView[2][3]={};float vrViewCorrection3x4[12]={1,0,0,0,0,1,0,0,0,0,1,0};} globalState,*G=&globalState;
struct EquipmentSnapshot{EquipmentBody::Frame body;float head[12]={},left[12]={},right[12]={};bool leftValid=true,rightValid=true;unsigned frame=1,recenter=1;};
static EquipmentSnapshot sample;
static bool gameplay=true,menu=false,contactHit=true;
namespace VRMenu{struct Settings{bool gamepadMode=false;};static Settings settings;bool IsOpen(){return menu;}Settings& GetSettings(){return settings;}}
static bool IsGameplayModeActive(){return gameplay;}
static bool GetEquipmentSnapshot(EquipmentSnapshot& s){s=sample;return true;}
static float testScale=1;static float TrackingWorldScale(){return testScale;}
static bool IsLeftHandNearWeapon(){return false;}
// Let the fixture control the rendered palm contact independently of the
// measured equipment bounds used for direct controller contact.
#define ChargerHandleGrab FixtureHealingHandContact
struct HandContactDescriptor{bool prologue=false;bool valid=true;unsigned frame=1,recenter=1,device=1;unsigned long long epoch=1;float controllerFromModel[12]={};float eyeOffset[3]={};};
static HandContactDescriptor sRenderedContact;
static SRWLOCK sRenderedContactLock=SRWLOCK_INIT;
static unsigned sChargerInputLeftIndex=1,sHealingInputRightIndex=2,sGasMaskVisualFrame=1;
static bool sGasMaskVisualKnown=true;
static unsigned char playerBytes[0xc00]={},equipmentBytes[0x100]={},itemBytes[0x1000]={};
static const BYTE* equipmentVtable[0x40]={};static const BYTE* itemVtable[0x100]={};
static volatile PVOID sGasMaskStatePlayer=playerBytes;
static bool ResolveMetroPlayer(void** p){*p=(void*)sGasMaskStatePlayer;return *p!=nullptr;}
namespace ChargerHandleGrab{EquipmentBody::Point ContactHalfSize(bool=false){return {.0933529883f,.0668527393f,.0443786119f};}bool ContactInHandle(const float*,const float*,const float*,const float*,float* r,bool=false){for(int i=0;i<12;++i)r[i]=(i==0||i==5||i==10)?1.f:0.f;return contactHit;}}
static bool EquipmentGrabHit(unsigned id,const float m[12],EquipmentBody::Point h){return id==EquipmentLayout::Syringes&&HealingVisual::PickupOverlap(m,h);}
bool GetHealingVisualTransforms(float out[5][12],unsigned* visible,int* held,bool* selectedRight=nullptr);
#if defined(METRO_SHARED_BODY_GRAB)
namespace ChargerHandleGrab{const float* ModelFromContactBox(bool){static const float m[12]={1,0,0,0,0,1,0,0,0,0,1,0};return m;}}
static bool sharedBoxFresh=true;
static bool HealingArmContact(const EquipmentSnapshot&,unsigned,EquipmentBody::Point){return false;}
static bool SharedRightHandBox(const EquipmentSnapshot& s,float out[12],EquipmentBody::Point& half){
    if(!s.rightValid||!sharedBoxFresh)return false;
    memcpy(out,s.right,48);half={.025f,.02f,.02f};return true;
}
#endif
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_PHYSICAL_THROWABLES)
static bool fixtureThrowableWins=false;
static unsigned throwableQueries=0;
static bool ThrowableWinsSyringeContact(const EquipmentSnapshot&,unsigned hand,int slot){
    if(hand!=0||slot<0)std::abort();++throwableQueries;return fixtureThrowableWins;
}
#endif
static unsigned PrimaryRenderEye(){return 0;}
#include "../ThirdParty/3Dmigoto/DirectX11/HealingVisualInput.inl"
#undef ChargerHandleGrab
#if defined(METRO_SHARED_BODY_GRAB)
static bool PublishHealingRightGrip(const float parent[12],const float modelGrip[12]){
    SharedBodyGrab::Contact identity;float controllerModel[12]={},point[3],zero[3]={};
    identity.valid=sample.rightValid&&SharedBodyGrab::ControllerPoint(sample.right,sample.head,
        G->vrViewCorrection3x4,G->vrEyeOffsetView[0],testScale,parent,zero,point,controllerModel);
    identity.frame=sample.frame;identity.epoch=sample.body.epoch;
    identity.recenter=sample.recenter;identity.device=sHealingInputRightIndex;
    return StoreHealingRightGrip(identity,controllerModel,modelGrip,testScale);
}
#endif
static unsigned checks=0;
static void check_impl(bool b,unsigned line){++checks;if(!b){std::printf("FAIL %u line %u\n",checks,line);std::exit(1);}}
#define check(b) check_impl((b),__LINE__)
static unsigned& bits(){return *(unsigned*)(itemBytes+0x478);}
static void chest(){const float m[12]={1,0,0,.12f,0,1,0,1.45f,0,0,1,-.1f};memcpy(sample.left,m,sizeof(m));}
static float rightPalmOffset=0;
static bool publishRight=true;
static bool tick(bool grip,bool blocked=false,bool trigger=false){
    ++G->frame_no;sample.frame=sRenderedContact.frame=sGasMaskVisualFrame=G->frame_no;
    if(publishRight){
        sHealingRightKnown=true;sHealingRightFrame=G->frame_no;sHealingRightEpoch=sample.body.epoch;
        sHealingRightRecenter=sample.recenter;sHealingRightDevice=sHealingInputRightIndex;
        for(unsigned i=0;i<3;++i){sHealingRightBounds[i]=-.05f;sHealingRightBounds[i+3]=.05f;}
        sHealingRightBounds[0]+=rightPalmOffset;sHealingRightBounds[3]+=rightPalmOffset;
    }
    return UpdateHealingVisualInput(grip,blocked,trigger);
}
static void prepareStroke(){
    const float m[12]={1,0,0,.12f,0,0,-1,1.2f,0,1,0,-.4f};memcpy(sample.left,m,sizeof(m));
    check(tick(true));check(!sHealingRequestedPlayer);
}
int main(){
    check(NativeVisualReplay::MountInverse(HealingVisual::ModelFromGrip(),sRenderedContact.controllerFromModel));
    float overlap[12]={1,0,0,.06f,0,1,0,0,0,0,1,0};
    check(HealingVisual::PickupOverlap(overlap,ChargerHandleGrab::ContactHalfSize()));
    overlap[3]=.2f;check(!HealingVisual::PickupOverlap(overlap,ChargerHandleGrab::ContactHalfSize()));
    DispatchPendingHealingAction();
    *(BYTE**)(playerBytes+0xb70)=equipmentBytes;*(unsigned*)(equipmentBytes+0xe8)=1;
    *(const BYTE***)(equipmentBytes)=equipmentVtable;equipmentVtable[0xc8/8]=sHealingNativeBase+0x4f70d0;
    *(BYTE**)(equipmentBytes+0x70)=itemBytes+0x430;*(const BYTE***)(itemBytes+0x430)=itemVtable;
    itemVtable[0x448/8]=sHealingNativeBase+0x1d6440;bits()=31;
    unsigned value=0;check(ReadHealingInventory(playerBytes,&value)&&value==31);check(HealingVisual::Count(value)==5);
    bits()=27;check(ReadHealingInventory(playerBytes,&value)&&HealingVisual::Count(value)==4);
    bits()=32;check(!ReadHealingInventory(playerBytes,&value));bits()=31;
    itemVtable[0x448/8]=nullptr;check(!ReadHealingInventory(playerBytes,&value));itemVtable[0x448/8]=sHealingNativeBase+0x1d6440;
    *(unsigned*)(equipmentBytes+0xe8)=0;check(!ReadHealingInventory(playerBytes,&value));*(unsigned*)(equipmentBytes+0xe8)=1;
    sample.body.valid=true;sample.body.epoch=1;sample.body.origin={0,1.7f,0};
    const float h[12]={1,0,0,0,0,1,0,1.7f,0,0,1,0};memcpy(sample.head,h,sizeof(h));
    sample.right[0]=sample.right[5]=sample.right[10]=1;sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;chest();SetHealingVisualReady(true);
    // Render/input agreement with actual grip, nonzero eye offset, and world scales.
    float savedContact[12];memcpy(savedContact,sRenderedContact.controllerFromModel,sizeof(savedContact));
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    memcpy(sRenderedContact.controllerFromModel,identity,sizeof(identity));
    for(float scale : {0.75f,1.f,1.5f}){
        testScale=scale;sRenderedContact.eyeOffset[0]=.032f;
        float grip[12],headGrip[12],controller[12],expected[12];
        check(HealingFixedGrip(sample,grip));
        check(NativeVisualReplay::TrackingItemToHead(sample.head,grip,scale,headGrip));
        check(NativeVisualReplay::TrackingItemToHead(sample.head,sample.left,scale,controller));
        NativeVisualReplay::MountMultiply(controller,HealingVisual::ModelFromGrip(),expected);
        for(unsigned r=0;r<3;++r)expected[r*4+3]+=sRenderedContact.eyeOffset[r];
        for(unsigned j=0;j<12;++j)check(fabsf(expected[j]-headGrip[j])<1e-5f);
    }
    {
        sRenderedContact.prologue=true;
        float grip[12],headGrip[12],controller[12],prologueHand[12],expected[12];
        check(HealingFixedGrip(sample,grip));
        check(NativeVisualReplay::TrackingItemToHead(sample.head,grip,testScale,headGrip));
        check(NativeVisualReplay::TrackingItemToHead(sample.head,sample.left,testScale,controller));
        NativeVisualReplay::MountMultiply(controller,PrologueHandContact::ModelFromNormalPalm(),prologueHand);
        NativeVisualReplay::MountMultiply(prologueHand,HealingVisual::ModelFromGrip(),expected);
        expected[3]+=sRenderedContact.eyeOffset[0];
        for(unsigned j=0;j<12;++j)check(fabsf(expected[j]-headGrip[j])<1e-5f);
        sRenderedContact.prologue=false;
    }
    testScale=1;sRenderedContact.eyeOffset[0]=0;
    memcpy(sRenderedContact.controllerFromModel,savedContact,sizeof(savedContact));
    check(!tick(false));float poses[5][12];unsigned mask=0;int held=-1;
    check(GetHealingVisualTransforms(poses,&mask,&held)&&mask==31&&held==-1);
    {
        auto direct=sample;
        check(EquipmentMount(EquipmentLayout::Syringes,direct.body,HealingVisual::Anchor(2),direct.left));
        check(GripTouchesWornSyringe(direct,false,testScale));
        check(FindHealingPickup(direct,5)==2);
    }
    check(tick(true));check(GetHealingVisualTransforms(poses,&mask,&held)&&mask==31&&held==0);
    check(!sHealingRequestedPlayer);check(tick(true));check(!sHealingRequestedPlayer);
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_PHYSICAL_THROWABLES)
    check(!tick(false));fixtureThrowableWins=true;
    const unsigned beforeThrowable=throwableQueries;
    check(!tick(true));check(sHealingHeld==-1&&throwableQueries==beforeThrowable+1);
    check(!tick(true));check(throwableQueries==beforeThrowable+1);check(!tick(false));
    fixtureThrowableWins=false;check(tick(true));check(sHealingHeld==0);
    const unsigned acquiredQueries=throwableQueries;fixtureThrowableWins=true;
    check(tick(true));check(sHealingHeld==0&&throwableQueries==acquiredQueries);
    fixtureThrowableWins=false;
#endif
    prepareStroke();sample.left[11]=-.07f;check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes&&sHealingRequestedRole==0);
    sHealingRequestedPlayer=nullptr;check(tick(true));check(!sHealingRequestedPlayer);
    check(GetHealingVisualTransforms(poses,&mask,&held)&&held==0); // no optimistic consumption
    bits()=27;check(tick(true));check(GetHealingVisualTransforms(poses,&mask,&held)&&mask==15&&held==-1);
    check(!tick(false));chest();check(tick(true));check(!tick(true,true));check(!tick(true));check(!tick(false));
    contactHit=false;check(!tick(true));check(!tick(false));contactHit=true;
    check(tick(true));menu=true;check(!tick(true));menu=false;check(!tick(true));check(!tick(false));
    check(tick(true));sample.body.epoch=2;sRenderedContact.epoch=2;check(!tick(true));check(!tick(false));
    check(tick(true));sGasMaskVisualKnown=false;check(!tick(true));sGasMaskVisualKnown=true;check(!tick(true));check(!tick(false));
    bits()=0;check(!tick(true));check(GetHealingVisualTransforms(poses,&mask,&held)&&mask==0);check(!tick(false));bits()=31;
    chest();check(tick(true));prepareStroke();sample.right[3]=.12f;sample.right[7]=1.2f;sample.right[11]=-.28f;
    sample.left[11]=-.35f;check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes);check(!tick(false));check(!sHealingRequestedPlayer);
    // The actual rendered palm is 13cm away from the controller origin.
    sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;rightPalmOffset=.13f;chest();check(tick(true));prepareStroke();
    sample.right[3]=-.01f;sample.right[7]=1.2f;sample.right[11]=-.28f;
    sample.left[11]=-.35f;check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes);check(!tick(false));
    EquipmentBody::Point palm{};check(HealingRightPalm(sample,palm));check(fabsf(palm.x-.12f)<1e-5f);
    publishRight=false;check(!tick(false));check(!tick(false));check(!HealingRightPalm(sample,palm));
    publishRight=true;rightPalmOffset=0;
    // No withdrawal, speed, travel, angle or left-hand-motion requirement.
    sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;
    chest();check(tick(true));check(!sHealingRequestedPlayer);
    auto touching=HealingVisual::Tip(sample.left);
    sample.right[3]=touching.x;sample.right[7]=touching.y;sample.right[11]=touching.z;
    check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes);
    sHealingRequestedPlayer=nullptr;check(tick(true));check(!sHealingRequestedPlayer);check(!tick(false));
    // Natural angled contact: movement opposite the needle axis still heals
    // when the actual needle reaches the hand, after deliberate withdrawal.
    sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;
    chest();check(tick(true));prepareStroke();
    sample.left[11]=-.45f;sample.right[3]=.12f;sample.right[7]=1.2f;sample.right[11]=-.37f;
    check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes);check(!tick(false));
    // Head/body motion into a stationary needle must not heal.
    sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;chest();check(tick(true));prepareStroke();
    sample.left[11]=-.25f;check(tick(true));check(!sHealingRequestedPlayer);
    sample.body.origin.z=-.3f;check(tick(true));check(!sHealingRequestedPlayer);check(!tick(false));sample.body.origin.z=0;
    check(HealingVisual::InTorso({0,-.45f,-.08f}));check(!HealingVisual::InTorso({.5f,-.45f,-.08f}));
    check(HealingVisual::InRightHand({1,2,3},{1,2,3}));check(!HealingVisual::InRightHand({1.2f,2,3},{1,2,3}));
    // Contact without trigger does not heal. Trigger held before pickup also
    // cannot inject until released and pulled again.
    sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;chest();
    check(tick(true,false,true));
    auto contactTip=HealingVisual::Tip(sample.left);
    sample.right[3]=contactTip.x;sample.right[7]=contactTip.y;sample.right[11]=contactTip.z;
    check(tick(true,false,true));check(!sHealingRequestedPlayer);
    check(tick(true));check(!sHealingRequestedPlayer);
    check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes);
    check(!tick(false,false,true));
    check(!tick(false));
    // Torso contact alone waits for trigger as well.
    sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;chest();check(tick(true));prepareStroke();
    sample.left[11]=-.07f;check(tick(true));check(!sHealingRequestedPlayer);
    check(tick(true,false,true));check(sHealingRequestedPlayer==playerBytes);check(!tick(false));
    // Full hand bounds must contain every influence-box corner, including fingers.
    float palette[512]={};for(unsigned i=0;i<40;++i){palette[(i*3+1)*4]=1;palette[(i*3+2)*4+1]=1;palette[(i*3+3)*4+2]=1;}
    float bounds[6];check(HealingHand::Bounds(palette,512,identity,bounds));
    check(bounds[0]>.77f&&bounds[3]>.99f&&bounds[4]>.02f&&bounds[5]>.09f);
    float parent[12];check(NativeVisualReplay::TrackingItemToHead(sample.head,sample.right,1,parent));
    PublishHealingRightHand(parent,palette,512);check(sHealingRightKnown);
    check(fabsf(sHealingRightBounds[0]-bounds[0])<1e-5f&&fabsf(sHealingRightBounds[5]-bounds[5])<1e-5f);
    bool contains=false;EquipmentBody::Point centre{};
    EquipmentBody::Point finger={sample.right[3]+bounds[3]-.001f,sample.right[7]+(bounds[1]+bounds[4])*.5f,sample.right[11]+(bounds[2]+bounds[5])*.5f};
    check(HealingRightPalm(sample,centre,&finger,&contains)&&contains);
    finger.x+=.01f;check(HealingRightPalm(sample,centre,&finger,&contains)&&!contains);
    check(!HealingHand::Bounds(palette,16,identity,bounds));
#if defined(METRO_SHARED_BODY_GRAB)
    // Exercise the included production state machine with the right source,
    // native inventory and both anatomical targets. The left source is absent.
    bits()=31;sample.body.epoch=3;sRenderedContact.epoch=3;sample.recenter=4;
    sample.leftValid=false;sample.rightValid=true;sharedBoxFresh=true;
    memcpy(sample.right,identity,48);sample.right[3]=.12f;sample.right[7]=1.45f;sample.right[11]=-.1f;
    auto rightPickup=[&](){
        float mount[12];check(EquipmentMount(EquipmentLayout::Syringes,sample.body,HealingVisual::Anchor(0),mount));
        sample.right[3]=mount[3];sample.right[7]=mount[7];sample.right[11]=mount[11];
    };
    rightPickup();
    auto rightTick=[&](bool grip,bool trigger=false,int slot=0){
        ++G->frame_no;sample.frame=sGasMaskVisualFrame=sRenderedContact.frame=G->frame_no;
        sRenderedContact.recenter=sample.recenter;
        PublishHealingLeftHand(palette,512,false);
        float parent[12],modelGrip[12];
        check(NativeVisualReplay::TrackingItemToHead(sample.head,sample.right,testScale,parent));
        check(HealingVisual::RightModelGrip(palette,512,false,modelGrip));
        check(PublishHealingRightGrip(parent,modelGrip)==sample.rightValid);
        return UpdateHealingVisualInput(grip,false,trigger,slot,true);
    };
    check(!rightTick(false));check(FindSharedHealingPickup(sample,5)==0);
    sharedBoxFresh=false;check(FindSharedHealingPickup(sample,5)==-1);sharedBoxFresh=true;
    check(rightTick(true));bool selectedRight=false;
    check(GetHealingVisualTransforms(poses,&mask,&held,&selectedRight)&&mask==31&&held==0&&selectedRight);
    // The fixed right grip comes from the rendered palm, never the body slot.
    float heldItem[12],fixedItem[12];
    check(sHealingAttachment.Pose(sample.right,sample.body.epoch,heldItem));
    check(HealingFixedRightGrip(sample,fixedItem));
    for(unsigned j=0;j<12;++j)check(fabsf(heldItem[j]-fixedItem[j])<1e-5f);
    float firstRelative[12],inverseRight[12];
    check(NativeVisualReplay::MountInverse(sample.right,inverseRight));
    NativeVisualReplay::MountMultiply(inverseRight,heldItem,firstRelative);
    check(!rightTick(false));
    for(unsigned slot=0;slot<5;++slot){
        // Different pickup offsets/orientations and slots must not change grip.
        sample.right[0]=0;sample.right[2]=1;sample.right[8]=-1;sample.right[10]=0;
        sample.right[3]+=.017f;sample.right[7]-=.011f;
        check(rightTick(true,false,int(slot)));
        check(sHealingAttachment.Pose(sample.right,sample.body.epoch,heldItem));
        check(NativeVisualReplay::MountInverse(sample.right,inverseRight));
        NativeVisualReplay::MountMultiply(inverseRight,heldItem,fixedItem);
        for(unsigned j=0;j<12;++j)check(fabsf(firstRelative[j]-fixedItem[j])<1e-5f);
        check(!rightTick(false));
    }
    memcpy(sample.right,identity,48);rightPickup();check(rightTick(true));
    check(sHealingAttachment.Pose(sample.right,sample.body.epoch,heldItem));
    const unsigned gripFrame=sample.frame;
    sample.frame+=2;check(!HealingFixedRightGrip(sample,fixedItem));sample.frame=gripFrame;
    ++sample.recenter;check(!HealingFixedRightGrip(sample,fixedItem));--sample.recenter;
    ++sample.body.epoch;check(!HealingFixedRightGrip(sample,fixedItem));--sample.body.epoch;
    ++sHealingInputRightIndex;check(!HealingFixedRightGrip(sample,fixedItem));--sHealingInputRightIndex;
    const float nativeTip[3]={.03515625f,.0194091796875f,.0384521484375f};
    float anchorTip[3]={};
    const float* mesh=HealingVisual::MeshToMount();
    for(unsigned r=0;r<3;++r)anchorTip[r]=mesh[r*4]*nativeTip[0]+mesh[r*4+1]*nativeTip[1]+mesh[r*4+2]*nativeTip[2]+mesh[r*4+3];
    for(float scale : {.75f,1.f,1.5f}){
        testScale=scale;
        check(GetHealingVisualTransforms(poses,&mask,&held,&selectedRight)&&selectedRight);
        const auto actualTip=HealingVisual::Tip(heldItem);
        float expectedTip[3]={actualTip.x-sample.head[3],actualTip.y-sample.head[7],-(actualTip.z-sample.head[11])};
        for(unsigned r=0;r<3;++r){
            const float displayedTip=poses[0][r*4]*anchorTip[0]+poses[0][r*4+1]*anchorTip[1]+poses[0][r*4+2]*anchorTip[2]+poses[0][r*4+3];
            // Mesh geometry stays native-sized; world scaling affects translation.
            const float expected=expectedTip[r]+(scale-1)*((r==2?-heldItem[11]:heldItem[r*4+3])-(r==2?-sample.head[11]:sample.head[r*4+3]));
            check(fabsf(displayedTip-expected)<1e-5f);
        }
        float untouched[12],headUntouched[12];
        check(EquipmentMount(EquipmentLayout::Syringes,sample.body,HealingVisual::Anchor(1),untouched));
        check(NativeVisualReplay::TrackingItemToHead(sample.head,untouched,scale,headUntouched));
        for(unsigned j=0;j<12;++j)check(fabsf(poses[1][j]-headUntouched[j])<1e-5f);
    }
    testScale=1;
    check(!sHealingRequestedPlayer);
    // Put the actual needle tip at an independent point inside the torso capsule.
    float trackingItem[12],target[12];
    check(sHealingAttachment.Pose(sample.right,sample.body.epoch,trackingItem));
    auto tip=HealingVisual::Tip(trackingItem);sample.body.ItemTransform({.05f,-.4f,-.08f},target);
    sample.right[3]+=target[3]-tip.x;sample.right[7]+=target[7]-tip.y;sample.right[11]+=target[11]-tip.z;
    check(rightTick(true));check(!sHealingRequestedPlayer);
    check(rightTick(true,true));check(sHealingRequestedPlayer==playerBytes&&sHealingRequestedRole==1);
    sHealingRequestedPlayer=nullptr;check(rightTick(true,true));check(!sHealingRequestedPlayer);
    check(!rightTick(false));
    check(sHealingHeld==-1);
    // A pre-held trigger must release before it can confirm this new pickup.
    sample.right[3]=.12f;sample.right[7]=1.45f;sample.right[11]=-.1f;
    rightPickup();
    check(!rightTick(false,true));check(rightTick(true,true));
    check(sHealingAttachment.Pose(sample.right,sample.body.epoch,trackingItem));tip=HealingVisual::Tip(trackingItem);
    sample.right[3]+=target[3]-tip.x;sample.right[7]+=target[7]-tip.y;sample.right[11]+=target[11]-tip.z;
    check(rightTick(true,true));check(!sHealingRequestedPlayer);check(rightTick(true));
    check(rightTick(true,true));check(sHealingRequestedPlayer==playerBytes);check(!rightTick(false));
    // Loss of the owning device cancels, preserves body inventory, and consumes
    // a held press through tracking recovery. Recenter does the same.
    sample.right[3]=.12f;sample.right[7]=1.45f;sample.right[11]=-.1f;
    rightPickup();
    check(rightTick(true));sample.rightValid=false;check(!rightTick(true));check(sHealingHeld==-1&&!sHealingRequestedPlayer);
    check(GetHealingVisualTransforms(poses,&mask,&held,&selectedRight)&&mask==31&&held==-1);
    sample.rightValid=true;check(!rightTick(true));check(!rightTick(false));check(rightTick(true));
    ++sample.recenter;check(!rightTick(true));check(!rightTick(true));check(!rightTick(false));
    // With the right needle away from the torso, only the measured left hand
    // can be the opposite-hand target. Stale/absent left tracking cannot heal.
    check(rightTick(true));sample.right[3]=2;sample.right[7]=2;sample.right[11]=2;
    check(sHealingAttachment.Pose(sample.right,sample.body.epoch,trackingItem));tip=HealingVisual::Tip(trackingItem);
    memcpy(sRenderedContact.controllerFromModel,identity,48);memcpy(sample.left,identity,48);
    float leftBounds[6];check(HealingLeftHand::Bounds(palette,512,false,leftBounds));
    sample.left[3]=tip.x-(leftBounds[0]+leftBounds[3])*.5f;
    sample.left[7]=tip.y-(leftBounds[1]+leftBounds[4])*.5f;
    sample.left[11]=tip.z-(leftBounds[2]+leftBounds[5])*.5f;
    sample.leftValid=false;check(rightTick(true,true));check(!sHealingRequestedPlayer);
    sample.leftValid=true;check(rightTick(true,true));check(sHealingRequestedPlayer==playerBytes);check(!rightTick(false));
    check(!rightTick(true,false,9));check(sHealingHeld==-1);check(!rightTick(false));
    // The shared input target follows the uploaded geometry, independently of
    // the old equipment box. Reject stale identity and invalid palettes.
    check(HealingLeftContact(sample,tip));
    const unsigned savedFrame=sample.frame;
    sample.frame+=2;check(!HealingLeftContact(sample,tip));sample.frame=savedFrame;
    ++sample.recenter;check(!HealingLeftContact(sample,tip));--sample.recenter;
    ++sample.body.epoch;check(!HealingLeftContact(sample,tip));--sample.body.epoch;
    ++sChargerInputLeftIndex;check(!HealingLeftContact(sample,tip));--sChargerInputLeftIndex;
    float savedLeft[12];memcpy(savedLeft,sample.left,sizeof(savedLeft));
    memcpy(sample.left,identity,sizeof(savedLeft));
    for(float scale : {.75f,1.f,1.5f}){
        testScale=scale;
        // Independent forward conversion of a native model-space point into
        // tracking metres. The hand's finger point is outside the old box.
        const EquipmentBody::Point fingerPoint={-.97f/scale,-.03f/scale,.02f/scale};
        check(HealingLeftContact(sample,fingerPoint));
        check(!HealingLeftContact(sample,{-1.1f/scale,-.03f/scale,.02f/scale}));
    }
    testScale=1;memcpy(sample.left,savedLeft,sizeof(savedLeft));
    float savedHead[12];memcpy(savedHead,sample.head,sizeof(savedHead));
    const float rotatedHead[12]={.8f,0,.6f,.2f,0,1,0,1.7f,-.6f,0,.8f,-.3f};
    const float rotatedLeft[12]={.6f,0,-.8f,.4f,0,1,0,.7f,.8f,0,.6f,-.8f};
    memcpy(sample.head,rotatedHead,sizeof(savedHead));memcpy(sample.left,rotatedLeft,sizeof(savedLeft));
    sRenderedContact.eyeOffset[0]=.0315f;sRenderedContact.eyeOffset[1]=.005f;sRenderedContact.eyeOffset[2]=-.002f;
    for(float scale : {.75f,1.f,1.5f}){
        testScale=scale;float p[3]={};const float native[3]={-.97f,-.03f,.02f};
        const float* eye=sRenderedContact.eyeOffset;
        for(unsigned r=0;r<3;++r)p[r]=sample.left[r*4+3]
            +(sample.left[r*4]*native[0]+sample.left[r*4+1]*native[1]+sample.left[r*4+2]*native[2]
            +sample.head[r*4]*eye[0]+sample.head[r*4+1]*eye[1]-sample.head[r*4+2]*eye[2])/scale;
        check(HealingLeftContact(sample,{p[0],p[1],p[2]}));
    }
    testScale=1;memcpy(sample.head,savedHead,sizeof(savedHead));memcpy(sample.left,savedLeft,sizeof(savedLeft));
    memset(sRenderedContact.eyeOffset,0,sizeof(sRenderedContact.eyeOffset));
    ++G->frame_no;sample.frame=sRenderedContact.frame=G->frame_no;
    PublishHealingLeftHand(nullptr,512,false);check(!HealingLeftContact(sample,tip));
    ++G->frame_no;sample.frame=sRenderedContact.frame=G->frame_no;
    PublishHealingLeftHand(palette,512,true);check(HealingLeftContact(sample,tip));
    // Input needle versus the actual submitted mesh, using an independent
    // forward point transform. Include camera correction, eye offset, native
    // palm animation, both palette layouts, head/controller rotation and scale.
    const float correction[12]={0,0,1,.02f,0,1,0,-.01f,-1,0,0,.04f};
    const float submittedParent[12]={.8f,0,.6f,.3f,0,1,0,-.2f,-.6f,0,.8f,.7f};
    const float palmSkin[12]={0,-1,0,.07f,1,0,0,-.03f,0,0,1,.11f};
    memcpy(G->vrViewCorrection3x4,correction,48);
    memcpy(sample.head,rotatedHead,48);memcpy(sample.right,rotatedLeft,48);
    G->vrEyeOffsetView[0][0]=.032f;G->vrEyeOffsetView[0][1]=.004f;G->vrEyeOffsetView[0][2]=-.002f;
    for(bool late : {false,true}){
        float nativePalette[964]={},modelGrip[12];
        memcpy(nativePalette+((late?126:105)+1)*4,palmSkin,48);
        check(HealingVisual::RightModelGrip(nativePalette,964,late,modelGrip));
        check(!HealingVisual::RightModelGrip(nativePalette,16,late,modelGrip));
        check(!HealingVisual::RightModelGrip(nullptr,964,late,modelGrip));
        float meshGrip[12],drawnMesh[12];
        NativeVisualReplay::MountMultiply(submittedParent,modelGrip,meshGrip);
        NativeVisualReplay::MountMultiply(meshGrip,HealingVisual::MeshToMount(),drawnMesh);
        float submittedTip[3]={},headTip[3]={};
        for(unsigned r=0;r<3;++r)submittedTip[r]=drawnMesh[r*4]*nativeTip[0]+drawnMesh[r*4+1]*nativeTip[1]+drawnMesh[r*4+2]*nativeTip[2]+drawnMesh[r*4+3];
        for(unsigned r=0;r<3;++r)headTip[r]=correction[r*4]*submittedTip[0]+correction[r*4+1]*submittedTip[1]+correction[r*4+2]*submittedTip[2]+correction[r*4+3]+G->vrEyeOffsetView[0][r];
        for(float scale : {.75f,1.f,1.5f}){
            testScale=scale;
            check(PublishHealingRightGrip(submittedParent,modelGrip));
            float trackingGrip[12];check(HealingFixedRightGrip(sample,trackingGrip));
            const auto needle=HealingVisual::RightTrackingTip(trackingGrip,scale);
            const float actual[3]={needle.x,needle.y,needle.z};
            for(unsigned r=0;r<3;++r){
                const float expected=sample.head[r*4+3]+(sample.head[r*4]*headTip[0]+sample.head[r*4+1]*headTip[1]-sample.head[r*4+2]*headTip[2])/scale;
                check(fabsf(actual[r]-expected)<1e-5f);
            }
            // Inverse input conversion also reproduces the full submitted grip.
            float headGrip[12],renderGrip[12];const float noMesh[12]={1,0,0,0,0,1,0,0,0,0,1,0};
            check(NativeVisualReplay::TrackingItemToHead(sample.head,trackingGrip,scale,headGrip));
            check(NativeVisualReplay::ComposeHeadCenteredMount(headGrip,correction,G->vrEyeOffsetView[0],noMesh,renderGrip));
            for(unsigned j=0;j<12;++j)check(fabsf(renderGrip[j]-meshGrip[j])<1e-5f);
        }
        memset(nativePalette,0,sizeof(nativePalette));
        check(!HealingVisual::RightModelGrip(nativePalette,964,late,modelGrip));
    }
    testScale=0;check(!PublishHealingRightGrip(submittedParent,identity));
    check(!HealingFixedRightGrip(sample,fixedItem));testScale=1;
#endif
    std::printf("PASS %u healing inventory/input/one-shot/cancellation checks\n",checks);
}
