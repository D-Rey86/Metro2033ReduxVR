#include "../ThirdParty/3Dmigoto/DirectX11/HandArmBodyFrame.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){printf("FAIL %u\n",checks);exit(1);}}
int main(){
    for(double yaw:{-2.4,-.7,0.,.7,2.4})
    for(double pitch:{-.9,0.,.9})
    for(double roll:{-.8,0.,.8})
    for(double bodyYaw:{-1.1,0.,1.1})
    for(float scale:{.65f,1.f,1.7f}){
        const double cy=cos(yaw),sy=sin(yaw),cp=cos(pitch),sp=sin(pitch),cr=cos(roll),sr=sin(roll);
        const double rot[3][3]={{cy*cr+sy*sp*sr,-cy*sr+sy*sp*cr,sy*cp},{cp*sr,cp*cr,-sp},{-sy*cr+cy*sp*sr,sy*sr+cy*sp*cr,cy*cp}};
        float head[12];const double origin[3]={.4,1.6,-.3};
        for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)head[r*4+c]=float(rot[r][c]);head[r*4+3]=float(origin[r]);}
        const double bodyOrigin[3]={.45,1.5,-.15};
        EquipmentBody::Frame body={{.45f,1.5f,-.15f},float(cos(bodyYaw)),float(sin(bodyYaw)),41,true};float result[12];
        Check(HandArmBodyFrame::HeadRelative(body,head,scale,result));
        for(unsigned k=0;k<4;++k){
            const double point[3]={k==1?.17:0.,k==2?-.2:0.,k==3?.11:0.};
            // Independently project a known body-local point onto head basis.
            const double tracking[3]={bodyOrigin[0]+cos(bodyYaw)*point[0]+sin(bodyYaw)*point[2],bodyOrigin[1]+point[1],bodyOrigin[2]+sin(bodyYaw)*point[0]-cos(bodyYaw)*point[2]};
            for(unsigned axis=0;axis<3;++axis){double expected=0;for(unsigned i=0;i<3;++i)expected+=rot[i][axis]*(tracking[i]-origin[i]);expected*=scale*(axis==2?-1:1);
                const double got=result[axis*4]*point[0]*scale+result[axis*4+1]*point[1]*scale+result[axis*4+2]*point[2]*scale+result[axis*4+3];Check(fabs(got-expected)<2e-6);}
        }
    }
    EquipmentBody::Frame body={{},1,0,1,true};const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};float out[12];for(float& v:out)v=123;
    auto unchanged=[&](){for(float v:out)Check(v==123);};
    body.valid=false;Check(!HandArmBodyFrame::HeadRelative(body,identity,1,out));unchanged();body.valid=true;
    body.epoch=0;Check(!HandArmBodyFrame::HeadRelative(body,identity,1,out));unchanged();body.epoch=1;
    body.rightX=2;Check(!HandArmBodyFrame::HeadRelative(body,identity,1,out));unchanged();body.rightX=1;
    Check(!HandArmBodyFrame::HeadRelative(body,identity,0,out));unchanged();
    Check(!HandArmBodyFrame::HeadRelative(body,nullptr,1,out));unchanged();
    Check(!HandArmBodyFrame::HeadRelative(body,identity,1,nullptr));
    body.origin.x=std::numeric_limits<float>::quiet_NaN();Check(!HandArmBodyFrame::HeadRelative(body,identity,1,out));unchanged();
    printf("PASS shared torso chart, yaw/pitch/roll, scale and atomic invalid-frame controls; %u checks\n",checks);
}
