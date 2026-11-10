#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include <cstdio>
#include <cstdlib>
using namespace ReloadMagazineDrop;
static unsigned checks=0;
static void Check(bool value){++checks;if(!value){std::fprintf(stderr,"Drop value check %u failed\n",checks);std::exit(1);}}
int main(){
    for(bool reflected:{false,true})for(unsigned kind:{0u,1u,2u,3u})for(float scale:{.25f,.5f,1.f,2.f,4.f})for(unsigned turn=0;turn<32;++turn){
        const bool strip=kind==1,shell=kind>=2,bullet=kind==3;
        const float angle=float(turn)*.17f;HandFingerPose::Quaternion rotation={.3f*std::sin(angle*.5f),.6f*std::sin(angle*.5f),.741619849f*std::sin(angle*.5f),std::cos(angle*.5f)};
        const float xyz[]={224.4f,-3.f,-9.2f};auto source=HandFingerPose::Transform(rotation,xyz);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)source.m[r*4+c]*=scale;
        if(reflected)NativeVisualReplay::ReflectLocalX(source.m);
        Body body;Check(body.Begin(source.m,{1,-2,3},{4,5,-6},100,strip,shell,bullet)&&body.strip==strip&&body.shell==shell&&body.bullet==bullet);float restored[12];body.Magazine(restored);
        Check(body.reflected==reflected&&HandFingerPose::Rigid(body.pose));
        for(unsigned i=0;i<12;++i)Check(std::abs(restored[i]-source.m[i])<.00003f);
        Check(body.velocity.x==1&&body.velocity.y==-2&&body.angular.z==-6&&!body.sleeping);
        Check(!body.Expired(5099)&&body.Expired(5100)&&body.Expired(99));
        for(unsigned i=0;i<2;++i){Box box;Affine pose;body.Shape(i,box,pose);Check(box.half.x>0&&box.half.y>0&&box.half.z>0&&HandFingerPose::Rigid(pose));}
        body.Magazine(restored,true);Check(!NativeVisualReplay::ReversesWinding(restored));
        const auto before=body.pose;body.sleeping=true;body.Magazine(restored);Check(!std::memcmp(before.m,body.pose.m,48));
    }
    Body body;float bad[]={1,0,0,0,0,1,0,0,0,0,1,0};bad[0]=0;Check(!body.Begin(bad,{}, {},0));bad[0]=1;bad[4]=.1f;Check(!body.Begin(bad,{}, {},0));
    std::printf("PASS: %u drop value checks; scaled/rotated native-chart round trip, release motion, measured boxes and five-second lifetime. SDK dynamics are qualified separately.\n",checks);
}
