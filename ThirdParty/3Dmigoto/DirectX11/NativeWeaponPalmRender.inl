namespace NativeWeaponPalmRender {
static ID3D11DeviceContext1* owner=nullptr;
static unsigned frame=~0u;
static unsigned long long generation=0;
static float journalPalm[12];
static unsigned journalFrame=~0u;
static unsigned long long journalGeneration=0;
static ID3D11DeviceContext1* journalOwner=nullptr;
static float journalAffine[12],journalScale=0.f;

static bool JournalPlacement(ID3D11DeviceContext1* context,float scale,float out[12],
    const float rotation[9],const float* trackedPosition) {
    if(journalOwner!=context||journalFrame!=G->frame_no
        ||journalGeneration!=StereoTwin::gViewGeneration)return false;
    if(journalScale!=scale){
        float grip[12];
        const float units=VRPose::GetTrackingWorldScale();
        if(VRPose::GetControllerHandModelPoseHeadRelative(false,grip)){
            if(!ControllerHandMount::HeadParent(grip,journalPalm,units,scale,journalAffine,true))return false;
        }else{
            // Grasp poses and raw controller poses do not describe anatomical
            // palm axes. Keep the legacy rotation and anchor its translation.
            float target[3];
            if(VRPose::GetControllerAttachmentPoseHeadRelative(false,ControllerGripPose::Space::OpenXRGrip,grip)
                ||VRPose::GetControllerAttachmentPoseHeadRelative(false,ControllerGripPose::Space::HandGrip,grip)){
                target[0]=grip[3]*units;target[1]=grip[7]*units;target[2]=-grip[11]*units;
            }else{
                if(!trackedPosition)return false;
                memcpy(target,trackedPosition,sizeof(target));
            }
            for(unsigned r=0;r<3;++r){
                journalAffine[r*4+3]=target[r];
                for(unsigned c=0;c<3;++c){
                    const float basis=rotation[r*3+c]*scale*(c==0?-1.f:1.f);
                    journalAffine[r*4+c]=basis;
                    journalAffine[r*4+3]-=basis*journalPalm[c*4+3];
                }
            }
        }
        if(!ControllerWeaponMount::InFirstEyeChart(journalAffine,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],journalAffine))return false;
        journalScale=scale;
    }
    memcpy(out,journalAffine,sizeof(journalAffine));
    return true;
}

static void Note(ID3D11DeviceContext1* context,HandArmFamily::Kind family) {
    const auto gen=StereoTwin::gViewGeneration;
    const bool journal=VRMenu::LeftHandedActive()&&VRPose::IsJournalPresented();
    if(!context||!gen||(owner==context&&generation==gen&&frame==G->frame_no)
        ||VRMenu::GetSettings().gamepadMode
        ||(!journal&&VRPose::IsNativePrimaryEmptyForFreeHand())
        ||VRPose::ScriptedHandPerformanceActive())return;
    const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);
    const auto* parent=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
    if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no
        ||raw->second.data.size()!=3856||!parent||sIAStrides[1]!=64)return;
    float modelPalm[12],nativePalm[12];
    if(!ControllerHandMount::ModelFromGrip(reinterpret_cast<const float*>(raw->second.data.data()),
        964,HandArmFamily::Get(family).palms[1],false,modelPalm))return;
    NativeVisualReplay::MountMultiply(reinterpret_cast<const float*>(parent),modelPalm,nativePalm);
    if(journal){
        memcpy(journalPalm,nativePalm,sizeof(journalPalm));
        journalOwner=context;journalGeneration=gen;journalFrame=G->frame_no;
        journalScale=0.f;
        owner=context;generation=gen;frame=G->frame_no;
        return;
    }
    float bounds[6],nativeBounds[6];bool bounded=VRPose::GetWorldHandBounds(unsigned(family),false,
        reinterpret_cast<const float*>(raw->second.data.data()),964,bounds);
    if(bounded){for(unsigned r=0;r<3;++r){nativeBounds[r]=1.e20f;nativeBounds[r+3]=-1.e20f;}
        const auto* m=reinterpret_cast<const float*>(parent);
        for(unsigned corner=0;corner<8;++corner)for(unsigned r=0;r<3;++r){
            const float point=m[r*4]*(corner&1?bounds[3]:bounds[0])+m[r*4+1]*(corner&2?bounds[4]:bounds[1])
                +m[r*4+2]*(corner&4?bounds[5]:bounds[2])+m[r*4+3];
            nativeBounds[r]=(std::min)(nativeBounds[r],point);nativeBounds[r+3]=(std::max)(nativeBounds[r+3],point);
        }
    }
    VRPose::NoteNativeWeaponPalm(nativePalm,gen,bounded?nativeBounds:nullptr);
#if defined(METRO_WEAPON_HOLSTER)
    VRPose::ObserveNativeSupportHand(unsigned(family), reinterpret_cast<const float*>(parent),
        reinterpret_cast<const float*>(raw->second.data.data()));
#endif
    owner=context;generation=gen;frame=G->frame_no;
}
}
