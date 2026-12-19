#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskVisualMount.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentBodyFrame.h"
#include <cstdio>
#include <cstdlib>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
static float determinant(const float* m){return m[0]*(m[5]*m[10]-m[6]*m[9])
    -m[1]*(m[4]*m[10]-m[6]*m[8])+m[2]*(m[4]*m[9]-m[5]*m[8]);}
static void same(const float* a,const float* b){for(unsigned i=0;i<12;++i)check(std::abs(a[i]-b[i])<.0001f);}
int main(){
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    const float centre[12]={-1,0,0,-.00018310546875f,0,1,0,-.00787353515625f,0,0,-1,.02783203125f};
    const float eye[3]={.03f,0,0};
    for(int i=0;i<24;++i){
        const float yaw=i*.2617993878f,c=std::cos(yaw),s=std::sin(yaw);
        float controller[12]={c,0,-s,.4f,0,1,0,1.1f,s,0,c,-.6f};
        EquipmentBody::Frame body;body.valid=true;body.epoch=7;
        body.rightX=c;body.rightZ=s;body.origin={.4f,1.1f,-.6f};
        float waist[12],removed[12],headWaist[12],headRemoved[12],nativeWaist[12],nativeRemoved[12];
        check(body.ItemTransform({0,0,0},waist));
        // Deliberately hold either wrist sideways relative to the headset.
        const float head[12]={c,0,-s,0,0,1,0,1.6f,s,0,c,0};
        const float side=i%2?1.f:-1.f;
        const float wrist[12]={0,-side,0,0,side,0,0,0,0,0,1,0};
        MountMultiply(head,wrist,controller);
        controller[3]=.4f;controller[7]=1.1f;controller[11]=-.6f;
        ControllerAttachment attachment;check(BeginRemovedGasMask(attachment,controller,head,7));
        check(attachment.Pose(controller,7,removed));same(waist,removed);
        check(determinant(removed)<-.999f);
        check(TrackingItemToHead(identity,waist,1,headWaist));
        check(TrackingItemToHead(identity,removed,1,headRemoved));
        check(ComposeHeadCenteredMount(headWaist,identity,eye,centre,nativeWaist));
        check(ComposeHeadCenteredMount(headRemoved,identity,eye,centre,nativeRemoved));
        same(nativeWaist,nativeRemoved);check(determinant(nativeRemoved)>.999f);
        // Reproduce the old bug: its native winding is the opposite of waist.
        float oldHead[12];check(TrackingItemToHead(identity,controller,1,oldHead));
        check(determinant(oldHead)<-.999f);
        // Move/roll the hand after removal. The item's origin follows exactly,
        // while its basis stays reflected once (no accumulation or double flip).
        const float moved[12]={0,-1,0,-.2f,1,0,0,.8f,0,0,1,-.3f};
        check(attachment.Pose(moved,7,removed));
        float inverse[12],delta[12],expected[12];
        check(MountInverse(controller,inverse));
        MountMultiply(moved,inverse,delta);MountMultiply(delta,waist,expected);
        same(removed,expected);
        check(determinant(removed)<-.999f);
        for(unsigned r=0;r<3;++r)check(std::abs(removed[r*4+3]-moved[r*4+3])<.0001f);
        check(!attachment.Pose(moved,8,removed));
    }
    std::printf("PASS %u removal basis, native winding, movement and epoch checks\n",checks);
}
