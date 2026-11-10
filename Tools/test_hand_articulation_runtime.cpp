#include "../ThirdParty/3Dmigoto/DirectX11/HandArticulationRuntime.h"
#include "../ThirdParty/3Dmigoto/DirectX11/JournalHandRouting.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <limits>
using namespace HandFingerPose;
static void Require(bool ok,const char*why){if(!ok){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static Rig Fixture(){
    Rig rig={};rig.count=15;rig.palmBaseRow=51;rig.bindPalm=Identity();
    for(unsigned i=0;i<15;++i){
        auto&joint=rig.joints[i];joint.baseRow=i*3;joint.digit=i/3;
        joint.parent=i%3?int(i)-1:-1;
        joint.bindLocal=Identity();joint.inverseBindGlobal=Identity();
        joint.closedLocal={{0,-1,0,0,1,0,0,0,0,0,1,0}};
    }
    return rig;
}
static void Write(const char*tag,const Rig&rig,unsigned trailing=0){
    FILE*f=nullptr;Require(!fopen_s(&f,"hand-articulation-fixture.bin","wb")&&f,"fixture open");
    const uint32_t floats=256;
    Require(std::fwrite(tag,4,1,f)==1&&std::fwrite(&rig.count,4,1,f)==1
        &&std::fwrite(&rig.palmBaseRow,4,1,f)==1&&std::fwrite(&floats,4,1,f)==1
        &&std::fwrite(&rig.bindPalm,48,1,f)==1,"fixture header");
    for(unsigned i=0;i<rig.count;++i){const auto&j=rig.joints[i];
        Require(std::fwrite(&j.baseRow,4,1,f)==1&&std::fwrite(&j.digit,4,1,f)==1
            &&std::fwrite(&j.parent,4,1,f)==1&&std::fwrite(&j.bindLocal,48,1,f)==1
            &&std::fwrite(&j.closedLocal,48,1,f)==1&&std::fwrite(&j.inverseBindGlobal,48,1,f)==1,"fixture joint");
    }
    std::array<float,256>unused{};Require(std::fwrite(unused.data(),sizeof(unused),1,f)==1,"fixture payload");
    for(unsigned i=0;i<trailing;++i)Require(std::fputc(0,f)!=EOF,"extra byte");
    Require(!std::fclose(f),"fixture close");
}
static std::array<float,256> Palette(){
    std::array<float,256> p{};for(unsigned i=0;i<p.size();++i)p[i]=float(i)+.125f;
    const auto identity=Identity();std::memcpy(p.data()+(51+1)*4,&identity,48);return p;
}
#include "../ThirdParty/3Dmigoto/DirectX11/ArmoryRightHandPose.h"
int main(){
    {
        std::array<float,964> source{},target{};
        for(unsigned i=0;i<964;++i){source[i]=float(i)+.125f;target[i]=-float(i)-.75f;}
        auto expected=target;
        for(unsigned j=0;j<18;++j){const unsigned from=54+j*3,to=from+(j<15?9:12);std::memcpy(expected.data()+(to+1)*4,source.data()+(from+1)*4,48);}
        for(unsigned row:{108u,120u,123u})std::memcpy(expected.data()+(row+1)*4,source.data()+424,48);
        Require(ArmoryRightHandPose::CopyNormalOpening(source.data(),964,target.data(),964)&&target==expected,"opening named bank and auxiliary rigid cuff; foreign words preserved");
        auto alias=source;auto aliasExpected=source;
        for(unsigned j=0;j<18;++j){const unsigned from=54+j*3,to=from+(j<15?9:12);std::memcpy(aliasExpected.data()+(to+1)*4,source.data()+(from+1)*4,48);}
        for(unsigned row:{108u,120u,123u})std::memcpy(aliasExpected.data()+(row+1)*4,source.data()+424,48);
        Require(ArmoryRightHandPose::CopyNormalOpening(alias.data(),964,alias.data(),964)&&alias==aliasExpected,"opening alias preserves original palm/digits");
        Require(!ArmoryRightHandPose::CopyNormalOpening(source.data(),435,target.data(),964),"opening short source rejected");
        Require(!ArmoryRightHandPose::CopyNormalOpening(source.data(),964,target.data(),507),"opening short cuff target rejected");
    }

    {
        std::array<float,964> normal{},armory{};
        for(unsigned i=0;i<964;++i){normal[i]=float(i)+.25f;armory[i]=-float(i)-.5f;}
        const auto before=armory;
        Require(ArmoryRightHandPose::CopyNormal(normal.data(),normal.size(),armory.data(),armory.size()),"armory right bank remapped");
        for(unsigned i=0;i<964;++i)Require(armory[i]==(i>=244&&i<460?normal[i-24]:before[i]),"right mapping preserves left and cuff");
        auto overlapping=normal;
        Require(ArmoryRightHandPose::CopyNormal(overlapping.data(),964,overlapping.data(),964),"overlapping chart copy supported");
        for(unsigned i=244;i<460;++i)Require(overlapping[i]==normal[i-24],"overlap retains immutable source order");
        Require(!ArmoryRightHandPose::CopyNormal(normal.data(),435,armory.data(),964),"short source rejected");
        Require(!ArmoryRightHandPose::CopyNormal(normal.data(),964,armory.data(),459),"short target rejected");
    }
    Require(!GetJournalHandRouting(false,true,false,false,true).freezeEmptyHand,"default late route remains native");
    Require(GetJournalHandRouting(false,true,false,false,true,true).freezeEmptyHand,"opt-in empty late hand admitted");
    Require(!GetJournalHandRouting(false,true,false,true,true,true).freezeEmptyHand,"journal retains native grip");
    Require(!GetJournalHandRouting(false,true,true,false,true,true).freezeEmptyHand,"charger retains native animation");
    Require(!GetJournalHandRouting(false,false,false,false,true,true).freezeEmptyHand,"equipped weapon never frozen");
    Require(!GetJournalHandRouting(true,true,false,false,true,true).freezeEmptyHand,"right policy never owns left draw");
    const auto rig=Fixture();float curls[5]={1,1,1,1,1};
    Write("HFP1",rig);HandArticulation::Runtime legacy;
    Require(legacy.Initialize(L"hand-articulation-fixture.bin",51),"legacy asset accepted");
    auto p=Palette();const auto before=p;
    Require(legacy.Apply(1,curls,p.data(),p.size(),true)&&p==before,"legacy native closed endpoint remains byte exact");
    Write("HFP2",rig);HandArticulation::Runtime authored;
    {
        HandArticulation::Runtime fitted;float joints[15];for(float& x:joints)x=.5f;
        joints[1]=0;joints[2]=1;
        Require(fitted.InitializeHolding(L"hand-articulation-fixture.bin",51,0,joints),"object-fitted endpoint initialized");
        auto fittedPalette=Palette(),expected=fittedPalette;
        Prepared source;Require(Prepare(rig,source),"fixture prepared");Rig fittedRig=rig;
        for(unsigned i=0;i<15;++i)fittedRig.joints[i].closedLocal=Interpolate(source.joints[i],joints[i]);
        Prepared expectedRig;Require(Prepare(fittedRig,expectedRig),"independent endpoint prepared");
        Require(Apply(expectedRig,curls,expected.data(),expected.size()),"expected object pose");
        Require(fitted.Apply(1,curls,fittedPalette.data(),fittedPalette.size(),true)&&fittedPalette==expected,"fitted pose preserves non-finger words and actual palm");
        joints[0]=NAN;HandArticulation::Runtime bad;
        Require(!bad.InitializeHolding(L"hand-articulation-fixture.bin",51,0,joints)&&!bad.Ready(),"invalid fitted endpoint fails closed");
        joints[0]=.5f;Require(!bad.InitializeHolding(L"hand-articulation-fixture.bin",51,0,joints),"invalid initialization does not rescan per frame");
    }
    Require(authored.Initialize(L"hand-articulation-fixture.bin",51),"authored asset accepted");
    Require(authored.Apply(2,curls,p.data(),p.size(),true)&&p!=before,"authored closed endpoint reaches renderer");
    for(unsigned i=0;i<p.size();++i){
        const bool finger=i>=4&&i<46*4;
        if(!finger)Require(p[i]==before[i],"authored endpoint preserves all non-finger rows");
    }
    for(const char*tag:{"HFP0","HFP3"}){
        Write(tag,rig);HandArticulation::Runtime invalid;
        Require(!invalid.Initialize(L"hand-articulation-fixture.bin",51),"unknown schema rejected");
    }
    Write("HFP2",rig,1);HandArticulation::Runtime oversized;
    Require(!oversized.Initialize(L"hand-articulation-fixture.bin",51),"extra payload rejected");
    Write("HFP2",rig);HandArticulation::Runtime wrongPalm;
    Require(!wrongPalm.Initialize(L"hand-articulation-fixture.bin",105),"other mesh bank rejected");
    auto late=rig;late.palmBaseRow=57;
    for(auto&joint:late.joints)joint.baseRow+=3;
    Write("HFP2",late);HandArticulation::Runtime lateLeft;
    Require(lateLeft.Initialize(L"hand-articulation-fixture.bin",57,3),"audited late-left layout accepted");
    HandArticulation::Runtime wrongRows;
    Require(!wrongRows.Initialize(L"hand-articulation-fixture.bin",57,0),"same palm with foreign finger rows rejected");
    auto latePalette=Palette();const auto identity=Identity();
    std::memcpy(latePalette.data()+(57+1)*4,&identity,48);
    const auto lateBefore=latePalette;
    Require(lateLeft.Apply(3,curls,latePalette.data(),latePalette.size(),false),"late-left articulation applies");
    for(unsigned i=0;i<latePalette.size();++i)
        if(i<16||i>=196)Require(latePalette[i]==lateBefore[i],"late-left preserves wrist/palm and foreign rows");
    auto malformed=rig;malformed.joints[0].closedLocal.m[0]=std::numeric_limits<float>::quiet_NaN();
    Write("HFP2",malformed);HandArticulation::Runtime nonfinite;
    Require(!nonfinite.Initialize(L"hand-articulation-fixture.bin",51),"nonfinite authored transform rejected");
    Write("HFP1",rig);Require(!nonfinite.Initialize(L"hand-articulation-fixture.bin",51),"failed one-time load does not retry per frame");
    Require(!std::remove("hand-articulation-fixture.bin"),"remove test fixture");
    std::puts("PASS: legacy/authored closed endpoints, unrelated palette rows and bounded asset rejection");
}
