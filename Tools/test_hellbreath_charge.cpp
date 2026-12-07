#include "../ThirdParty/3Dmigoto/DirectX11/HellbreathCharge.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HellbreathChargeGeometry.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>
static void Require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
    HellbreathCharge::Squeeze s;
    Require(!s.Update(0,true,true,true).cycle,"grip by itself never charges");
    Require(!s.Update(1,false,true,false).acquired,"trigger begun away cannot acquire by moving into contact");
    Require(!s.Update(1,true,true,true).cycle&&!s.held,"no acquisition without a fresh trigger press");
    s.Update(0,true,true,true);
    const auto hold=s.Update(1,true,true,true);
    Require(hold.acquired&&!hold.cycle&&s.held,"trigger acquires without spending the existing grip");
    Require(!s.Update(1,true,true,false).cycle&&s.held,"wrist motion retains the acquired bars");
    s.Update(1,false,true,true);
    Require(s.Update(1,true,true,true).cycle,"fresh grip charges while the trigger holds the bars");
    for(unsigned i=0;i<100;++i)Require(!s.Update(.7f,true,true,false).cycle,"holding grip never repeats the charge");
    s.Update(.2f,false,true,true);
    Require(s.Update(.8f,true,true,true).cycle,"grip release resets charging without releasing the bars");
    Require(s.Update(0,true,true,true).released&&!s.held,"trigger release lets go even while squeezing grip");
    Require(s.Update(1,false,true,true).acquired,"a fresh trigger pull can acquire again");
    Require(s.Update(.8f,false,false,false).released&&!s.held,"tracking/menu/ownership loss releases");
    Require(!s.Update(.8f,true,true,true).acquired,"resumption with the trigger held cannot steal the hand");
    s.Update(0,false,true,true);
    Require(s.Update(.3f,false,true,true).acquired&&s.Update(.3f,true,true,true).cycle,"partial trigger holds and grip charges");
    Require(s.Update(std::numeric_limits<float>::quiet_NaN(),false,true,true).released,"invalid input releases safely");
    HellbreathCharge::FingerSqueeze fingers;
    float curls[5]{};
    fingers.Curls(curls);
    const float idleCurl=curls[4];
    Require(curls[0]==1.f&&curls[1]==1.f&&idleCurl<1.f,"thumb and index anchor the relaxed grasp");
    fingers.Advance(100,true);
    fingers.Advance(135,false);
    fingers.Curls(curls);
    Require(curls[0]==1.f&&curls[1]==1.f&&curls[4]>idleCurl&&curls[4]<1.f,"press closes only the free fingers");
    fingers.Advance(175,false);
    fingers.Curls(curls);
    Require(curls[4]==1.f,"even a quick press reaches the fitted closed pose");
    fingers.Advance(275,true);
    fingers.Curls(curls);
    Require(curls[4]>idleCurl&&curls[4]<1.f,"a repeat press starts from the releasing pose");
    fingers.Advance(345,false);
    fingers.Curls(curls);
    Require(curls[4]==1.f,"each new press closes from its current curl");
    fingers.Advance(550,false);
    fingers.Curls(curls);
    Require(curls[4]==idleCurl,"a held digital grip does not repeat the visual pulse");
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
