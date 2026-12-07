namespace ManualReloadLooseRuntime {
struct BigunFrame {
    Owner owner;
    const BYTE* resource=nullptr;
    unsigned frame=~0u,rootEyes=0,shellEyes[2]={},captureFrame[2]={~0u,~0u};
    ManualReloadBigun::Layout layout;
    std::uintptr_t vertexBuffer=0,indexBuffer=0;
    std::uint64_t vertexSize=0,indexSize=0,sourceVertex[2]={},sourceIndex[2]={};
    float expected[25][12]={},target[25][12]={},skin[25][12]={},partDelta[25][12]={},rootInverse[12]={},receiver[12]={};
    float tolerance[3]={};
    bool modified[25]={},valid=false;
};
static BigunFrame bigunFrame;
static bool RefreshBigunFrame(const Native& current){
    Presentation shown;ManualReloadBigun::Mechanism mechanism;
    AcquireSRWLockShared(&lock);
    const bool cached=bigunFrame.owner==current.owner&&bigunFrame.resource==current.resource&&bigunFrame.frame==G->frame_no&&bigunFrame.valid;
    shown=presentation;mechanism=bigunMechanism;ReleaseSRWLockShared(&lock);
    if(cached)return true;
    if(!current.bigun||!current.allowed||!shown.affineValid||shown.affineFrame!=G->frame_no||shown.owner!=current.owner
        ||!G->vrCachedViewValid||!Owns(current)||!Geometry(current))return false;
    float skin[25][12],root[12],inverseRoot[12],world[12],inverseView[12],view[12],gun[12],receiver[12];
    __try {const auto* nativeSkin=*reinterpret_cast<const float* const*>(current.resource+0x50);if(!nativeSkin)return false;
        for(unsigned bone=0;bone<25;++bone)memcpy(skin[bone],nativeSkin+36*bone+12,48);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    if(!MountFinite(&skin[0][0],25*12)||!MountInverse(skin[21],inverseRoot)
        ||!MountInverse(G->vrViewCorrection3x4,inverseView)||!ManualReloadRenderRuntime::World(current.hud,world))return false;
    MountMultiply(inverseView,G->vrCachedView3x4,view);MountMultiply(view,world,gun);
    MountMultiply(gun,skin[21],root);MountMultiply(shown.affine,root,receiver);
    float opening[12];if(!ManualReloadBigun::Opening(mechanism.emptyOpening,mechanism.opening,opening))return false;
    float expected[25][12],target[25][12],desiredSkin[25][12],partDelta[25][12]={},tolerance[3];bool modified[25]={};
    if(!ManualReloadVisual::RigidJoinTolerance(world,world,root,tolerance))return false;
    const auto now=GetTickCount64();
    for(unsigned bone=0;bone<25;++bone){
        MountMultiply(gun,skin[bone],expected[bone]);MountMultiply(shown.affine,expected[bone],target[bone]);
        memcpy(desiredSkin[bone],skin[bone],48);
        if(!current.quiet)continue;
        float relative[12],desired[12];bool moving=false;
        if(bone==15){memset(target[bone],0,48);memset(desiredSkin[bone],0,48);moving=!ManualReloadVisual::Zero(skin[bone]);}
        else if(ManualReloadBigun::HammerTarget(bone,mechanism,now,relative)){
            MountMultiply(receiver,relative,target[bone]);MountMultiply(skin[21],relative,desiredSkin[bone]);moving=true;
        }else if(mechanism.opening>0&&(bone==17||bone==22||(bone>=3&&bone<=14))&&!ManualReloadVisual::Zero(skin[bone])){
            MountMultiply(inverseRoot,skin[bone],relative);MountMultiply(opening,relative,desired);MountMultiply(receiver,desired,target[bone]);MountMultiply(skin[21],desired,desiredSkin[bone]);moving=true;
        }
        if(bone==15)modified[bone]=moving;
        else if(moving&&!ManualReloadVisual::Near(skin[bone],desiredSkin[bone]))
            modified[bone]=ManualReloadVisual::LocalRigidDelta(skin[bone],desiredSkin[bone],partDelta[bone]);
    }
    AcquireSRWLockExclusive(&lock);
    if(native.owner!=current.owner){ReleaseSRWLockExclusive(&lock);return false;}
    if(bigunFrame.owner!=current.owner||bigunFrame.resource!=current.resource)bigunFrame={};
    bigunFrame.owner=current.owner;bigunFrame.resource=current.resource;bigunFrame.frame=G->frame_no;bigunFrame.rootEyes=0;
    memset(bigunFrame.shellEyes,0,sizeof(bigunFrame.shellEyes));bigunFrame.valid=true;
    memcpy(bigunFrame.expected,expected,sizeof(expected));memcpy(bigunFrame.target,target,sizeof(target));
    memcpy(bigunFrame.skin,desiredSkin,sizeof(desiredSkin));
    memcpy(bigunFrame.partDelta,partDelta,sizeof(partDelta));
    memcpy(bigunFrame.modified,modified,sizeof(modified));memcpy(bigunFrame.rootInverse,inverseRoot,48);
    memcpy(bigunFrame.receiver,receiver,48);memcpy(bigunFrame.tolerance,tolerance,sizeof(tolerance));
    ReleaseSRWLockExclusive(&lock);return true;
}
static bool BigunPart(const ManualReloadBigun::Range& range,std::uint64_t vertex,const float parent[12],
    const ManualReloadBigun::Part*& part,Native& current){
    AcquireSRWLockShared(&lock);current=native;const bool enabled=valid&&current.bigun&&GetTickCount64()-observed<=250;ReleaseSRWLockShared(&lock);
    if(!enabled||!VRMenu::ManualReloadActive()||(vertex!=0x65C62A5148831C58ull&&vertex!=0x9420C1D720E7C3B8ull)
        ||!Owns(current)||!RefreshBigunFrame(current))return false;
    std::uint64_t vertexSize=0,indexSize=0;
    if(range.indexCount==7929){
        AcquireSRWLockShared(&lock);const bool cached=bigunFrame.vertexBuffer==range.vertices&&bigunFrame.indexBuffer==range.indices;
        vertexSize=bigunFrame.vertexSize;indexSize=bigunFrame.indexSize;ReleaseSRWLockShared(&lock);
        if(!cached){D3D11_BUFFER_DESC v={},i={};
            reinterpret_cast<ID3D11Buffer*>(range.vertices)->GetDesc(&v);reinterpret_cast<ID3D11Buffer*>(range.indices)->GetDesc(&i);
            vertexSize=v.ByteWidth;indexSize=i.ByteWidth;
        }
    }
    AcquireSRWLockExclusive(&lock);
    if(bigunFrame.owner!=current.owner||bigunFrame.frame!=G->frame_no){ReleaseSRWLockExclusive(&lock);return false;}
    part=bigunFrame.layout.Find(range,current.owner.weapon,G->frame_no);
    // The opaque barrel and rear cocking linkage can draw before the receiver.
    // Their packed draws already contain the new camera on a body turn, while
    // the HUD sample can still contain the previous one.
    const bool cockingLink=part&&bigunFrame.modified[part->bone]
        &&(range.indexCount==2106||range.indexCount==192||range.indexCount==84||range.indexCount==576);
    if(part&&!bigunFrame.rootEyes&&(range.indexCount==7929||range.indexCount==6693||cockingLink)
        &&!ManualReloadVisual::RigidParentNear(bigunFrame.expected[part->bone],parent,bigunFrame.tolerance)
        &&HandFingerPose::Rigid(ManualReloadHandling::Affine(parent))){
        float inverse[12],correction[12];
        if(MountInverse(bigunFrame.expected[part->bone],inverse)){
            MountMultiply(parent,inverse,correction);
            for(auto& expected:bigunFrame.expected)MountMultiply(correction,expected,expected);
        }
    }
    if(range.indexCount==7929){
        const bool joined=ManualReloadVisual::RigidParentNear(bigunFrame.expected[21],parent,bigunFrame.tolerance);
        if(joined&&bigunFrame.layout.RootRange(range,current.owner.weapon,G->frame_no,vertexSize,indexSize,true)){
            bigunFrame.vertexBuffer=range.vertices;bigunFrame.indexBuffer=range.indices;bigunFrame.vertexSize=vertexSize;bigunFrame.indexSize=indexSize;
        }
    }
    part=bigunFrame.layout.Find(range,current.owner.weapon,G->frame_no);
    const bool found=part&&ManualReloadVisual::RigidParentNear(bigunFrame.expected[part->bone],parent,bigunFrame.tolerance);
    ReleaseSRWLockExclusive(&lock);return found;
}
static bool BigunCollisionSkin(const void* hud,float* out,unsigned* count){
    if(!out||!VRMenu::ManualReloadActive())return false;
    Native current;AcquireSRWLockShared(&lock);current=native;const bool enabled=valid&&current.bigun;ReleaseSRWLockShared(&lock);
    if(!enabled||hud!=current.hud||!Owns(current)||!RefreshBigunFrame(current))return false;
    AcquireSRWLockShared(&lock);bool modified=false;for(bool value:bigunFrame.modified)modified=modified||value;
    const bool ready=modified&&bigunFrame.owner==current.owner&&bigunFrame.resource==current.resource&&bigunFrame.frame==G->frame_no;
    if(ready){memcpy(out,bigunFrame.skin,sizeof(bigunFrame.skin));if(count)*count=25;}
    ReleaseSRWLockShared(&lock);return ready;
}
}

bool IsBigunRenderWeapon(){
    return InterlockedCompareExchange(&ManualReloadLooseRuntime::bigunActive,0,0)!=0&&VRMenu::ManualReloadActive();
}
bool PrepareBigunReloadRigid(const ManualReloadBigun::Range& range,unsigned long long vertex,unsigned long long pixel,
    const float nativeParent[12],float out[12]){
    using namespace ManualReloadLooseRuntime;(void)pixel;
    if(!IsBigunRenderWeapon()||!range.Valid()||!nativeParent||!out)return false;
    const ManualReloadBigun::Part* part=nullptr;Native current;
    if(!BigunPart(range,vertex,nativeParent,part,current))return false;
    AcquireSRWLockShared(&lock);const bool changed=bigunFrame.owner==current.owner&&bigunFrame.frame==G->frame_no&&bigunFrame.modified[part->bone];
    if(changed)memcpy(out,bigunFrame.partDelta[part->bone],48);ReleaseSRWLockShared(&lock);return changed;
}
int ObserveBigunReloadRigid(const ManualReloadBigun::Range& range,unsigned eye,unsigned long long vertex,unsigned long long pixel,const float nativeParent[16]){
    using namespace ManualReloadLooseRuntime;
    if(!IsBigunRenderWeapon()||!range.Valid()||eye>1||!nativeParent)return -1;
    const ManualReloadBigun::Part* part=nullptr;Native current;
    if(!BigunPart(range,vertex,nativeParent,part,current))return -1;
    const bool shellBone=part->bone>=3&&part->bone<=16;
    const int source=shellBone&&range.indexCount==522&&vertex==0x65C62A5148831C58ull&&pixel==0x6597099FD3B895DBull?0:
        shellBone&&range.indexCount==6&&vertex==0x9420C1D720E7C3B8ull&&pixel==0xC60F5D5B4F618297ull?1:-1;
    AcquireSRWLockExclusive(&lock);
    if(bigunFrame.owner!=current.owner||bigunFrame.frame!=G->frame_no){ReleaseSRWLockExclusive(&lock);return -1;}
    if(part->bone==21&&range.indexCount==7929)bigunFrame.rootEyes|=1u<<eye;
    if(source>=0){
        bigunFrame.shellEyes[source]|=1u<<eye;
        if(!eye){
            if(shellAppearanceFrame!=G->frame_no){shellAppearance={};shellAppearanceFrame=G->frame_no;}
            shellAppearance.shell=true;shellAppearance.bigun=true;shellAppearance.mask|=1u<<source;
            shellAppearance.asset=reinterpret_cast<std::uintptr_t>(current.resource);shellAppearance.lifetime=current.owner.lifetime;
            memcpy(shellAppearance.material[source],nativeParent+12,16);
            bigunFrame.captureFrame[source]=G->frame_no;
            bigunFrame.sourceVertex[source]=range.vertexByte-part->vertexByte+(source?387232u:382688u);
            bigunFrame.sourceIndex[source]=range.indexByte-part->indexByte+(source?91152u:89874u);
        }
    }
    const unsigned routes=RequiredReloadDrawRoutes();
    if(bigunFrame.rootEyes==routes&&bigunFrame.shellEyes[0]==routes&&bigunFrame.shellEyes[1]==routes){renderReady=true;renderOwner=current.owner;bigunReadyFrame=G->frame_no;}
    ReleaseSRWLockExclusive(&lock);return source;
}
bool GetBigunReloadCapture(unsigned part,std::uint64_t* lifetime,std::uintptr_t* asset,std::uint64_t* vertexByte,std::uint64_t* indexByte){
    using namespace ManualReloadLooseRuntime;
    if(part>1||!lifetime||!asset||!vertexByte||!indexByte)return false;
    AcquireSRWLockShared(&lock);const bool ready=valid&&native.bigun&&bigunFrame.owner==native.owner
        &&bigunFrame.captureFrame[part]==G->frame_no&&shellAppearance.bigun&&(shellAppearance.mask&(1u<<part));
    if(ready){*lifetime=shellAppearance.lifetime;*asset=shellAppearance.asset;*vertexByte=bigunFrame.sourceVertex[part];*indexByte=bigunFrame.sourceIndex[part];}
    ReleaseSRWLockShared(&lock);return ready;
}
