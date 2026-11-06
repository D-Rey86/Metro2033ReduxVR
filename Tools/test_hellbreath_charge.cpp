#include "../ThirdParty/3Dmigoto/DirectX11/HellbreathCharge.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HellbreathChargeGeometry.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>
static void Require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
    HellbreathCharge::Squeeze s;
    Require(!s.Update(true,1,true,false).acquired,"grip begun away cannot acquire by moving into contact");
    Require(!s.Update(true,1,true,true).cycle&&!s.held,"no acquisition without new grip press");
    s.Update(false,1,true,true);
    Require(s.Update(true,1,true,true).acquired&&s.held,"physical contact and new grip acquire");
    Require(!s.Update(true,1,true,false).cycle&&s.held,"free wrist motion retains acquired fixed charger");
    s.Update(true,0,true,false);
    Require(s.Update(true,.6f,true,false).cycle,"fresh trigger squeeze requests exactly one native cycle");
    for(unsigned i=0;i<100;++i)Require(!s.Update(true,.7f,true,false).cycle,"held trigger never generates repeated credits");
    Require(!s.Update(true,.4f,true,false).cycle&&!s.Update(true,.6f,true,false).cycle,"threshold hysteresis prevents jitter credit");
    s.Update(true,.2f,true,false);Require(s.Update(true,.8f,true,false).cycle,"release and squeeze request next cycle");
    Require(s.Update(true,.8f,false,false).released&&!s.held,"tracking/menu/ownership loss releases");
    Require(!s.Update(true,.8f,true,true).acquired,"resumption with grip held cannot steal the hand");
    s.Update(false,0,true,true);s.Update(true,0,true,true);
    Require(s.Update(true,std::numeric_limits<float>::quiet_NaN(),true,true).released,"invalid input releases safely");
    using namespace NativeVisualReplay;
    float contact[12]={1,0,0,-.119465855f,0,1,0,.000967843f,0,0,1,.198724365f};
    Require(HellbreathChargeGeometry::Touches(contact,{.001f,.001f,.001f}),"measured lower charger bar is acquired");
    contact[3]=1;Require(!HellbreathChargeGeometry::Touches(contact,{.001f,.001f,.001f}),"distant hand does not acquire charger");
    const float live[12]={0,-1,0,.2f,1,0,0,.3f,0,0,1,.4f},rest[12]={1,0,0,-.1f,0,1,0,.2f,0,0,1,.6f};
    for(unsigned indices:{15222u,4647u,11751u,2517u,273u,144u,288u,12u,60u}){
        const unsigned bones=HellbreathCharge::Bones(indices);std::array<float,1024> palette{};
        for(unsigned i=0;i<palette.size();++i)palette[i]=float(i)*.001f;
        for(unsigned i=0;i<bones;++i)std::memcpy(palette.data()+4+12*i,live,48);
        const auto before=palette;
        Require(HellbreathCharge::Pin(indices,palette.data(),unsigned(palette.size()),live,rest),"qualified palette root pinned");
        for(unsigned i=0;i<bones;++i)for(unsigned j=0;j<12;++j)Require(std::fabs(palette[4+12*i+j]-rest[j])<1e-6f,"each native component remains coherent");
        for(unsigned i=0;i<palette.size();++i)if(i<4||i>=4+12*bones)Require(palette[i]==before[i],"material header and foreign words preserved");
        const auto good=palette;Require(!HellbreathCharge::Pin(indices,palette.data(),4+bones*12-1,live,rest)&&palette==good,"short palette untouched");
    }
    Require(HellbreathCharge::Skeleton(4647,3)==16&&HellbreathCharge::Skeleton(4647,18)==31&&HellbreathCharge::Skeleton(15222,5)==13,"measured compact joins retain live spring, rounds and gauge");
    float component[12],pinned[12],expected[12],parent[12]={1,0,0,.8f,0,0,-1,.9f,0,1,0,1};
    MountMultiply(parent,live,component);MountMultiply(parent,rest,expected);
    Require(HellbreathCharge::PinRigid(component,live,rest,pinned),"rigid gun components share the body root correction");
    for(unsigned i=0;i<12;++i)Require(std::fabs(pinned[i]-expected[i])<1e-6f,"rigid body and skinned receiver stay aligned");
    float hidden[24]={};std::memcpy(hidden,live,48);
    Require(HellbreathCharge::PinBones(hidden,2,live,rest),"CPU collision skin uses the same root correction");
    for(unsigned i=12;i<24;++i)Require(hidden[i]==0,"native hidden-bone sentinels remain exactly zero");
    std::puts("PASS Hellbreath charge ownership, squeeze edges and coherent native palette pinning");
}
