#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualMount.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <initializer_list>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"mount check %u failed\n",checks);std::exit(1);}}
static void close(const float* a,const float* b,unsigned count){for(unsigned i=0;i<count;++i)check(std::abs(a[i]-b[i])<3e-6f);}
int main(){
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    const float anchor[12]={0,0,-1,.2f,-1,0,0,.1f,0,1,0,-.3f};
    const float mount[12]={0,-1,0,.05f,1,0,0,-.66f,0,0,1,.18f};
    const float common[12]={0,0,1,.7f,0,1,0,-.2f,-1,0,0,.3f};
    const float offsets[2][3]={{-.027f,.001f,-.004f},{.036f,-.002f,.005f}};
    float corrections[2][12],desired[12],parent[12];
    MountMultiply(mount,anchor,desired);
    for(unsigned e=0;e<2;++e){
        std::memcpy(corrections[e],common,sizeof(common));
        for(unsigned r=0;r<3;++r)corrections[e][r*4+3]-=offsets[e][r];
    }
    check(ComposeHeadCenteredMount(mount,corrections[0],offsets[0],anchor,parent));
    for(unsigned e=0;e<2;++e){
        float actual[12],expected[12];MountMultiply(corrections[e],parent,actual);
        std::memcpy(expected,desired,sizeof(expected));
        for(unsigned r=0;r<3;++r)expected[r*4+3]-=offsets[e][r];
        close(actual,expected,12);
    }
    // Alias-safe composition and inverse; non-unit canonical poses are inverted
    // exactly, not with a rigid-only transpose approximation.
    float affine[12]={2,.1f,0,.4f,0,3,.2f,-.6f,.1f,0,4,.8f};
    float original[12],product[12];std::memcpy(original,affine,sizeof(affine));
    check(MountInverse(affine,affine));MountMultiply(original,affine,product);close(product,identity,12);
    std::memcpy(product,mount,sizeof(product));
    check(ComposeHeadCenteredMount(product,corrections[0],offsets[0],anchor,product));close(product,parent,12);
    // Failure is transactional: retain the caller's previous output.
    float invalid[12]={},previous[12];std::memcpy(previous,parent,sizeof(parent));
    check(!ComposeHeadCenteredMount(mount,invalid,offsets[0],anchor,parent));
    check(std::memcmp(parent,previous,sizeof(parent))==0);
    for(unsigned i=0;i<12;++i){
        std::memcpy(invalid,identity,sizeof(invalid));invalid[i]=std::numeric_limits<float>::quiet_NaN();
        check(!ComposeHeadCenteredMount(invalid,corrections[0],offsets[0],anchor,parent));
        check(!ComposeHeadCenteredMount(mount,invalid,offsets[0],anchor,parent));
        check(!ComposeHeadCenteredMount(mount,corrections[0],offsets[0],invalid,parent));
        check(std::memcmp(parent,previous,sizeof(parent))==0);
    }
    check(!ComposeHeadCenteredMount(nullptr,corrections[0],offsets[0],anchor,parent));
    check(!ComposeHeadCenteredMount(mount,nullptr,offsets[0],anchor,parent));
    check(!ComposeHeadCenteredMount(mount,corrections[0],nullptr,anchor,parent));
    check(!ComposeHeadCenteredMount(mount,corrections[0],offsets[0],nullptr,parent));
    check(!ComposeHeadCenteredMount(mount,corrections[0],offsets[0],anchor,nullptr));
    ControllerAttachment held;
    check(!held.Pose(identity,1,parent));
    // Actual fixed-loop anchor convention, with an asymmetric acquisition pose.
    // Grabbing does not teleport or rotate the object, even when the controller
    // is not at the anchor. Subsequent movement carries the entire assembly.
    const float controller0[12]={0,0,1,.12f,0,1,0,1.2f,-1,0,0,-.22f};
    const float item0[12]={0,0,-1,.05f,-1,0,0,1.f,0,1,0,.18f};
    check(held.Begin(controller0,item0,7));
    check(held.Pose(controller0,7,parent));close(parent,item0,12);
    for(unsigned n=0;n<40;++n){
        const float angle=float(n)*.1f;
        const float delta[12]={std::cos(angle),0,std::sin(angle),float(n)*.01f,
            0,1,0,float(n)*.02f,-std::sin(angle),0,std::cos(angle),-.2f};
        float movedController[12],expectedItem[12];
        MountMultiply(delta,controller0,movedController);MountMultiply(delta,item0,expectedItem);
        check(held.Pose(movedController,7,parent));close(parent,expectedItem,12);
        // Changing the head affects view coordinates, not the held tracking pose.
        // Both eyes still get their distinct offsets through the existing mount.
        check(ComposeHeadCenteredMount(parent,corrections[0],offsets[0],identity,product));
        for(unsigned e=0;e<2;++e){float viewed[12],expected[12];
            MountMultiply(corrections[e],product,viewed);std::memcpy(expected,parent,sizeof(expected));
            for(unsigned r=0;r<3;++r)expected[r*4+3]-=offsets[e][r];
            close(viewed,expected,12);
        }
    }
    std::memcpy(previous,parent,sizeof(parent));
    check(!held.Pose(controller0,8,parent));check(!std::memcmp(previous,parent,sizeof(parent)));
    check(!held.Pose(nullptr,7,parent));check(!held.Pose(controller0,7,nullptr));
    float singular[12]={};check(!held.Begin(singular,item0,8));check(!held.Pose(controller0,7,parent));
    check(!held.Begin(controller0,item0,0));
    check(held.Begin(controller0,item0,9));held.Reset();check(!held.Pose(controller0,9,parent));
    // Tracking -> game head space: explicit dot-product reference for changing
    // HMD pose. Only translation scales; game Z is reflected exactly once.
    for(unsigned n=0;n<40;++n){
        const float a=float(n)*.07f, co=std::cos(a),si=std::sin(a);
        const float head[12]={co,0,si,.2f,0,1,0,1.6f,-si,0,co,-.3f};
        for(float scale : {1.f,2.f}){
            check(TrackingItemToHead(head,item0,scale,parent));
            float expected[12];
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c){
                expected[r*4+c]=0;
                for(unsigned k=0;k<3;++k)expected[r*4+c]+=head[k*4+r]
                    *(item0[k*4+c]-(c==3?head[k*4+3]:0.f));
                expected[r*4+c]*=(r==2?-1.f:1.f)*(c==3?scale:1.f);
            }
            close(parent,expected,12);
        }
    }
    std::memcpy(previous,parent,sizeof(parent));
    check(!TrackingItemToHead(singular,item0,1,parent));
    check(!TrackingItemToHead(controller0,item0,0,parent));
    check(!TrackingItemToHead(controller0,item0,-1,parent));
    check(!TrackingItemToHead(controller0,nullptr,1,parent));
    check(!TrackingItemToHead(controller0,item0,1,nullptr));
    check(!std::memcmp(previous,parent,sizeof(parent)));
    // The rendered hand includes placement/camera offsets absent from the raw
    // controller. Freeze item-in-hand, not item-in-controller. Every part must
    // receive the same per-frame result even if later draws supply other input.
    RenderedHandAttachment handHeld;
    float hand0[12];std::memcpy(hand0,controller0,sizeof(hand0));hand0[3]+=.0315f;
    float expectedLocal[12],inverseHand[12];check(MountInverse(hand0,inverseHand));
    MountMultiply(inverseHand,item0,expectedLocal);
    std::memcpy(parent,item0,sizeof(parent));
    check(!handHeld.Apply(1,7,false,hand0,parent));close(parent,item0,12);
    check(handHeld.Apply(1,7,true,hand0,parent));close(parent,item0,12);
    for(unsigned n=0;n<40;++n){
        const float angle=float(n)*.12f;
        const float delta[12]={std::cos(angle),-std::sin(angle),0,.01f*n,
            std::sin(angle),std::cos(angle),0,-.02f*n,0,0,1,.03f*n};
        float renderedHand[12],local[12],expected[12];MountMultiply(delta,controller0,renderedHand);
        // A head-space offset does NOT rotate with the physical controller.
        renderedHand[3]+=.0315f;
        MountMultiply(renderedHand,expectedLocal,expected);
        std::memcpy(parent,item0,sizeof(parent));
        check(handHeld.Apply(n+2,7,true,renderedHand,parent));close(parent,expected,12);
        check(MountInverse(renderedHand,inverseHand));MountMultiply(inverseHand,parent,local);
        close(local,expectedLocal,12);
        std::memcpy(parent,identity,sizeof(parent));
        check(handHeld.Apply(n+2,7,false,nullptr,parent));close(parent,expected,12);
    }
    std::memcpy(previous,parent,sizeof(previous));
    check(!handHeld.Apply(50,7,false,hand0,parent));close(parent,previous,12);
    handHeld.Reset();std::memcpy(parent,item0,sizeof(parent));
    check(handHeld.Apply(51,8,true,hand0,parent));close(parent,item0,12);
    std::printf("%u shared stereo mount/controller attachment checks passed (CPU only)\n",checks);
}
