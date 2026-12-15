namespace MountedTurretRuntime {
using namespace MountedTurret;
static SRWLOCK lock=SRWLOCK_INIT;
static MountedTurretNative::Api api;
static Pose pose;
static float oppositeGripParents[2][12]={};
static MountedTurretNative::Reference reference;
static MountedTurretNative::Target target;
static volatile LONG ready=0,contextActive=0;
static volatile LONG needsDispatch=0;
static volatile PVOID aimEntity=nullptr;
static bool attempted=false;
using AimUpdate=void (*)(void*,const float*);
using Action=bool (*)(void*,int,int,int);
using BeginFire=void (*)(void*);
using PublishPose=void (*)(void*);
using DisperseShot=uintptr_t (*)(void*,const float*,const float*,const float*,float,
    void*,void*,void*,void*,int,int,int);
static AimUpdate originalAim=nullptr;
static Action originalAction=nullptr;
static BeginFire originalBeginFire=nullptr;
static PublishPose originalPublishPose=nullptr;
static DisperseShot originalDisperseShot=nullptr;
struct Input {
    Point point[2];bool valid[2]={},down[2]={};
    unsigned frame=~0u,tick=0,generation=0,recenter=0,device[2]={~0u,~0u};
    unsigned long long epoch=0;
    const BYTE* player=nullptr;
    float units=0,trigger=0;
    bool allowed=false,holstered=false;
    bool trolleyLocal=false;
    Point localHand{};
};
static Input input;
static Grips grips;
static AimAnchor anchor;
static unsigned anchorMask=0,boundsFrame[2]={~0u,~0u};
static float requestedAngles[3]={};
static MountedTurretNative::AngularBounds bounds[2];
static bool preserveHolster=false,ownsMount=false,wasMounted=false;
static bool trolley=false;
static MountedTurretNative::Reference platformReference;
static float platformTurn=0;
static bool platformTurning=false;
static bool wantsMount=false,wantsUnmount=false,fireSent=false,triggerNeutral=false;
static bool stopNativeFire=false;
static unsigned usePhase=0,useTime=0,mountTime=0;
struct Draw {
    unsigned frame=~0u,mask=0;
    unsigned generation=0,recenter=0;
    bool context=false;
    const BYTE* trolleyEntity=nullptr;
    float rendered[12]={};
    float parent[2][12]={};
};
static Draw draw;
static unsigned collisionFrame=~0u;
static const void* collisionReference=nullptr;
static MountedTurretNative::Target collisionTarget;
static bool collisionUsable=false;
static Point collisionPoints[2];
static bool Fresh(){return input.player&&G&&G->frame_no-input.frame<=1
    &&DWORD(GetTickCount()-input.tick)<=250;}
static bool NativeAllowed(const BYTE* player){
    return player&&MetroNativeLookInputAllowed(const_cast<BYTE*>(player));
}
static bool ReadTarget(MountedTurretNative::Target& out){
    return reference.cell&&MountedTurretNative::Read(api,input.player,reference.cell,out);
}
static Point GripPoint(const MountedTurretNative::Target& t,unsigned side){
    float parent[12];MountedTurretNative::WorldFromPose(t,parent);
    if(VRMenu::LeftHandedActive())side^=1;
    return Transform(parent,{pose.grips[side].m[3],pose.grips[side].m[7],pose.grips[side].m[11]});
}
static void Cancel(bool unmount){
    grips.Cancel(input.down);anchorMask=0;anchor.valid=false;triggerNeutral=false;wantsMount=false;
    platformTurn=0;
    if(unmount&&ownsMount&&!trolley)wantsUnmount=true;
    InterlockedExchangePointer(&aimEntity,nullptr);
}
static bool SameInput(const Input& a,const Input& b){
    return a.player==b.player&&a.generation==b.generation&&a.epoch==b.epoch
        &&a.recenter==b.recenter&&a.device[0]==b.device[0]&&a.device[1]==b.device[1]&&a.units==b.units;
}
static void Adopt(const MountedTurretNative::Target& t){
    if(reference.cell==t.reference){target=t;return;}
    if(grips.Mask()||ownsMount||fireSent||usePhase)return;
    if(reference.Set(api,const_cast<BYTE*>(t.entity))){target=t;wasMounted=t.mounted;
        bounds[0].valid=bounds[1].valid=false;anchorMask=0;collisionFrame=~0u;}
}
static Point HeldPoint(unsigned mask){
    return mask==3?Mul(Add(input.point[0],input.point[1]),.5f):input.point[mask==1?0:1];
}
static bool CameraBoundsCurrent(const MountedTurretNative::Target& t){
    __try {
        const auto camera=MountedTurretNative::Pointer(t.player+0x640);
        if(!camera||*reinterpret_cast<const unsigned*>(camera+0x68)!=4)return false;
        const auto controller=MountedTurretNative::Pointer(camera+0x38+4*8);
        return controller&&MountedTurretNative::Pointer(controller)==api.base+0xb44e90
            &&bounds[0].valid&&bounds[1].valid&&bounds[0].controller==controller&&bounds[1].controller==controller
            &&G->frame_no-boundsFrame[0]<=1&&G->frame_no-boundsFrame[1]<=1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool PhysicalAim(void* object,const float* angles,float replacement[3],bool enteringOnly){
    if(object!=InterlockedCompareExchangePointer(&aimEntity,nullptr,nullptr))return false;
    bool use=false;
    AcquireSRWLockExclusive(&lock);
    if(Fresh()&&input.allowed&&grips.Mask()&&object==target.entity
        &&(!enteringOnly||(ownsMount&&mountTime&&!wantsUnmount))){
        MountedTurretNative::Target current;
        const bool valid=ReadTarget(current);
        // 0x81/0x82 are native entry phases; attaching also includes exit3,
        // which must never receive a late physical aim update.
        const bool phase=valid&&(enteringOnly
            ?MountedTurretNative::Entering(current)
            :current.mounted);
        if(phase&&CameraBoundsCurrent(current)){
            const float roll=angles?angles[2]:0.f; // native aim consumes only pitch/yaw
            const unsigned mask=grips.Mask();const auto point=trolley&&input.trolleyLocal
                ?Transform(current.world.m,input.localHand):HeldPoint(mask);
            if(anchorMask!=mask){
                float neutral[2]={};api.neutral(object,neutral,neutral+1);
                // Invert the measured native neutral-minus-input conversion,
                // including its yaw gain. Anchor at the clamped gun command,
                // so grabbing at an aim limit cannot inherit overtravel.
                const float degrees=180.f*.31830987334251404f;
                requestedAngles[0]=neutral[0]-current.pitchDegrees/degrees;
                requestedAngles[1]=neutral[1]-current.yawDegrees/(degrees*.9009009003639221f);
                requestedAngles[2]=roll;
                const Point hinge={current.hinge.m[3],current.hinge.m[7],current.hinge.m[11]};
                anchorMask=anchor.Store(current.world.m,hinge,point,requestedAngles)?mask:0;
            }
            float next[3]={requestedAngles[0],requestedAngles[1],roll};
            if(anchorMask==mask&&anchor.Get(current.world.m,point,next)
                &&bounds[0].Apply(trampoline_NativeAngularUpdate,next[0],requestedAngles[0])
                &&bounds[1].Apply(trampoline_NativeAngularUpdate,next[1],requestedAngles[1])){
                memcpy(replacement,requestedAngles,sizeof(requestedAngles));use=true;
            }else Cancel(true);
        }
    }
    ReleaseSRWLockExclusive(&lock);
    return use;
}
static void HookAim(void* object,const float* angles){
    float replacement[3];const bool use=PhysicalAim(object,angles,replacement,false);
    originalAim(object,use?replacement:angles);
}
static void HookPublishPose(void* object){
    // Native +375270 skips +375800 until mounting is complete, but publishes
    // the gun's yaw/pitch to its existing animation every update at +376D00.
    // Fill only that missing entry-phase aim step, before the original pose
    // publisher. Use the same native angular limits and original damping;
    // never advance mounting, camera transitions or fire eligibility here.
    float angles[3];
    if(PhysicalAim(object,nullptr,angles,true))originalAim(object,angles);
    originalPublishPose(object);
}
static bool HookAction(void* object,int action,int flags,int source){
    // Only the qualified physical context reserves the primary press. Our
    // dispatcher calls the original directly; all releases still reach Metro.
    bool reserve=false;
    if(action==29&&(flags&1)&&InterlockedCompareExchange(&contextActive,0,0)){
        AcquireSRWLockShared(&lock);reserve=object==target.entity&&Fresh();ReleaseSRWLockShared(&lock);
    }
    return reserve?true:originalAction(object,action,flags,source);
}
static void HookBeginFire(void* weapon){
    // Metro's native callback +377E4F reaches this fire interface
    // directly, bypassing action29. A delayed authored event must not restart
    // fire after trigger release, tracking loss, or a fresh grip acquisition.
    bool reserve=false,allow=false;
    if(InterlockedCompareExchange(&contextActive,0,0)||InterlockedCompareExchange(&needsDispatch,0,0)){
        AcquireSRWLockShared(&lock);
        MountedTurretNative::Target current;
        reserve=target.entity&&weapon==target.entity+0x5f0&&(ownsMount||contextActive)
            &&ReadTarget(current)&&(current.mounted||current.attaching);
        allow=fireSent&&Fresh()&&input.allowed&&grips.held[1]&&input.valid[1]&&input.trigger>.5f;
        ReleaseSRWLockShared(&lock);
    }
    if(!reserve||allow)originalBeginFire(weapon);
}
static bool PhysicalShotDirection(const void* caller,void* weapon,const float* basis,float out[4],unsigned& heldGrips){
    // +3764C0 can replace the barrel ray with its authored target within15deg.
    // The physical gun must use the SAME native muzzle basis that this caller
    // already passes to dispersion. Never touch its retained target/reference,
    // origin, spread, random state, or any other weapon's call.
    if(!api.base||caller!=api.base+0x37670c||!InterlockedCompareExchange(&contextActive,0,0))return false;
    bool use=false;
    AcquireSRWLockShared(&lock);
    if(target.entity&&weapon==target.entity+0x5f0
        &&ownsMount&&grips.Mask()&&Fresh()&&input.allowed
        &&MountedTurretNative::StillMounted(api,target)){
        heldGrips=grips.Mask();
        __try {
            // The +78 getter reads this exact row. Copy four floats because
            // native dispersion loads a full SIMD vector, even for a 3D ray.
            if(basis==reinterpret_cast<const float*>(target.entity+0x750)){
                const float length=basis[8]*basis[8]+basis[9]*basis[9]+basis[10]*basis[10];
                if(NativeVisualReplay::MountFinite(basis+8,4)&&length>.99f&&length<1.01f){
                    memcpy(out,basis+8,16);use=true;
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    ReleaseSRWLockShared(&lock);
    return use;
}
static void NoteMountedRecoil(const void* caller,const void* owner,unsigned heldGrips){
    // The same DSHK dispatcher fires for NPCs, and a player shot can use its
    // native aim. Use the shot's owner independently of physical recentering.
    if(!api.base||caller!=api.base+0x37670c)return;
    void* player=nullptr;
    if(ResolveMetroPlayer(&player)&&player&&HapticEntity(owner)==player)
        QueueGameplayHaptics(GameplayHaptics::EventKind::WeaponFire,
            {3850,static_cast<std::uint16_t>((heldGrips&1)?2750:0),51});
}
static uintptr_t HookDisperseShot(void* weapon,const float* origin,const float* direction,
    const float* basis,float spread,void* ammunition,void* fireData,void* owner,void* source,
    int flag10,int flag11,int flag12){
    float barrel[4];
    unsigned heldGrips=0;
    const void* caller=_ReturnAddress();
    const bool use=PhysicalShotDirection(caller,weapon,basis,barrel,heldGrips);
    NoteMountedRecoil(caller,owner,heldGrips);
    return originalDisperseShot(weapon,origin,use?barrel:direction,basis,spread,
        ammunition,fireData,owner,source,flag10,flag11,flag12);
}
static void Initialize(){
    if(attempted)return;attempted=true;
    const auto base=reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
    if(!api.Initialize(base))return;
    HMODULE module=nullptr;wchar_t path[MAX_PATH]={};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&Initialize),&module))return;
    const DWORD length=GetModuleFileNameW(module,path,ARRAYSIZE(path));
    if(!length||length>=ARRAYSIZE(path))return;
    auto slash=wcsrchr(path,L'\\');if(!slash)return;slash[1]=0;
    if(wcscat_s(path,L"mounted_turret_pose.bin"))return;
#if defined(METRO_EMBEDDED_RELOAD)
    const HRSRC resource=FindResourceW(module,L"MR_MOUNTED_TURRET_POSE_BIN",MAKEINTRESOURCEW(10));
    const HGLOBAL loaded=resource?LoadResource(module,resource):nullptr;
    if(!loaded||!pose.Decode(LockResource(loaded),SizeofResource(module,resource)))return;
#else
    FILE* file=nullptr;_wfopen_s(&file,path,L"rb");if(!file)return;
    unsigned char bytes[2801];const auto count=fread(bytes,1,sizeof(bytes),file);fclose(file);
    if(!pose.Decode(bytes,count))return;
#endif
    if(VRMenu::LeftHandedActive()&&(!pose.OppositeGripParent(0,oppositeGripParents[0])
        ||!pose.OppositeGripParent(1,oppositeGripParents[1])))return;
    static const BYTE aim[]={0x48,0x89,0x5c,0x24,0x18,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xda};
    static const BYTE action[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    static const BYTE fire[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x81,0xd0,0xfe,0xff,0xff};
    static const BYTE disperse[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x55,0x56,0x57,0x48,0x81,0xec,0xc0,0x00,0x00,0x00};
    static const BYTE shotCall[]={0xe8,0x34,0x8b,0xf1,0xff};
    static const BYTE publish[]={0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x30,0x0f,0x29,0x74,0x24,0x20};
    if(memcmp(base+0x375800,aim,sizeof(aim))||memcmp(base+0x375980,action,sizeof(action))
        ||memcmp(base+0x376e90,fire,sizeof(fire))||memcmp(base+0x28f240,disperse,sizeof(disperse))
        ||memcmp(base+0x376707,shotCall,sizeof(shotCall))||memcmp(base+0x376d00,publish,sizeof(publish)))return;
    SIZE_T ids[5]={};DWORD error=cHookMgr.Hook(ids,reinterpret_cast<LPVOID*>(&originalAim),
        const_cast<BYTE*>(base)+0x375800,HookAim);
    if(!error)error=cHookMgr.Hook(ids+1,reinterpret_cast<LPVOID*>(&originalAction),
        const_cast<BYTE*>(base)+0x375980,HookAction);
    if(!error)error=cHookMgr.Hook(ids+2,reinterpret_cast<LPVOID*>(&originalBeginFire),
        const_cast<BYTE*>(base)+0x376e90,HookBeginFire);
    if(!error)error=cHookMgr.Hook(ids+3,reinterpret_cast<LPVOID*>(&originalDisperseShot),
        const_cast<BYTE*>(base)+0x28f240,HookDisperseShot);
    if(!error)error=cHookMgr.Hook(ids+4,reinterpret_cast<LPVOID*>(&originalPublishPose),
        const_cast<BYTE*>(base)+0x376d00,HookPublishPose);
    if(error){for(auto id:ids)if(id)cHookMgr.Unhook(id);return;}
    InterlockedExchange(&ready,1);
    LogInfo("VRPose mounted turret: authored DSHK grips and native controls ready\n");
}
static void ConfirmGameplay(){
    // A cold trolley checkpoint has no ammo-HUD marker to open gameplay.
    // Admit only its fully qualified, locally mounted, unpaused native gun.
    // Ordinary menus and authored cameras do not satisfy this ownership chain.
    if(IsGameplayModeActive())return;
    Initialize();if(!InterlockedCompareExchange(&ready,0,0))return;
    void* player=nullptr;MountedTurretNative::Target mounted;
    if(!api.base[0xd07664]&&ResolveMetroPlayer(&player)&&NativeAllowed(static_cast<BYTE*>(player))
        &&MountedTurretNative::ReadMounted(api,player,mounted)
        &&MountedTurretNative::TrolleyMounted(api,mounted))NotifyGameplayHUDConfirmed();
}
static void RefreshDraw(){
    if(!G)return;
    const unsigned generation=StereoTwin::gViewGeneration,recenter=GetControllerRecenterGeneration();
    if(draw.frame==G->frame_no&&draw.generation==generation&&draw.recenter==recenter)return;
    // AER shares the first camera center across the pair. Keep the same
    // trolley frame for input only. The rendered hands still follow the
    // actual visual published for each eye.
    unsigned firstFrame=0;
    const auto pairedEntity=trolley&&draw.context&&draw.trolleyEntity
        &&draw.generation==generation&&draw.recenter==recenter
        &&GetAlternateEyeActorPairFrame(&firstFrame)&&draw.frame==firstFrame
        &&firstFrame+1==G->frame_no?draw.trolleyEntity:nullptr;
    float pairedWorld[12];
    if(pairedEntity)memcpy(pairedWorld,draw.rendered,sizeof(pairedWorld));
    draw={};draw.frame=G->frame_no;
    draw.generation=generation;draw.recenter=recenter;
    MountedTurretNative::Target current;
    draw.context=InterlockedCompareExchange(&contextActive,0,0)&&Fresh()
        &&G->vrCachedViewValid&&G->vrStereoParamsValid&&ReadTarget(current)
        &&MountedTurretNative::StillHandContext(api,current,ownsMount&&grips.Mask());
    if(!draw.context)return;
    draw.mask=grips.Mask();float world[12];
    const bool placed=trolley?MountedTurretNative::RenderWorldFromPose(current,world,draw.rendered)
        :MountedTurretNative::WorldFromPose(current,world);
    if(!placed){draw.context=false;draw.mask=0;return;}
    if(trolley){
        draw.trolleyEntity=current.entity;
        if(pairedEntity&&pairedEntity==current.entity)memcpy(draw.rendered,pairedWorld,sizeof(pairedWorld));
    }
    // Freeze one post-animation world parent for both hands and both eyes.
    float parent[12];NativeVisualReplay::MountMultiply(G->vrCachedView3x4,world,parent);
    for(unsigned side=0;side<2;++side){
        if(!(draw.mask&(1u<<side)))continue;
        if(VRMenu::LeftHandedActive())NativeVisualReplay::MountMultiply(parent,oppositeGripParents[side],draw.parent[side]);
        else memcpy(draw.parent[side],parent,48);
    }
}
}

static void ConfirmMountedTrolleyGameplay(){MountedTurretRuntime::ConfirmGameplay();}

static void ObserveMountedTurretAngular(void* controller,float* pending,float reference,float factor,
    bool bounded,const float* hard,bool softActive,const float* soft,float multiplier){
    using namespace MountedTurretRuntime;
    if(!InterlockedCompareExchange(&contextActive,0,0))return;
    AcquireSRWLockExclusive(&lock);
    const BYTE* player=input.player;
    const int axis=player&&pending==reinterpret_cast<const float*>(player+0xf48)?0:
        player&&pending==reinterpret_cast<const float*>(player+0xf4c)?1:-1;
    if(axis>=0&&bounds[axis].Store(controller,reference,factor,bounded,hard,softActive,soft,multiplier))
        boundsFrame[axis]=G->frame_no;
    ReleaseSRWLockExclusive(&lock);
}
static unsigned UpdateMountedTurretInput(bool haveLeft,bool haveRight,bool leftDown,bool rightDown,float trigger,
    bool blocked,float turn,unsigned* trolleyHands,bool* stationaryFocus){
    if(trolleyHands)*trolleyHands=0;
    if(stationaryFocus)*stationaryFocus=false;
    using namespace MountedTurretRuntime;Initialize();if(!InterlockedCompareExchange(&ready,0,0))return 0;
    Input next;next.frame=G->frame_no;next.tick=GetTickCount();next.trigger=trigger;
    next.down[0]=leftDown;next.down[1]=rightDown;next.units=GetTrackingWorldScale();
    next.generation=StereoTwin::gViewGeneration;next.recenter=GetControllerRecenterGeneration();
    next.device[0]=sChargerInputLeftIndex;next.device[1]=sHealingInputRightIndex;
    void* player=nullptr;EquipmentSnapshot snapshot;
    WorldContact::Affine worldFromHead;
    const bool context=ResolveMetroPlayer(&player)&&GetEquipmentSnapshot(snapshot,1)&&snapshot.body.valid
        &&G->vrCachedViewValid&&G->vrStereoParamsValid&&std::isfinite(next.units)&&next.units>0
        &&WorldCollisionRig::WorldFromHeadChart(G->vrCachedView3x4,G->vrCachedViewEyeOffset,worldFromHead);
    next.player=static_cast<const BYTE*>(player);next.epoch=context?snapshot.body.epoch:0;
    MountedTurretNative::Target focused;
    const bool lookingAtStationary=stationaryFocus&&context&&!VRMenu::GetSettings().gamepadMode
        &&MountedTurretNative::ReadFocusedStationary(api,next.player,focused);
    if(stationaryFocus)*stationaryFocus=lookingAtStationary;
    const bool have[]={haveLeft,haveRight};
    if(context)for(unsigned side=0;side<2;++side){float grip[12];
        next.valid[side]=have[side]&&(side==0?snapshot.leftValid:snapshot.rightValid)
            &&GetControllerHandModelPoseHeadRelative(side==0,grip);
        if(next.valid[side])next.point[side]=Transform(worldFromHead.m,
            {grip[3]*next.units,grip[7]*next.units,-grip[11]*next.units});
    }
    next.holstered=WeaponHolsterSuppressFire()||IsNativePrimaryEmptyForFreeHand();
    next.allowed=context&&!blocked&&NativeAllowed(next.player)&&IsGameplayModeActive()
        &&!VRMenu::GetSettings().gamepadMode;
    AcquireSRWLockExclusive(&lock);
    if(!SameInput(input,next)){
        Cancel(true);bounds[0].valid=bounds[1].valid=false;
        if(!ownsMount&&!fireSent&&!usePhase&&!wantsUnmount){
            reference.Set(api,nullptr);target={};wasMounted=false;preserveHolster=false;
        }
    }
    input=next;
    MountedTurretNative::Target mounted;
    if(MountedTurretNative::ReadMounted(api,next.player,mounted))Adopt(mounted);
    else if(lookingAtStationary&&focused.available)Adopt(focused);
    MountedTurretNative::Target current;const bool currentValid=ReadTarget(current);
    if(currentValid)target=current;
    else preserveHolster=false;
    const bool nextTrolley=currentValid&&MountedTurretNative::TrolleyMounted(api,current);
    if(trolley!=nextTrolley){
        Cancel(false);ownsMount=false;preserveHolster=false;wantsUnmount=false;
        trolley=nextTrolley;
    }
    if(wasMounted&&(!currentValid||!current.mounted)){
        Cancel(false);ownsMount=false;wantsUnmount=false;
        // flags3 is the native exit animation, still locally owned. Keep the
        // existing empty-primary lease until this and the hand latch finish.
        if(!currentValid||(!current.attaching&&!current.available))preserveHolster=false;
    }
    wasMounted=currentValid&&current.mounted;
    if(wasMounted){mountTime=0;wantsMount=false;}
    bool contactInside[2]={};
    // Native Use owns a multi-frame attachment animation. Its busy state is
    // neither an NPC takeover nor a lost grip. Retain only our pending lease;
    // Firing still requires Metro's completed mounted state.
    const bool pendingAttachment=ownsMount&&mountTime&&currentValid&&current.attaching;
    const bool eligible=next.allowed&&currentValid&&(current.available||pendingAttachment)
        &&(next.holstered||current.mounted||(preserveHolster&&ownsMount));
    if(eligible&&!trolley)for(unsigned side=0;side<2;++side){
        const auto contact=GripPoint(current,side);contactInside[side]=Near(next.point[side],contact,.085f*next.units);
        if(grips.held[side]&&(!next.valid[side]||!Near(next.point[side],contact,.65f*next.units)))Cancel(true);
    }
    const unsigned before=grips.Mask();
    bool supportReachingSyringes=false;
    if(trolley){
        // Metro owns attachment on this cart. Tracking supplies the two
        // physical hands automatically; grip release never sends native Use.
        for(unsigned side=0;side<2;++side)grips.held[side]=eligible&&next.valid[side];
#if defined(METRO_GAS_MASK_VISUAL)
        // The scripted driver stays mounted. Free the support hand while it
        // reaches a chest syringe so the equipment picker can see its Grip.
        // Use the raw controller because the rendered hand is turret-pinned.
        if(eligible&&next.valid[0]&&sHealingKnown&&sHealingCount){
            const unsigned count=(std::min)(sHealingCount,5u);
            for(unsigned i=0;i<count&&!supportReachingSyringes;++i){
                float mount[12];
                if(!EquipmentMount(EquipmentLayout::Syringes,snapshot.body,HealingVisual::Anchor(i),mount))continue;
                const float x=snapshot.left[3]-mount[3],y=snapshot.left[7]-mount[7],z=snapshot.left[11]-mount[11];
                supportReachingSyringes=x*x+y*y+z*z<=.18f*.18f;
            }
        }
        if(supportReachingSyringes)grips.held[0]=false;
#endif
    }else grips.Update(next.frame,eligible,next.valid,next.down,contactInside);
    const unsigned held=grips.Mask();
    if(before&&!held)Cancel(true);
    if(held&&!before){preserveHolster=!trolley&&next.holstered;ownsMount=true;triggerNeutral=false;
        if(!current.mounted)wantsMount=true;}
    if(held!=before)anchorMask=0;
    // The controllers were placed using the last rendered view. Match that
    // view to the same trolley visual before the simulation moves it again.
    // Keep the pivot, direction and native limits in the live simulation.
    if(trolley&&held&&draw.context&&draw.trolleyEntity==current.entity
        &&draw.generation==next.generation&&draw.recenter==next.recenter
        &&next.frame-draw.frame<=1){
        float inverse[12];
        if(NativeVisualReplay::MountInverse(draw.rendered,inverse)){
            input.localHand=Transform(inverse,HeldPoint(held));
            input.trolleyLocal=true;
        }
    }
    if((held&2)&&!(before&2))triggerNeutral=false;
    if(trigger<.1f)triggerNeutral=true;
    platformTurn=0;
    if(trolley&&next.allowed&&std::isfinite(turn)&&fabsf(turn)>.35f)
        platformTurn=(turn>0?1.f:-1.f)*((std::min)(fabsf(turn),1.f)-.35f)/.65f;
    // Gloves lock as soon as a physical grip is accepted. Native Use can take
    // over a second to attach the actor; that animation must not reclaim them.
    // Entry-phase aim runs at native pose publication; firing still waits for
    // completed native mounted ownership.
    const bool active=next.allowed&&currentValid&&(current.mounted
        ||(ownsMount&&held&&(current.available||current.attaching)))&&(next.valid[0]||next.valid[1]);
    // Taking physical ownership must also stop a fire latch inherited from
    // native controls or an earlier scripted callback, before neutral rearm.
    if(active&&!InterlockedCompareExchange(&contextActive,0,0))stopNativeFire=true;
    InterlockedExchange(&contextActive,active?1:0);
    InterlockedExchangePointer(&aimEntity,held&&active?const_cast<BYTE*>(current.entity):nullptr);
    InterlockedExchange(&needsDispatch,held||ownsMount||wantsMount||wantsUnmount||fireSent||usePhase||stopNativeFire||platformTurning);
    if(trolleyHands&&trolley&&active&&current.mounted)*trolleyHands=held;
    const unsigned consumed=(held|before)&~(supportReachingSyringes?1u:0u);
    ReleaseSRWLockExclusive(&lock);return consumed;
}
static bool MountedTurretTrolleyControlsActive(){
    using namespace MountedTurretRuntime;
    if(!InterlockedCompareExchange(&contextActive,0,0))return false;
    AcquireSRWLockShared(&lock);
    const bool active=trolley&&Fresh()&&input.allowed&&MountedTurretNative::StillMounted(api,target);
    ReleaseSRWLockShared(&lock);return active;
}
static void DispatchMountedTurretInput(){
    using namespace MountedTurretRuntime;
    if(!InterlockedCompareExchange(&ready,0,0)||!InterlockedCompareExchange(&needsDispatch,0,0))return;
    static unsigned dispatched=~0u,dispatchTick=0;
    const unsigned tick=GetTickCount();if(dispatched==G->frame_no&&DWORD(tick-dispatchTick)<100)return;
    dispatched=G->frame_no;dispatchTick=tick;
    // This entry is called on Metro's existing input dispatcher. Native Use
    // queues actor attachment; it must never run on a renderer/RPC worker.
    MountedTurretNative::Reference lease;MountedTurretNative::Target current;
    MountedTurretNative::Reference steeringLease;
    bool stopPlatform=false;float turn=0;
    bool fire=false,releaseFire=false,pressUse=false,releaseUse=false;
    AcquireSRWLockExclusive(&lock);
    const unsigned time=*reinterpret_cast<const unsigned*>(api.base+0xd076a4);
    const bool valid=ReadTarget(current);
    const bool usable=valid&&current.available;
    const bool nativeAllowed=NativeAllowed(input.player);
    const bool allowed=Fresh()&&input.allowed&&nativeAllowed;
    const auto platform=valid&&trolley&&current.mounted?MountedTurretNative::TrolleyPlatform(api,current):nullptr;
    turn=allowed&&platform?platformTurn:0.f;
    if(turn!=0&&api.rotatePositive&&api.rotateNegative&&api.rotateButtons){
        if(!platformReference.cell)platformReference.Set(api,const_cast<BYTE*>(platform));
        steeringLease.Set(api,const_cast<BYTE*>(platform));platformTurning=true;
    }else if(platformTurning){
        // Retain the native parent through release. A transferred/NPC-owned
        // gun must not receive a late player stop command.
        if(valid&&MountedTurretNative::StillHandContext(api,current,true)&&platformReference.cell){
            const auto payload=MountedTurretNative::Pointer(platformReference.cell);
            if(payload&&MountedTurretNative::Pointer(current.entity+0x118)==platformReference.cell){
                steeringLease.Set(api,const_cast<BYTE*>(payload-0xa0));stopPlatform=true;
            }
        }
        platformTurning=false;platformReference.Set(api,nullptr);
    }
    if(stopNativeFire&&usable&&current.mounted){releaseFire=true;stopNativeFire=false;}
    if(!valid)stopNativeFire=false;
    if(!Fresh()){Cancel(true);InterlockedExchange(&contextActive,0);}
    if(fireSent&&(!usable||!allowed||!grips.held[1]||input.trigger<=.5f)){releaseFire=usable;fireSent=false;}
    if(usable&&allowed&&current.mounted&&grips.held[1]&&triggerNeutral&&input.valid[1]
        &&input.trigger>.5f&&!fireSent){fire=true;fireSent=true;}
    if(usePhase&&time-useTime>=150){releaseUse=valid;usePhase=0;}
    if(nativeAllowed&&usable&&!usePhase&&!releaseUse){
        if(wantsUnmount&&current.mounted){pressUse=true;wantsUnmount=false;ownsMount=false;}
        else if(allowed&&wantsMount&&!current.mounted&&grips.Mask()){pressUse=true;wantsMount=false;mountTime=time;}
        if(pressUse){usePhase=1;useTime=time;}
    }
    if(ownsMount&&!current.mounted&&mountTime&&time-mountTime>2500){Cancel(false);ownsMount=false;preserveHolster=false;}
    if(!valid||(!grips.Mask()&&!current.mounted&&!usePhase&&!wantsMount&&!mountTime)){
        ownsMount=false;wantsUnmount=false;
        if(!valid||(!current.attaching&&!current.available))preserveHolster=false;
    }
    InterlockedExchange(&needsDispatch,grips.Mask()||ownsMount||wantsMount||wantsUnmount||fireSent||usePhase||stopNativeFire||platformTurning);
    if((fire||releaseFire||pressUse||releaseUse)&&valid)
        lease.Set(api,const_cast<BYTE*>(current.entity));
    if(!valid&&!fireSent&&!usePhase&&!ownsMount)reference.Set(api,nullptr);
    ReleaseSRWLockExclusive(&lock);
    if(steeringLease.cell){
        void* parent=const_cast<BYTE*>(MountedTurretNative::Pointer(steeringLease.cell)-0xa0);
        if(stopPlatform)api.rotateButtons(parent,false,false);
        else{
            // The authored trolley rotation uses150 degrees/second. The stick
            // supplies analog speed; native simulation time integrates motion.
            // duration0 selects the native immediate-speed form, so repeatedly
            // refreshing analog input cannot restart a scripted acceleration.
            const float speed=150.f*fabsf(turn);
            (turn>0?api.rotateNegative:api.rotatePositive)(parent,speed,0);
        }
        steeringLease.Set(api,nullptr);
    }
    if(lease.cell){
        // Native object destruction/ownership changes occur on this same
        // dispatcher; retain the reference across each original callback.
        if(releaseFire)originalAction(const_cast<BYTE*>(current.entity),29,2,0x110);
        if(fire)originalAction(const_cast<BYTE*>(current.entity),29,1,0x110);
        void* playerRef=const_cast<BYTE*>(current.playerReference);
        if(pressUse)api.press(const_cast<BYTE*>(current.entity),&playerRef);
        if(releaseUse)api.release(const_cast<BYTE*>(current.entity),&playerRef);
        lease.Set(api,nullptr);
    }
}
static bool MountedTurretCollision(const void* bodyReference,unsigned role){
    using namespace MountedTurretRuntime;
    if(role>1||!InterlockedCompareExchange(&ready,0,0))return false;
    bool exclude=false;AcquireSRWLockExclusive(&lock);
    if(Fresh()&&input.allowed&&input.valid[role]&&(input.holstered||target.mounted)){
        if(collisionReference!=bodyReference||collisionFrame!=G->frame_no){
            collisionReference=bodyReference;collisionFrame=G->frame_no;
            collisionUsable=MountedTurretNative::Read(api,input.player,bodyReference,collisionTarget)
                &&(collisionTarget.available||(reference.cell==bodyReference&&ownsMount&&collisionTarget.attaching));
            if(collisionUsable){
                collisionPoints[0]=GripPoint(collisionTarget,0);collisionPoints[1]=GripPoint(collisionTarget,1);
            }
        }
        if(collisionUsable){
            const auto point=collisionPoints[role];
            if(reference.cell!=bodyReference&&Near(input.point[role],point,.22f*input.units))Adopt(collisionTarget);
            // The recorded free-hand solve blocks at .09-.22m from the handle.
            // Clear only this gun in its existing approach volume; acquisition
            // still requires the original .085m contact and a fresh grip edge.
            exclude=reference.cell==bodyReference&&(grips.held[role]||Near(input.point[role],point,.22f*input.units));
        }
    }
    ReleaseSRWLockExclusive(&lock);return exclude;
}
bool MountedTurretControllerHandsActive(){
    using namespace MountedTurretRuntime;
    if(!InterlockedCompareExchange(&contextActive,0,0))return false;
    // Input/ownership callers must not freeze a pre-animation draw parent.
    AcquireSRWLockShared(&lock);const bool active=Fresh()
        &&MountedTurretNative::StillHandContext(api,target,ownsMount&&grips.Mask());
    ReleaseSRWLockShared(&lock);return active;
}
bool MountedTurretOwnsDetachedHandRig(const void* parent){
    using namespace MountedTurretRuntime;
    if(!parent||!InterlockedCompareExchange(&ready,0,0))return false;
    AcquireSRWLockShared(&lock);
    // Metro keeps its mounted hand actor alive during both the attach and
    // release animations. Its native owner survives releasing the last grip.
    const bool active=target.entity==parent&&Fresh()&&input.allowed
        &&MountedTurretNative::StillHandContext(api,target,target.attaching||(ownsMount&&grips.Mask()));
    ReleaseSRWLockShared(&lock);
    return active;
}
bool MountedTurretHandHeld(bool left){
    using namespace MountedTurretRuntime;if(!InterlockedCompareExchange(&ready,0,0))return false;
    AcquireSRWLockExclusive(&lock);RefreshDraw();const bool held=draw.context&&(draw.mask&(left?1:2));ReleaseSRWLockExclusive(&lock);return held;
}
bool ApplyMountedTurretHandPose(unsigned family,bool left,float* palette,unsigned floats,float* parent){
    using namespace MountedTurretRuntime;if(!InterlockedCompareExchange(&ready,0,0))return false;
    AcquireSRWLockExclusive(&lock);RefreshDraw();const bool held=draw.context&&(draw.mask&(left?1:2));
    const bool ok=held&&(!palette||pose.Apply(family,left,palette,floats));
    if(ok&&parent)memcpy(parent,draw.parent[left?0:1],48);
    ReleaseSRWLockExclusive(&lock);return ok;
}
static bool MountedTurretKeepsHolster(){
    using namespace MountedTurretRuntime;AcquireSRWLockShared(&lock);
    bool keep=preserveHolster;
    const bool settled=keep&&!ownsMount&&!wantsUnmount&&!usePhase&&!wasMounted
        &&target.available&&!target.mounted&&!target.attaching;
    ReleaseSRWLockShared(&lock);
    // Do not call the scripted predicate while holding our lock. Its cached
    // player-owner test qualifies idle turret references below.
    if(settled&&!ScriptedHandPerformanceActive()){
        AcquireSRWLockExclusive(&lock);
        if(!ownsMount&&!wantsUnmount&&!usePhase&&!wasMounted
            &&target.available&&!target.mounted&&!target.attaching)preserveHolster=false;
        keep=preserveHolster;ReleaseSRWLockExclusive(&lock);
    }
    return keep;
}
static bool MountedTurretIdleLookTarget(const BYTE* player){
    using namespace MountedTurretRuntime;
    if(!player||!InterlockedCompareExchange(&ready,0,0))return false;
    return MountedTurretNative::IdleLookTarget(api,player);
}
