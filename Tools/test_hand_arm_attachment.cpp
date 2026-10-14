#include "../ThirdParty/3Dmigoto/DirectX11/HandArmAttachment.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
using HandFingerPose::Affine;
static unsigned checks=0;
static void Check(bool condition){++checks;if(!condition){std::printf("FAIL %u\n",checks);std::exit(1);}}
static Affine Pose(unsigned axis,double angle,float x,float y,float z){
    auto a=HandFingerPose::Identity();const unsigned j=(axis+1)%3,k=(axis+2)%3;
    a.m[j*4+j]=a.m[k*4+k]=float(std::cos(angle));
    a.m[j*4+k]=-float(std::sin(angle));a.m[k*4+j]=float(std::sin(angle));
    a.m[3]=x;a.m[7]=y;a.m[11]=z;return a;
}
static void Near(const Affine& a,const Affine& b){for(unsigned i=0;i<12;++i)Check(std::fabs(a.m[i]-b.m[i])<.000004f);}
int main(){
    // A fixed attachment in cuff coordinates must cancel arbitrary original
    // hand motion. Compare with direct solved-cuff composition as the oracle.
    for(unsigned originalAxis=0;originalAxis<3;++originalAxis)
    for(unsigned solvedAxis=0;solvedAxis<3;++solvedAxis)
    for(double hand:{-2.4,-.6,0.,.6,2.4})
    for(double arm:{-1.3,0.,1.3}){
        const auto original=Pose(originalAxis,hand,.2f,-.4f,.1f);
        const auto solved=Pose(solvedAxis,arm,-.3f,.15f,-.2f);
        const auto local=Pose(1,.31f,.1f,-.02f,.005f);
        const auto watch=HandFingerPose::Multiply(original,local);
        const auto originalCopy=original,solvedCopy=solved,watchCopy=watch;
        Affine correction,mounted;
        Check(HandArmAttachment::Correction(original,solved,correction));
        Check(HandArmAttachment::Mount(correction,watch,0,mounted));
        Near(mounted,HandFingerPose::Multiply(solved,local));
        Check(HandArmAttachment::Mount(correction,watch,.03f,mounted));
        auto lifted=local;
        for(unsigned r=0;r<3;++r)lifted.m[r*4+3]+=.03f*local.m[r*4+1];
        Near(mounted,HandFingerPose::Multiply(solved,lifted));
        Check(!std::memcmp(&original,&originalCopy,sizeof(original)));
        Check(!std::memcmp(&solved,&solvedCopy,sizeof(solved)));
        Check(!std::memcmp(&watch,&watchCopy,sizeof(watch)));
        // A common translated/rotated world chart must affect the assembly
        // once. It must not inject an independent camera or controller pivot.
        const auto world=Pose(2,-.9f,.7f,-.3f,.4f);
        Affine wc,wm;
        Check(HandArmAttachment::Correction(HandFingerPose::Multiply(world,original),HandFingerPose::Multiply(world,solved),wc));
        Check(HandArmAttachment::Mount(wc,HandFingerPose::Multiply(world,watch),.03f,wm));
        Near(wm,HandFingerPose::Multiply(world,mounted));
    }
    const auto identity=HandFingerPose::Identity();Affine sentinel;
    for(float& x:sentinel.m)x=123.f;
    auto unchanged=[&](const Affine& a){Check(!std::memcmp(&a,&sentinel,sizeof(a)));};
    for(unsigned mode=0;mode<3;++mode){
        auto bad=identity;
        if(mode==0)bad.m[0]=2;else if(mode==1)bad.m[0]=-1;else bad.m[3]=std::numeric_limits<float>::quiet_NaN();
        auto out=sentinel;Check(!HandArmAttachment::Correction(bad,identity,out));unchanged(out);
        Check(!HandArmAttachment::Correction(identity,bad,out));unchanged(out);
    }
    for(float amount:{-.01f,.11f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}){
        auto out=sentinel;Check(!HandArmAttachment::Mount(identity,identity,amount,out));unchanged(out);
    }
    auto rounded=identity;rounded.m[0]=.9999f;Affine out;
    Check(HandArmAttachment::Mount(identity,rounded,0,out));Check(!std::memcmp(&rounded,&out,sizeof(out)));
    auto bad=identity;bad.m[7]=std::numeric_limits<float>::infinity();out=sentinel;
    Check(!HandArmAttachment::Mount(identity,bad,0,out));unchanged(out);
    std::printf("PASS %u attachment checks\n",checks);return 0;
}
