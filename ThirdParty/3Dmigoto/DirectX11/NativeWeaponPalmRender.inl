namespace NativeWeaponPalmRender {
static ID3D11DeviceContext1* owner=nullptr;
static unsigned frame=~0u;
static unsigned long long generation=0;
static void Note(ID3D11DeviceContext1* context,HandArmFamily::Kind family) {
    const auto gen=StereoTwin::gViewGeneration;
    if(!context||!gen||(owner==context&&generation==gen&&frame==G->frame_no)
        ||VRMenu::GetSettings().gamepadMode||VRMenu::GetSettings().leftHandedMode
        ||VRPose::IsNativePrimaryEmptyForFreeHand()||VRPose::ScriptedHandPerformanceActive())return;
    const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);
    const auto* parent=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
    if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no
        ||raw->second.data.size()!=3856||!parent||sIAStrides[1]!=64)return;
    float modelPalm[12],nativePalm[12];
    if(!ControllerHandMount::ModelFromGrip(reinterpret_cast<const float*>(raw->second.data.data()),
        964,HandArmFamily::Get(family).palms[1],false,modelPalm))return;
    NativeVisualReplay::MountMultiply(reinterpret_cast<const float*>(parent),modelPalm,nativePalm);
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
