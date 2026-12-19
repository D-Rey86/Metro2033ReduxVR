#pragma once
#include "PhysicalThrowableSpace.h"
#include <cstdint>

namespace PhysicalThrowables {
// A once-per-hand/render-frame coordinate snapshot. The native model frame is
// the actual submitted instance, before any item-specific grip is composed.
// trackingFromModel has the established reflection and native-units -> metres
// scale; it is intentionally NOT a rigid native physics orientation.
struct HandFrame {
    float submittedFromModel[12]={},worldFromModel[12]={},trackingFromModel[12]={};
    unsigned frame=~0u,recenter=0,device=~0u;
    std::uint64_t epoch=0,generation=0;
    bool valid=false;
    float modelFromReference[12]={};
    bool referenceValid=false;
    float worldFromHeadRotation[9]={}; // Same completed eye publication; no new inverse/query.
    float requestedPalm[3]={};
    float worldHeadOrigin[3]={};
    float trackingFromHeadPose[12]={};
    float trackingFromControllerPose[12]={};
    float modelScale=1.f;
    bool Matches(unsigned current,unsigned origin,unsigned controller,std::uint64_t bodyEpoch,
        std::uint64_t renderGeneration)const{
        return valid&&current-frame<=1&&origin==recenter&&controller==device
            &&bodyEpoch==epoch&&renderGeneration==generation;
    }
    bool Store(const float submitted[12],const float firstEyeView[12],const float correction[12],
        const float head[12],const float firstEyeOffset[3],float gameUnitsPerMetre,
        unsigned renderFrame,unsigned origin,unsigned controller,std::uint64_t bodyEpoch,
        std::uint64_t renderGeneration,const float* reference=nullptr,const float* trackingEyeParent=nullptr,float renderScale=1.f){
        valid=false;referenceValid=false;
        using namespace NativeVisualReplay;
        if(!bodyEpoch||!renderGeneration||controller==~0u||!RigidAffine(head)
            ||!MountFinite(firstEyeOffset,3)||!std::isfinite(gameUnitsPerMetre)||gameUnitsPerMetre<=0)return false;
        float native[16],world[12],eyeFromModel[12],tracking[12],worldFromEye[12];
        // This frame also carries render geometry. Native release poses below
        // still require a proper rotation before crossing into engine physics.
        // Validate against the configured rig size, never a length inferred
        // from potentially malformed geometry. The origin is already placed.
        if(!std::isfinite(renderScale)||renderScale<=0||!submitted)return false;
        float unscaled[12];
        if(renderScale!=1.f){
            std::memcpy(unscaled,submitted,sizeof(unscaled));
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)unscaled[r*4+c]/=renderScale;
        }
        if(!SubmittedItemToWorld(firstEyeView,correction,renderScale==1.f?submitted:unscaled,native,worldFromEye,true))return false;
        modelScale=renderScale;
        if(modelScale!=1.f)
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)native[c*4+r]*=modelScale;
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)world[r*4+c]=native[c*4+r];
        // Contact can move a visible hand without physical controller motion.
        // Qualifying a melee stroke/throw must retain the unblocked tracking
        // sample; world/render placement still uses the constrained parent.
        if(trackingEyeParent){if(!MountFinite(trackingEyeParent,12))return false;
            std::memcpy(eyeFromModel,trackingEyeParent,sizeof(eyeFromModel));}
        else MountMultiply(correction,submitted,eyeFromModel);
        // Undo the exact rendering chart, INCLUDING the first eye offset once.
        // Divide all model basis columns too: a native model-space offset is in
        // game units, whereas the tracking point is required in physical metres.
        for(unsigned r=0;r<3;++r){
            eyeFromModel[r*4+3]+=firstEyeOffset[r];
            for(unsigned c=0;c<4;++c)eyeFromModel[r*4+c]*=(r==2?-1.f:1.f)/gameUnitsPerMetre;
        }
        MountMultiply(head,eyeFromModel,tracking);
        if(!MountFinite(tracking,12))return false;
        std::memcpy(submittedFromModel,submitted,sizeof(submittedFromModel));
        std::memcpy(worldFromModel,world,sizeof(worldFromModel));
        std::memcpy(trackingFromModel,tracking,sizeof(trackingFromModel));
        for(unsigned r=0;r<3;++r){
            worldHeadOrigin[r]=worldFromEye[r*4+3];
            for(unsigned c=0;c<3;++c){
                worldFromHeadRotation[r*3+c]=worldFromEye[r*4+c];
                // The same eye offset was added above to recover head space.
                worldHeadOrigin[r]-=worldFromEye[r*4+c]*firstEyeOffset[c];
            }
        }
        frame=renderFrame;recenter=origin;device=controller;epoch=bodyEpoch;generation=renderGeneration;
        if(reference&&RigidAffine(reference)){
            std::memcpy(modelFromReference,reference,sizeof(modelFromReference));referenceValid=true;
            float requested[12];
            if(trackingEyeParent) MountMultiply(worldFromEye,trackingEyeParent,requested);
            else std::memcpy(requested,world,sizeof(requested));
            for(unsigned r=0;r<3;++r)
                requestedPalm[r]=requested[r*4]*reference[3]+requested[r*4+1]*reference[7]
                    +requested[r*4+2]*reference[11]+requested[r*4+3];
        }
        return valid=true;
    }
    // modelFromItem is a measured native-model grip and item frame, with no
    // material row. Both render and physics receive this same child transform.
    bool Item(const float modelFromItem[12],float submittedItem[12],float nativePose[16],float physicalOrigin[3],
        float trackingFromItem[12]=nullptr)const{
        using namespace NativeVisualReplay;
        if(!valid||!submittedItem||!nativePose||!physicalOrigin||!MountFinite(modelFromItem,12))return false;
        float render[12],world[12],tracking[12],native[16]={};native[15]=1;
        MountMultiply(submittedFromModel,modelFromItem,render);
        MountMultiply(worldFromModel,modelFromItem,world);
        MountMultiply(trackingFromModel,modelFromItem,tracking);
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=world[r*4+c];
        // Compose the scaled grip first. Native bodies and their local
        // offsets retain game units, so remove only the rig basis scale.
        if(modelScale!=1.f){
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){
                native[c*4+r]/=modelScale;
                if(trackingFromItem)tracking[r*4+c]/=modelScale;
            }
        }
        // Keep the item's origin and forward axis on release. Remove the
        // reflection from the lateral axis before sending the native pose.
        const bool reflected=ReversesWinding(world);
        if(reflected)for(unsigned r=0;r<3;++r)native[4+r]=-native[4+r];
        if(!RigidNativePose(native)||!MountFinite(render,12)||!MountFinite(tracking,12))return false;
        std::memcpy(submittedItem,render,sizeof(render));std::memcpy(nativePose,native,sizeof(native));
        for(unsigned r=0;r<3;++r)physicalOrigin[r]=tracking[r*4+3];
        if(trackingFromItem){
            if(reflected)for(unsigned r=0;r<3;++r)tracking[r*4+1]=-tracking[r*4+1];
            std::memcpy(trackingFromItem,tracking,sizeof(tracking));
        }
        return true;
    }
    // Reuse the existing measured syringe/palm reference from this SAME hand
    // publication. Right-hand native skinning may move that reference even when
    // the submitted model parent stays unchanged.
    bool ItemFromReference(const float referenceFromItem[12],float submittedItem[12],
        float nativePose[16],float physicalOrigin[3],float trackingFromItem[12]=nullptr)const{
        if(!valid||!referenceValid||!RigidAffine(referenceFromItem))return false;
        float modelFromItem[12];
        NativeVisualReplay::MountMultiply(modelFromReference,referenceFromItem,modelFromItem);
        return Item(modelFromItem,submittedItem,nativePose,physicalOrigin,trackingFromItem);
    }
};
// Identity of the render/physical frame used to freeze a release. A newer hand
// sample may validate that identity, but must never replace the release pose.
struct ReleaseFrame {
    unsigned frame=~0u,recenter=0,device=~0u,hand=2;
    std::uint64_t epoch=0,generation=0;
    bool Matches(const HandFrame& current,unsigned renderFrame)const{
        return hand<2&&epoch&&generation&&renderFrame-frame<=1
            &&current.Matches(renderFrame,recenter,device,epoch,generation);
    }
};
}
