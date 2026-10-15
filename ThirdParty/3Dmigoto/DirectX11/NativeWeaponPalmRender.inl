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
    VRPose::NoteNativeWeaponPalm(nativePalm,gen);
    owner=context;generation=gen;frame=G->frame_no;
}
}
