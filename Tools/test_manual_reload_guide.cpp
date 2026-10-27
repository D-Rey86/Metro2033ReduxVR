#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadGuide.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadGuide;
int main(){
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    const float centre[3]={0,-.11f,.035f},air[3]={0,-.16f,-.015f},outside[3]={.09f,-.11f,.035f};
    assert(MagazineDistanceSquared(centre)==0);assert(MagazineDistanceSquared(air)>.02f*.02f);
    assert(MagazineDistanceSquared(outside)>.07f*.07f);
    float reference[12];std::memcpy(reference,identity,48);reference[7]=centre[1];reference[11]=centre[2];
    assert(Touches(identity,reference,.025f));RockGrab grab;assert(grab.Capture(reference,identity));
    auto initial=grab.Project(identity,reference);assert(initial.valid&&initial.angle<.000001f&&initial.positionError<.000001f);
    // Every sampled perfect grasp must remain exact at slow and fast steps;
    // the front lip stays fixed for the entire arc, including a moved receiver.
    const float receiver[12]={0,0,1,.4f,0,1,0,-.2f,-1,0,0,.8f};
    float localReference[12];std::memcpy(localReference,reference,48);
    float chartReference[12];MountMultiply(receiver,reference,chartReference);assert(grab.Capture(chartReference,receiver));
    float invAttachment[12];assert(MountInverse(grab.Attachment(),invAttachment));
    for(unsigned i=0;i<=60;++i){const float angle=ClearAngle*float(i)/60;float magazine[12],hand[12],local[12],inverse[12];
        assert(RockPose(receiver,angle,magazine));MountMultiply(magazine,invAttachment,hand);
        const auto p=grab.Project(receiver,hand);assert(p.valid&&std::abs(p.angle-angle)<.000001f);
        assert(p.positionError<.000001f&&ManualReloadVisual::Near(p.magazine,magazine));
        assert(MountInverse(receiver,inverse));MountMultiply(inverse,p.magazine,local);
        for(unsigned r=0;r<3;++r){const float point=local[r*4+1]*PivotY+local[r*4+2]*PivotZ+local[r*4+3];
            assert(std::abs(point-(r==1?PivotY:r==2?PivotZ:0.f))<.000001f);}
    }
    // Side pulls cannot count as a completed mechanical guide: adapters see
    // the actual residual and must release rather than teleport a distant hand.
    chartReference[3]+=.15f;const auto side=grab.Project(receiver,chartReference);assert(side.valid&&side.positionError>.1f);
    float singular[12]={};assert(!grab.Capture(singular,identity));assert(!grab.Project(identity,reference).valid);
    Cycle cycle;assert(!cycle.Update(0,true,true));assert(!cycle.Update(BoltTravel,true,false));assert(!cycle.Pulled());
    assert(!cycle.Update(BoltTravel,true,true));assert(cycle.Pulled());assert(!cycle.Update(.02f,true,true));
    assert(cycle.Update(0,true,true));assert(!cycle.Update(0,true,true));
    assert(!cycle.Update(BoltTravel,true,true));assert(!cycle.Update(.01f,false,true));assert(!cycle.Pulled());
    std::puts("PASS: native silhouette, preserved grasp, front-lip guide, frame-independent pull/return and collision completion guard");
}
