#include "../ThirdParty/3Dmigoto/DirectX11/ControllerWeaponMount.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static unsigned checks=0;
static void require(bool ok){++checks;if(!ok)std::abort();}
static HandFingerPose::Affine turn(unsigned axis,float angle){
    auto r=HandFingerPose::Identity();const unsigned a=(axis+1)%3,b=(axis+2)%3;
    r.m[a*4+a]=r.m[b*4+b]=std::cos(angle);r.m[a*4+b]=-std::sin(angle);r.m[b*4+a]=std::sin(angle);return r;
}
static void linear(const HandFingerPose::Affine& a,float out[9]){for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)out[r*3+c]=a.m[r*4+c];}
int main(){
    using namespace HandFingerPose;
    for(unsigned axis=0;axis<3;++axis)for(int step=-36;step<=36;++step)for(int support=-36;support<=36;++support){
        const auto base=Multiply(turn(axis,step*.0872664626f),turn((axis+1)%3,.37f));
        auto distortion=Identity();distortion.m[0]+=1.1e-5f;distortion.m[5]-=7e-6f;distortion.m[1]=3e-6f;
        const auto rounded=Multiply(base,distortion),expected=turn((axis+2)%3,support*.0872664626f);
        const auto supported=Multiply(expected,rounded);
        float one[9],two[9],out[9];linear(rounded,one);linear(supported,two);
        require(ControllerWeaponMount::SupportRotationDelta(false,two,one,out));
        for(unsigned k=0;k<9;++k)require(out[k]==(k%4==0?1.f:0.f));
        require(ControllerWeaponMount::SupportRotationDelta(true,two,one,out));
        auto actual=Identity();for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){actual.m[r*4+c]=out[r*3+c];require(std::fabs(actual.m[r*4+c]-expected.m[r*4+c])<2e-6f);}
        require(Rigid(actual));
        // Aliasing must retain the complete input until the result is ready.
        require(ControllerWeaponMount::SupportRotationDelta(true,two,one,one));
        for(unsigned k=0;k<9;++k)require(one[k]==out[k]);
    }
    float invalid[9]={},out[9];for(auto& v:out)v=9;
    require(!ControllerWeaponMount::SupportRotationDelta(true,invalid,invalid,out));for(float v:out)require(v==9);
    invalid[0]=std::numeric_limits<float>::quiet_NaN();require(!ControllerWeaponMount::SupportRotationDelta(true,invalid,invalid,out));
    require(!ControllerWeaponMount::SupportRotationDelta(true,nullptr,invalid,out));
    require(!ControllerWeaponMount::SupportRotationDelta(true,invalid,nullptr,out));
    require(!ControllerWeaponMount::SupportRotationDelta(false,nullptr,nullptr,nullptr));
    require(ControllerWeaponMount::SupportRotationDelta(false,nullptr,nullptr,out));for(unsigned k=0;k<9;++k)require(out[k]==(k%4==0?1.f:0.f));
    std::printf("PASS: support rotation cancellation, strict rigidity and unchanged inactive support; %u checks\n",checks);
}
