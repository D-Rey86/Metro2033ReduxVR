#include "NextGenLighterData.h"
namespace NextGenHeldLighter {
static unsigned variant=0;
// -1 unrelated, 0 qualified native fallback, 1 qualified controller placement.
// Reuse the weapon submission's private112-byte VB and temporal history.
static int Mount(ID3D11DeviceContext1*context,UINT count,UINT start,INT base,
    UINT64 vs,UINT64 ps,float out[12]){
    if(count!=2499||vs!=0xB9ECCDBF5CCE75E3ull||ps!=0x65D3F6EB63837894ull
        ||!MatchesIKHandFamilyGeometry(context,start,base,count,NextGenLighterData::Geometry))return -1;
    variant=0;
    // The journal's separate native root contract is part of remaining UI
    // parity. Keep that presentation native until it is independently mapped.
    if(VRPose::IsJournalPresented())return 0;
    float parent[12],bones[36],centre[3],position[3],rotation[3];
    if(!NextGenArmRender::GetSubmittedModelParent(parent,variant)
        ||!VRPose::CopyNextGenNativeLighterBones(bones)||!NextGenLighterData::Centre(bones,centre))return 0;
    VRPose::GetLighterCalibration(position,rotation,variant);
    return NextGenLighterData::Pose(parent,centre,position,rotation,out)?1:0;
}
static void Publish(const NextGenInstanceFormat::Payload&native,
    const NextGenInstanceFormat::Payload&actual){
    if(VRPose::IsJournalPresented()){
        VRPose::MarkLighterBodyActive(1);sFinalLighterInstanceFrame=~0u;return;
    }
    memset(sNativeLighterInstance,0,sizeof(sNativeLighterInstance));
    memset(sFinalLighterInstance,0,sizeof(sFinalLighterInstance));
    memcpy(sNativeLighterInstance,native.current,48);memcpy(sFinalLighterInstance,actual.current,48);
    sNativeLighterInstance[15]=sFinalLighterInstance[15]=1;
    sNativeLighterInstanceFrame=sFinalLighterInstanceFrame=G->frame_no;
    sFinalLighterVariant=variant;VRPose::MarkLighterBodyActive(variant);
}
}
