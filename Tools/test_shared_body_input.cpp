#define NOMINMAX
#define METRO_SHARED_BODY_GRAB 1
#define METRO_PHYSICAL_THROWABLES 1
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../ThirdParty/3Dmigoto/DirectX11/SharedBodyGrab.h"
#include "../ThirdParty/3Dmigoto/DirectX11/BackpackJournal.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableHandFrame.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabGeometry.h"
#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskDamage.h"
#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskWipeGesture.h"
#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskVisualMount.h"
#include "../ThirdParty/3Dmigoto/DirectX11/FilterTime.h"
struct Globals { unsigned frame_no=1;float vrEyeOffsetView[2][3]={}; } global,*G=&global;
struct EquipmentSnapshot { EquipmentBody::Frame body;float head[12]={},left[12]={},right[12]={};bool leftValid=true,rightValid=true;unsigned frame=1,recenter=1; } sample;
namespace VRMenu { struct Settings { bool gamepadMode=false,leftHandedMode=false; };static Settings settings;bool IsOpen(){return false;}Settings& GetSettings(){return settings;} }
static bool IsEquipmentCalibrationActive(){return false;}
static bool IsGameplayModeActive(){return true;}
static bool IsPauseMenuExpected(){return false;}
static bool IsJournalPresented(){return false;}
static void UpdateGasMaskWipe(const EquipmentSnapshot&, void*, GasMaskWipe::AvailableHands){}
static bool fixturePrimaryEmpty=true;
static bool IsNativePrimaryEmptyForFreeHand(){return fixturePrimaryEmpty;}
static bool fixtureShoulderReady=false;
static bool fixtureHolsterHandle=false;
static bool WeaponShoulderDrawAreaOwned(const EquipmentSnapshot&,bool exactGrip=false){
    return exactGrip?fixtureHolsterHandle:fixtureShoulderReady;
}
static bool GetEquipmentSnapshot(EquipmentSnapshot& out){out=sample;return true;}
static float TrackingWorldScale(){return 1;}
static SRWLOCK sEquipmentLayoutLock=SRWLOCK_INIT;
static EquipmentLayout::Layout sEquipmentLayout;
static SRWLOCK sEquipmentGrabLock=SRWLOCK_INIT;
static EquipmentGrab::Settings sEquipmentGrabSettings;
static bool EquipmentMount(unsigned id,const EquipmentBody::Frame& body,EquipmentBody::Point,float out[12],
    bool=false,bool* stockStowed=nullptr){
    if(stockStowed)*stockStowed=true;
    return EquipmentLayout::Pose(sEquipmentLayout,id,body,EquipmentLayout::Anchor(id),out);
}
static bool BackpackWeaponOwnsDirectGrip(const EquipmentSnapshot&){return false;}
// This fixture exercises body routing with the backpack stowed.
static bool GetBackpackSample(const EquipmentBody::Frame&,BackpackCarry::Sample&){return false;}
static bool GetPhysicalThrowableHand(bool,PhysicalThrowables::HandFrame*){return false;}
// Use the explicit contact fixture when the tracked palm is unavailable.
static bool useContactFixture=false;
static bool SharedRightHandBox(const EquipmentSnapshot& s,float box[12],EquipmentBody::Point& half){
    std::memcpy(box,s.right,sizeof(s.right));half=ChargerHandleGrab::ContactHalfSize(false);return s.rightValid&&!useContactFixture;
}
struct HandContactDescriptor { bool prologue=false,valid=false;unsigned frame=1,recenter=1,device=1;unsigned long long epoch=1;float controllerFromModel[12]={};float eyeOffset[3]={}; } sRenderedContact;
static SRWLOCK sRenderedContactLock=SRWLOCK_INIT;
static unsigned sChargerInputLeftIndex=1,sHealingInputRightIndex=2;
static volatile LONG sGasMaskWornStateKnown=0,sGasMaskAssumedWorn=0,sPendingNativeFilterAction=0;
static volatile PVOID sGasMaskStatePlayer=nullptr,sWeaponHolsterEquipment=(void*)1;
static volatile LONG sSharedBodyRightOwns=0,sSharedBodyLeftBusy=0,sSharedBodyRightPickup=0;
static volatile LONG sSharedBodyRightSyringe=-1;
static volatile LONG sHealingVisualReady=1;
static SharedBodyGrab::Pickup SharedBodyRightPickup(){return static_cast<SharedBodyGrab::Pickup>(sSharedBodyRightPickup);}
static unsigned char playerStorage[4096]={};
static bool fixtureWorn=true,filterHit=true,maskHit=false;
static unsigned queries=0,maskQueries=0,maskActions=0;
static bool ResolveMetroPlayer(void** out){*out=playerStorage;return true;}
static bool transitioning=false;
static bool QueryNativeGasMaskWorn(void*,bool* out,unsigned* state){if(transitioning)return false;*out=fixtureWorn;*state=fixtureWorn?1:255;return true;}
static bool InvokeNativeGasMaskPlayerAction(const char*,bool,void* currentPlayer){if(currentPlayer!=playerStorage)return false;++maskActions;fixtureWorn=!fixtureWorn;return true;}
static bool IsLeftHandNearWeapon(){return false;}
static bool IsLeftHandNearHead(){return false;}
static bool IsLeftHandNearChest(){return false;}
static bool IsLeftHandBesideHead(){return false;}
static bool UpdateNativeFilterGesture(bool){return false;}
static bool BodyHandNearHead(const EquipmentSnapshot& s,bool,float radius){
    float q=0;for(unsigned r=0;r<3;++r){const float d=s.right[r*4+3]-s.head[r*4+3];q+=d*d;}
    return radius==.32f?q<=radius*radius:q>=radius*radius;
}
static bool BodyRightNearChest(const EquipmentSnapshot&){return false;} // reproduce calibrated item / face overlap
static bool SharedRightBodyContactHit(const EquipmentSnapshot&,unsigned item,EquipmentBody::Point,float* depth=nullptr){
    if(depth)*depth=0.f;
    if(item==EquipmentLayout::Filter){++queries;return filterHit;}
    ++maskQueries;return maskHit;
}
static bool EquipmentGrabHit(unsigned id,const float relative[12],EquipmentBody::Point half){return EquipmentGrab::Hit(id,relative,half,1,EquipmentGrab::Settings());}
bool GetGasMaskVisualTransform(float*,bool*,bool*,bool*);
bool GetFilterVisualTransform(float*,bool*,bool*);
#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskVisualInput.inl"
#include "../ThirdParty/3Dmigoto/DirectX11/FilterVisualInput.inl"
static void ResolveChestPickupContacts(const EquipmentSnapshot&,void*,ChestPickupContacts& out){out.filter=0;out.syringe=-1;}
static bool fixtureHealing=false;static int fixtureSyringe=-1;
static bool ReadHealingInventory(void*,unsigned* bits){*bits=fixtureHealing?31:0;return fixtureHealing;}
static int FindSharedHealingPickup(const EquipmentSnapshot&,unsigned){return fixtureSyringe;}
static bool fixtureThrowable=false,fixtureThrowableCloser=false;
static float fixtureDistance=0.f;
static int AvailableBodyThrowablePickup(const EquipmentSnapshot&,unsigned,float* distance){
    if(distance)*distance=fixtureDistance;
    return fixtureThrowable?0:-1;
}
static bool ThrowableWinsSyringeContact(const EquipmentSnapshot&,unsigned,int){return fixtureThrowable&&fixtureThrowableCloser;}
static bool fixtureLighter=false,fixtureCharger=false;
static auto fixtureHeld=SharedBodyGrab::Pickup::None;
static bool RightLighterContact(const EquipmentSnapshot&){return fixtureLighter;}
static bool RightChargerContact(const EquipmentSnapshot&){return fixtureCharger;}
static SharedBodyGrab::Pickup HeldRightBodyEquipment(){return fixtureHeld;}
#include "../ThirdParty/3Dmigoto/DirectX11/SharedBodyGrabInput.inl"
static unsigned checks=0;
static void check(bool value){++checks;if(!value){std::printf("FAIL %u\n",checks);std::exit(1);}}
static bool tick(bool grip,bool blocked=false){
    ++G->frame_no;sample.frame=G->frame_no;
    const bool route=UpdateSharedBodyRightRoute(grip,false,blocked);
    ChestPickupContacts chest;
    const bool mask=UpdateGasMaskVisualInput(route&&grip,blocked,chest,route);
    const bool filter=UpdateFilterVisualInput(route&&grip,blocked||mask,chest.filter,route);
    return filter;
}
int main(){
    check(!FilterTakesGrip(sample,true,true));
    sample.body.valid=true;sample.body.epoch=1;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    std::memcpy(sample.head,identity,sizeof(identity));std::memcpy(sample.left,identity,sizeof(identity));std::memcpy(sample.right,identity,sizeof(identity));
    sample.right[3]=-.19649f;sample.right[7]=-.09639f;sample.right[11]=-.01595f;
    SetGasMaskVisualReady(true);SetFilterVisualReady(true);
    check(!tick(false));check(tick(true));check(sFilterVisualHeld&&sFilterHandRight);
    check(maskActions==0&&fixtureWorn);check(queries==1);check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Filter);
    sample.right[3]=.15f;sample.right[7]=-.25f;sample.right[11]=-.35f;
    check(tick(true));check(queries==1&&maskActions==0);check(!tick(false));check(!sFilterVisualHeld&&!sSharedBodyRightOwns);
    // An armed draw reach reserves the head-side press from the broad face
    // removal sphere. It cannot remove the mask or acquire on a held press.
    filterHit=false;sample.right[3]=.22f;sample.right[7]=-.04f;sample.right[11]=.08f;
    fixtureShoulderReady=true;check(!tick(true));check(!sSharedBodyRightOwns&&maskActions==0&&fixtureWorn);
    fixtureShoulderReady=false;check(!tick(true));check(!sSharedBodyRightOwns);check(!tick(false));
    // A new unoccupied front-face press retains removal after leaving the face.
    filterHit=false;sample.right[3]=.1f;sample.right[7]=-.1f;sample.right[11]=-.15f;
    check(!tick(true));check(sSharedBodyRightOwns&&SharedBodyRightPickup()==SharedBodyGrab::Pickup::Face);
    sample.head[11]=.18f;check(!tick(true));check(!maskActions); // leaning away alone
    sample.head[11]=0;sample.right[11]=-.21f;check(!tick(true));check(!maskActions);
    check(!tick(false));sample.right[11]=-.42f;check(!tick(false));check(!maskActions);
    sample.right[11]=-.15f;check(!tick(true));
    // Cross the pull threshold inside the normal 32 cm equip zone.
    sample.right[11]=-.275f;check(!tick(true));check(maskActions==1&&!fixtureWorn);
    float mount[12];bool held=false,right=false;
    check(GetGasMaskVisualTransform(mount,&held,nullptr,&right,nullptr)&&held&&right);
    transitioning=true;check(!tick(true));check(!sGasMaskVisualKnown);
    check(GetGasMaskVisualTransform(mount,&held,nullptr,&right,nullptr)&&held&&right);
    transitioning=false;check(!tick(true));check(!tick(true));check(maskActions==1&&sGasMaskVisualHeld);
    sample.right[11]=-.25f;check(!tick(true));check(maskActions==1);
    sample.right[11]=-.15f;check(!tick(true));check(maskActions==2&&fixtureWorn);
    check(!tick(true));check(!sGasMaskVisualHeld);check(!tick(false));
    // A recenter while gripping invalidates the start of a pull.
    check(!tick(true));++sample.recenter;sample.right[11]=-.65f;
    check(!tick(true));check(maskActions==2&&fixtureWorn);check(!tick(false));
    sample.right[11]=-.15f;check(!tick(true));
    sample.right[11]=-.65f;check(!tick(true));check(maskActions==3&&!fixtureWorn);check(!tick(false));
    // The next mask acquisition shares its measured contact without querying twice.
    useContactFixture=true;maskHit=true;sample.right[7]=-.5f;sample.right[11]=-.2f;const auto before=queries,beforeMask=maskQueries;
    check(!tick(true));check(sGasMaskVisualHeld&&sGasMaskHandRight);check(queries==before+1&&maskQueries==beforeMask+1);
    check(!tick(true,true));check(!sSharedBodyRightOwns&&!sGasMaskVisualHeld);
    check(!tick(true));check(!sSharedBodyRightOwns);check(!tick(false));
    // Only stocked, closer throwables can preempt a visible mask/filter.
    fixtureThrowable=true;fixtureDistance=.0025f;
    check(!MaskWinsFilterContact(sample,false,.01f));
    check(!FilterWinsMaskContact(sample,false,.01f));
    check(MaskWinsFilterContact(sample,false,.0025f));
    check(MaskWinsFilterContact(sample,false,.001f));
    fixtureThrowable=false;
    check(MaskWinsFilterContact(sample,false,.01f));
    const EquipmentGrab::Box bounds={{-.1f,-.15f,-.1f},{.1f,.15f,.2f}};
    float relative[12];std::memcpy(relative,identity,sizeof(relative));relative[11]=.05f;
    check(EquipmentGrab::CentreDistanceSquared(bounds,relative)<1e-10f);
    relative[3]=.12f;
    check(std::abs(EquipmentGrab::CentreDistanceSquared(bounds,relative)-.0144f)<1e-6f);
    fixtureDistance=0.f;
    // A visible filter remains a physical pickup with the mask stowed. Its
    // press cannot turn into a mask pickup while being carried past the face.
    useContactFixture=false;maskHit=false;filterHit=true;fixtureWorn=false;
    check(tick(true));check(sFilterVisualHeld&&sFilterHandRight);
    check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Filter);
    sample.right[7]=-.1f;sample.right[11]=-.2f;
    check(tick(true));check(!fixtureWorn&&sPendingNativeFilterAction==0);
    check(!tick(false));check(!sFilterVisualHeld&&!sSharedBodyRightOwns);
    // Losing the idle left controller cannot erase body inventory state or
    // hide the stowed filter after a right-hand release. The active right hand
    // still requires tracking, and recovery cannot acquire a held press.
    fixtureWorn=true;maskHit=false;filterHit=true;sample.leftValid=false;
    check(!tick(false));check(sGasMaskVisualKnown&&sGasMaskVisualWorn&&sFilterVisualKnown);
    check(tick(true));check(sFilterVisualHeld&&sFilterHandRight);
    check(!tick(false));check(!sFilterVisualHeld&&!sSharedBodyRightOwns);
    check(sGasMaskVisualKnown&&sGasMaskVisualWorn&&sFilterVisualKnown);
    float stowed[12];bool grabbed=false,selectedRight=false;
    check(GetFilterVisualTransform(stowed,&grabbed,&selectedRight));check(!grabbed&&!selectedRight);
    check(tick(true));sample.rightValid=false;check(!tick(true));check(!sFilterVisualHeld&&!sSharedBodyRightOwns);
    check(sGasMaskVisualKnown&&sGasMaskVisualWorn);
    sample.rightValid=true;check(!tick(true));check(!sSharedBodyRightOwns);
    check(!tick(false));check(tick(true));check(!tick(false));
    // A syringe press retains the selected slot through movement and cannot
    // acquire a different slot until release. Left ownership still wins.
    fixtureHealing=true;fixtureSyringe=3;maskHit=false;filterHit=false;
    sample.right[3]=.6f;sample.right[7]=-.5f;sample.right[11]=-.7f;
    check(!tick(true));check(sSharedBodyRightOwns&&SharedBodyRightPickup()==SharedBodyGrab::Pickup::Syringe);
    check(sSharedBodyRightSyringe==3);fixtureSyringe=4;
    check(!tick(true));check(sSharedBodyRightSyringe==3);
    check(!tick(false));check(sSharedBodyRightSyringe==-1);
    sSharedBodyLeftBusy=1;check(!tick(true));check(!sSharedBodyRightOwns);
    sSharedBodyLeftBusy=0;check(!tick(true));check(!sSharedBodyRightOwns);
    check(!tick(false));check(!tick(true));check(sSharedBodyRightSyringe==4);check(!tick(false));
    fixtureHolsterHandle=true;
    check(!tick(true));check(!sSharedBodyRightOwns&&sSharedBodyRightSyringe==-1);
    fixtureHolsterHandle=false;
    check(!tick(true));check(!sSharedBodyRightOwns);check(!tick(false));
    fixtureWorn=true;sample.right[3]=.02364004f;sample.right[7]=-.04686297f;sample.right[11]=-.02905381f;
    const auto beforeSyringeMaskActions=maskActions;
    check(!tick(false));check(!tick(true));
    check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Syringe&&sSharedBodyRightSyringe==4);
    check(maskActions==beforeSyringeMaskActions&&sGasMaskVisualWorn);check(!tick(false));
    // A closer throwable leaves the right press for its own frontend, and the
    // broad face sphere cannot turn that same press into mask removal.
    fixtureThrowable=fixtureThrowableCloser=true;
    check(!tick(true));check(!sSharedBodyRightOwns&&SharedBodyRightPickup()==SharedBodyGrab::Pickup::None);
    check(maskActions==beforeSyringeMaskActions&&fixtureWorn);check(!tick(false));
    // A syringe nearer than the throwable still acquires and retains its slot.
    fixtureThrowableCloser=false;check(!tick(true));
    check(sSharedBodyRightOwns&&sSharedBodyRightSyringe==4);
    fixtureThrowableCloser=true;check(!tick(true));check(sSharedBodyRightSyringe==4);check(!tick(false));
    fixtureSyringe=-1;check(!tick(true));check(!sSharedBodyRightOwns&&maskActions==beforeSyringeMaskActions);check(!tick(false));
    ChestPickupContacts contact;contact.filter=0;contact.syringe=-1;check(!contact.Any());
    contact.throwable=0;check(contact.Any());
    fixtureWorn=false;fixtureHealing=false;fixtureThrowable=false;
    fixtureLighter=true;fixturePrimaryEmpty=false;
    check(!tick(true));check(!sSharedBodyRightOwns);
    fixturePrimaryEmpty=true;check(!tick(true));check(!sSharedBodyRightOwns);check(!tick(false));
    check(!tick(true));check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Lighter);check(!tick(false));
    fixtureLighter=false;fixtureCharger=true;
    check(!tick(true));check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Charger);
    // Metro marks the primary unsettled when the charger is presented. The
    // original hand still owns that press and can stow after a fresh edge.
    fixturePrimaryEmpty=false;fixtureHeld=SharedBodyGrab::Pickup::Charger;
    filterHit=true;
    check(!tick(true));check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Charger);
    check(!tick(false));check(!tick(true));check(SharedBodyRightPickup()==SharedBodyGrab::Pickup::Charger);
    check(!tick(false));fixtureCharger=false;
    check(!tick(true));check(!sSharedBodyRightOwns);
    std::printf("PASS %u actual shared route / mask / filter arbitration checks\n",checks);
}
