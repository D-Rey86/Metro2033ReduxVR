#include "../ThirdParty/3Dmigoto/DirectX11/OpeningHandContact.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ArmoryHandContact.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HealingRightGrip.h"
#include "../ThirdParty/3Dmigoto/DirectX11/SharedBodyGrab.h"
#include "../ThirdParty/3Dmigoto/DirectX11/SharedHandContactBounds.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace SharedBodyGrab;
static void point(const float m[12],const float p[3],float q[3]){
    for(unsigned r=0;r<3;++r)q[r]=m[r*4]*p[0]+m[r*4+1]*p[1]+m[r*4+2]*p[2]+m[r*4+3];
}
static void pose(float yaw,float x,float y,float z,float out[12]){
    const float c=std::cos(yaw),s=std::sin(yaw);
    const float m[12]={c,0,s,x,0,1,0,y,-s,0,c,z};std::memcpy(out,m,sizeof(m));
}
int main(){
    RightPress input;
    auto update=[&](bool grip,bool valid=true,bool blocked=false,bool hit=true,unsigned device=2,unsigned recenter=1,std::uint64_t epoch=1,std::uint64_t identity=3){
        return input.Update(grip,valid,blocked,hit,device,recenter,epoch,identity);
    };
    assert(!update(true)); // Startup held.
    assert(!update(false));assert(update(true));assert(update(true,true,false,false)); // Retain outside volume.
    assert(!update(true,true,true));assert(!update(true)); // No re-acquire after blocking.
    assert(!update(false));assert(!update(true,true,false,false));assert(!update(true)); // Enter held.
    assert(!update(false));assert(update(true));assert(!update(true,false));assert(!update(true));
    assert(!update(false));assert(update(true));assert(!update(true,true,false,true,4));
    assert(!update(false,true,false,true,4));assert(update(true,true,false,true,4));
    assert(!update(true,true,false,true,4,2));assert(!update(false,true,false,true,4,2));
    assert(update(true,true,false,true,4,2));assert(!update(true,true,false,true,4,2,2));
    assert(!update(false,true,false,true,4,2,2));assert(update(true,true,false,true,4,2,2));
    assert(!update(true,true,false,true,4,2,2,7));
    OtherHandRelease release;
    assert(!release.Update(false,true));assert(release.Update(true,true));assert(release.Update(false,true));
    assert(!release.Update(false,false));assert(!release.Update(false,true));
    Contact contact;contact.valid=true;contact.frame=0xfffffffe;contact.recenter=2;contact.device=4;contact.epoch=8;
    assert(contact.Matches(0xffffffff,2,4,8));assert(!contact.Matches(0,2,4,8));
    assert(!contact.Matches(0xfffffffe,3,4,8));assert(!contact.Matches(0xfffffffe,2,5,8));
    assert(!contact.Matches(0xfffffffe,2,4,9));contact.valid=false;assert(!contact.Matches(0xfffffffe,2,4,8));
    SubmittedHand submittedHand;float native[12],palm[3]={.14f,-.07f,.32f},stored[12],centre[3];
    pose(.4f,.1f,.2f,.3f,native);point(native,palm,centre);
    assert(submittedHand.Store(native,palm,9));assert(submittedHand.Get(9,stored));
    for(unsigned r=0;r<3;++r){
        assert(stored[r*4+3]==centre[r]);
        for(unsigned c=0;c<3;++c)assert(stored[r*4+c]==native[r*4+c]);
    }
    assert(!submittedHand.Get(10,stored));palm[0]=std::numeric_limits<float>::quiet_NaN();
    assert(!submittedHand.Store(native,palm,10));assert(!submittedHand.Get(10,stored));
    // A worn item's socket and the same mesh vertex must project to
    // identical positions in either eye, including at the slider limits.
    for(float units : {.5f,.8f,1.f,1.25f,2.f}){
        float head[12],pack[12],socket[12],item[12],parent[12],child[12];
        pose(.37f,.03f,1.6f,-.05f,head);
        pose(-.82f,-.09f,1.65f,-.58f,pack);
        pose(.44f,.199f,-.14f,-.152f,socket);
        NativeVisualReplay::MountMultiply(pack,socket,item);
        assert(NativeVisualReplay::TrackingModelToHead(head,pack,units,parent));
        assert(NativeVisualReplay::TrackingModelToHead(head,item,units,child));
        float composed[12],inverse[12],relative[12];
        NativeVisualReplay::MountMultiply(parent,socket,composed);
        assert(NativeVisualReplay::MountInverse(parent,inverse));
        NativeVisualReplay::MountMultiply(inverse,child,relative);
        for(unsigned i=0;i<12;++i){
            assert(std::abs(composed[i]-child[i])<1.e-6f);
            assert(std::abs(relative[i]-socket[i])<1.e-6f);
        }
        for(float eyeX : {-.0315f,.0315f}){
            float correction[12],submitted[12],local[3];
            pose(.17f,.04f,-.03f,.06f,correction);
            const float eye[]={eyeX*units,0.f,0.f},vertex[]={.003f,-.03f,.01f};
            assert(NativeVisualReplay::ComposeHeadCenteredMount(parent,correction,eye,socket,submitted));
            assert(ControllerPoint(item,head,correction,eye,units,submitted,vertex,local));
            for(unsigned i=0;i<3;++i)assert(std::abs(local[i]-vertex[i])<1.e-6f);
        }
    }
    // Independent forward shader/camera point chain, then rigid-controller
    // transpose inverse. Vary head/controller/native orientation, eye and scale.
    for(unsigned n=0;n<512;++n){
        float head[12],controller[12],correction[12],parent[12];
        pose(.013f*n,.12f,-.03f,.08f,head);pose(-.017f*n,-.14f,.07f,-.41f,controller);
        pose(.019f*n,.01f,-.02f,.03f,correction);pose(.023f*n,.11f,-.17f,.45f,parent);
        const float eye[3]={.032f,.001f,-.002f},model[3]={.14f,-.07f,.32f};
        const float scale=n%3==0?.75f:n%3==1?1.f:2.f;
        float submitted[3],camera[3],tracking[3],expected[3],actual[3];
        point(parent,model,submitted);point(correction,submitted,camera);
        for(unsigned r=0;r<3;++r)camera[r]=(camera[r]+eye[r])*(r==2?-1.f:1.f)/scale;
        point(head,camera,tracking);
        for(unsigned r=0;r<3;++r)expected[r]=controller[r]*(tracking[0]-controller[3])
            +controller[4+r]*(tracking[1]-controller[7])+controller[8+r]*(tracking[2]-controller[11]);
        assert(ControllerPoint(controller,head,correction,eye,scale,parent,model,actual));
        for(unsigned r=0;r<3;++r)assert(std::abs(actual[r]-expected[r])<2e-6f);
        if(n==0){
            assert(!ControllerPoint(controller,head,correction,eye,0,parent,model,actual));
            parent[0]=std::numeric_limits<float>::quiet_NaN();
            assert(!ControllerPoint(controller,head,correction,eye,scale,parent,model,actual));
        }
    }
    // The late mesh's little finger uses row 114, not the normal row 96.
    // Bounds must follow that exact layout and reject a malformed used row.
    float palette[964]={},normalBounds[6],lateBounds[6];
    for(unsigned row=0;row+4<=241;row+=3){
        palette[(row+1)*4]=1;palette[(row+2)*4+1]=1;palette[(row+3)*4+2]=1;
    }
    float openingBounds[6];
    assert(SharedHandContact::OpeningBounds(palette,964,openingBounds));
    assert(openingBounds[0]>.77f&&openingBounds[3]>.99f);
    assert(!SharedHandContact::OpeningBounds(palette,448,openingBounds));
    float armoryBounds[6],armoryGrip[12];
    assert(SharedHandContact::ArmoryBounds(palette,964,armoryBounds));
    assert(HealingVisual::RightModelGripAtPalm(palette,964,111,armoryGrip));
    assert(armoryBounds[0]>.77f&&armoryBounds[3]>.99f);
    const float originalArmory=armoryBounds[3];
    palette[(66+1)*4+3]=.5f;
    assert(SharedHandContact::ArmoryBounds(palette,964,armoryBounds)&&armoryBounds[3]>originalArmory+.2f);
    float stableGrip[12];assert(HealingVisual::RightModelGripAtPalm(palette,964,111,stableGrip));
    for(unsigned i=0;i<12;++i)assert(stableGrip[i]==armoryGrip[i]);
    palette[(66+1)*4+3]=0;
    assert(!SharedHandContact::ArmoryBounds(nullptr,964,armoryBounds));
    assert(!SharedHandContact::ArmoryBounds(palette,448,armoryBounds));
    assert(SharedHandContact::Bounds(palette,964,false,normalBounds));
    assert(SharedHandContact::Bounds(palette,964,true,lateBounds));
    assert(normalBounds[0]>.77f&&normalBounds[3]>.99f);
    assert(lateBounds[0]>.77f&&lateBounds[3]>.99f);
    const float oldNormal=normalBounds[3],oldLate=lateBounds[3];
    palette[(114+1)*4+3]=.4f;
    assert(SharedHandContact::Bounds(palette,964,false,normalBounds)&&normalBounds[3]==oldNormal);
    assert(SharedHandContact::Bounds(palette,964,true,lateBounds)&&lateBounds[3]>oldLate+.2f);
    palette[(114+1)*4]=std::numeric_limits<float>::quiet_NaN();
    assert(!SharedHandContact::Bounds(palette,964,true,lateBounds));
    assert(!SharedHandContact::Bounds(palette,16,false,normalBounds));
    assert(!SharedHandContact::Bounds(nullptr,964,false,normalBounds));
    Volume volume;float modelFromBox[12],controllerModel[12];
    const float bounds[6]={-.02f,-.04f,-.03f,.06f,.08f,.05f};
    const float boxCentre[3]={.02f,.02f,.01f};float expectedCentre[3];
    pose(.8f,.1f,-.2f,.3f,controllerModel);point(controllerModel,boxCentre,expectedCentre);
    assert(volume.Store(controllerModel,bounds));
    for(unsigned r=0;r<3;++r){assert(std::abs(volume.controllerFromBox[r*4+3]-expectedCentre[r])<1e-6f);assert(std::abs(volume.half[r]-(bounds[r+3]-bounds[r])*.5f)<1e-6f);}
    std::memcpy(modelFromBox,controllerModel,sizeof(modelFromBox));modelFromBox[0]=std::numeric_limits<float>::quiet_NaN();
    assert(!volume.Store(modelFromBox,bounds)&&!volume.valid);
    puts("PASS: shared body ownership, measured normal/late hand volumes and 512 forward camera contracts");
}
