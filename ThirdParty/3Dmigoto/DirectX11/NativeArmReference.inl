// Experimental live unmodified same-frame rig acquisition; no renderer state writes.
namespace ArmReference21 {
static HandArmNativeReference::Sample samples[2];static float palettes[2][964];
static ID3D11DeviceContext1* owner=nullptr;static unsigned long long generation=0;
static unsigned pairs=0;static bool ready=false;
#if defined(METRO_IK_DIAGNOSTICS)
static unsigned rejections=0,acquiredFrame=~0u;
#endif
static void Note(ID3D11DeviceContext1* context,unsigned kind){
 if(!ArmProbe::requested||!ArmGeometry06::Allowed()||!context||kind>1)return;
 const auto gen=StereoTwin::gViewGeneration;if(!gen)return;
 if(owner!=context||generation!=gen){owner=context;generation=gen;ready=false;pairs=0;ARM_DIAGNOSTIC(rejections=0;acquiredFrame=~0u);ArmGeometry06::inferredFit=false;samples[0].generation=samples[1].generation=0;ArmGeometryCore06::ResetReference();}
 if(ready||pairs>=64)return;
 const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);const auto* parent=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
 if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no||raw->second.data.size()!=3856||!parent||sIAStrides[1]!=64)return;
 auto& sample=samples[kind];sample.frame=G->frame_no;sample.floats=964;sample.generation=gen;sample.palette=palettes[kind];
 memcpy(palettes[kind],raw->second.data.data(),3856);memcpy(sample.parent.m,parent,48);
 if(samples[0].frame!=G->frame_no||samples[1].frame!=G->frame_no||samples[0].generation!=gen||samples[1].generation!=gen)return;
 float head[12],view[12],inverse[12];unsigned long long epoch;unsigned tracked;
 const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
 if(!VRPose::GetArmBodyFrameHeadRelative(head,&epoch,&tracked)
   ||!NativeVisualReplay::ComposeHeadCenteredMount(head,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],identity,view)
   ||!NativeVisualReplay::MountInverse(view,inverse))return;
 ++pairs;
 if(!ArmGeometryCore06::AcquireReference(samples[0],samples[1])){ARM_DIAGNOSTIC(++rejections);return;}
 const auto& rig=ArmGeometryCore06::Rig();float middle[3];
 for(unsigned axis=0;axis<3;++axis)middle[axis]=float((axis==0?rig.source[0].shoulder.x:axis==1?rig.source[0].shoulder.y:rig.source[0].shoulder.z)
   +(axis==0?rig.source[1].shoulder.x:axis==1?rig.source[1].shoulder.y:rig.source[1].shoulder.z))*.5f;
 ArmGeometry06::inferredCentre[0]=0;
 for(unsigned axis=1;axis<3;++axis)ArmGeometry06::inferredCentre[axis]=inverse[axis*4]*middle[0]+inverse[axis*4+1]*middle[1]+inverse[axis*4+2]*middle[2]+inverse[axis*4+3];
 ArmGeometry06::inferredFit=true;ready=true;ARM_DIAGNOSTIC(acquiredFrame=G->frame_no);
}
}
