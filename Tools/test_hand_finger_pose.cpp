#include "../ThirdParty/3Dmigoto/DirectX11/HandFingerPose.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandFingerInput.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandArticulationRuntime.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <limits>
#include <algorithm>
#include <string>
using namespace HandFingerPose;
static unsigned checks=0;
static void Require(bool result,const char *what){++checks;if(!result){std::fprintf(stderr,"FAIL: %s\n",what);std::exit(2);}}
static Affine InverseRigid(const Affine&a){Affine result={};for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)result.m[r*4+c]=a.m[c*4+r];for(unsigned c=0;c<3;++c)result.m[r*4+3]-=result.m[r*4+c]*a.m[c*4+3];}return result;}
static Rig Synthetic(){
    Rig rig={};rig.count=3;rig.palmBaseRow=12;
    float position[3]={.3f,-.2f,.7f};Quaternion palm={0,.6f,0,.8f};rig.bindPalm=Transform(palm,position);
    Affine bind=rig.bindPalm;
    for(unsigned i=0;i<3;++i){Joint&j=rig.joints[i];j.baseRow=i*3;j.digit=2;j.parent=static_cast<int>(i)-1;
        j.bindLocal=Identity();j.bindLocal.m[3]=.04f;
        const float angle=(i+1)*.8f;Quaternion close={0,0,std::sin(angle*.5f),std::cos(angle*.5f)};
        float p[3]={.04f,0,0};j.closedLocal=Transform(close,p);bind=Multiply(bind,j.bindLocal);j.inverseBindGlobal=InverseRigid(bind);
    }return rig;
}
static void Controls(){
    HandFingerInput::State input;float curls[5]={};
    Require(input.Update(true,true,0,0,curls)&&curls[0]==1&&curls[1]==1,"grip closes on acquisition");
    Require(input.Update(true,false,.2f,.06f,curls)&&std::fabs(curls[0]-.5f)<.00001f,"release opens at measured interval");
    Require(input.Update(true,false,.8f,.06f,curls)&&curls[0]==0&&curls[1]==.8f,"trigger only overrides index");
    Require(!input.Update(false,true,1,.01f,curls),"device loss invalidates finger input");
    Require(input.Update(true,false,0,0,curls)&&curls[0]==0,"reconnect starts without stale grip");
    Require(!input.Update(true,false,std::numeric_limits<float>::quiet_NaN(),.01f,curls),"invalid trigger invalidates input");
    input.SetSource(1,0);
    Require(input.Update(true,true,0,0,curls),"first controller grip");
    input.SetSource(2,0);
    Require(input.Update(true,false,0,0,curls)&&curls[0]==0,"replacement controller cannot inherit grip");
    Require(input.Update(true,true,0,0,curls),"replacement controller grip");
    input.SetSource(2,1);
    Require(input.Update(true,false,0,0,curls)&&curls[0]==0,"recenter cannot inherit grip");
    Require(input.Update(true,true,0,0,curls),"grip before unchanged source");
    input.SetSource(2,1);
    Require(input.Update(true,false,0,.06f,curls)&&std::fabs(curls[0]-.5f)<.00001f,"unchanged source retains release blend");
    for(unsigned step=0;step<=20;++step){
        const float pressure=step/20.f;
        Require(input.UpdateAnalog(true,pressure,0,curls),"analog squeeze sample accepted");
        for(float value:curls)Require(value==pressure,"all digits follow partial grip exactly");
    }
    for(int step=20;step>=0;--step){
        const float pressure=step/20.f;
        Require(input.UpdateAnalog(true,pressure,.8f,curls),"analog release sample accepted");
        Require(curls[0]==pressure&&curls[2]==pressure&&curls[3]==pressure&&curls[4]==pressure,"release follows physical squeeze without digital blend");
        Require(curls[1]==(pressure>.8f?pressure:.8f),"analog trigger remains index override");
    }
    Require(input.UpdateAnalog(true,.25f,0,curls)&&curls[0]==.25f,"partial grip does not become a button threshold");
    Require(input.Update(true,false,0,0,curls)&&curls[0]==0,"switch to digital discards analog release history");
    Require(!input.UpdateAnalog(true,std::numeric_limits<float>::quiet_NaN(),0,curls),"nonfinite grip rejected");
    Require(!input.UpdateAnalog(true,-.01f,0,curls)&&!input.UpdateAnalog(true,1.01f,0,curls),"out-of-range grip rejected");
    Require(!input.UpdateAnalog(false,.5f,0,curls),"disconnected analog grip rejected");
    HandFingerInput::GripSignal signal;
    Require(!signal.Observe(false,.5f,true),"joystick/unsupported scalar cannot supply grip");
    Require(!signal.Observe(true,0,false)&&!signal.Observe(true,0,true),"unpopulated scalar retains digital grip");
    Require(signal.Observe(true,.05f,false),"partial pressure below button threshold establishes signal");
    Require(signal.Observe(true,.5f,true),"populated scalar remains analog across button threshold");
    Require(!signal.Observe(true,0,true),"missing zero pressure cannot suppress a held digital grip");
    Require(signal.Observe(true,0,false),"analog release reaches exact neutral");
    Require(!signal.Observe(false,.8f,false),"capability loss clears analog signal");
    Require(!signal.Observe(true,0,true),"new capability cannot inherit old pressure evidence");
    Require(signal.Observe(true,.25f,false),"new capability can establish fresh signal");
    signal.Reset();Require(!signal.Observe(true,0,false),"controller replacement clears pressure evidence");
    Rig rig=Synthetic();Prepared prepared={};Require(Prepare(rig,prepared),"prepare rotated/translated synthetic palm");
    float source[80]={};for(unsigned row=0;row<5;++row){Affine identity=Identity();std::memcpy(source+(row*3+1)*4,identity.m,sizeof(identity.m));}
    float values[5]={.5f,.5f,.5f,.5f,.5f},candidate[80];std::memcpy(candidate,source,sizeof(source));
    Require(Apply(prepared,values,candidate,80),"valid bounded pose");Require(!std::memcmp(source+52,candidate+52,48),"palm unchanged");
    Rig invalid=rig;invalid.joints[1].parent=1;Require(!Prepare(invalid,prepared),"self-parent rejected");
    invalid=rig;invalid.joints[1].digit=4;Require(!Prepare(invalid,prepared),"cross-finger parent rejected");
    invalid=rig;invalid.joints[1].baseRow=0;Require(!Prepare(invalid,prepared),"duplicate rows rejected");
    invalid=rig;invalid.joints[1].inverseBindGlobal.m[3]+=.01f;Require(!Prepare(invalid,prepared),"inconsistent inverse bind rejected");
    invalid=rig;invalid.joints[0].closedLocal.m[0]=2;Require(!Prepare(invalid,prepared),"scaled joint rejected");
    invalid=rig;invalid.count=21;Require(!Prepare(invalid,prepared),"oversized rig rejected");
    Require(Prepare(rig,prepared),"prepare after rejected controls");
    std::memcpy(candidate,source,sizeof(source));values[0]=std::numeric_limits<float>::quiet_NaN();
    Require(!Apply(prepared,values,candidate,80),"nonfinite input rejected");Require(!std::memcmp(source,candidate,sizeof(source)),"invalid input atomic");
    values[0]=1.1f;Require(!Apply(prepared,values,candidate,80),"out of range input rejected");values[0]=.5f;
    Require(!Apply(prepared,values,candidate,63),"short palette rejected");Require(!std::memcmp(source,candidate,sizeof(source)),"short palette atomic");
    for(float &v:values)v=1;
    Require(Apply(prepared,values,candidate,80,true),"closed exact option");Require(!std::memcmp(source,candidate,sizeof(source)),"closed native palette byte identity");
    for(float &v:values)v=0;Require(Apply(prepared,values,candidate,80),"open endpoint");
    for(unsigned i=0;i<rig.count;++i)Require(!std::memcmp(candidate+(rig.joints[i].baseRow+1)*4,source+52,48),"open finger copies palm exactly");
    FrameCache cache;for(float &v:values)v=.5f;
    Require(cache.Update(10,prepared,values),"cache first simulation frame");Require(cache.Evaluations()==1,"one simulation evaluation");
    Require(cache.Update(10,prepared,values),"cache second eye reuses simulation");Require(cache.Evaluations()==1,"no duplicate eye evaluation");
    float direct[80];std::memcpy(direct,source,sizeof(source));std::memcpy(candidate,source,sizeof(source));
    Require(Apply(prepared,values,direct,80)&&cache.ApplyTo(candidate,80),"direct and cached poses apply");
    for(unsigned i=0;i<80;++i)Require(std::fabs(direct[i]-candidate[i])<.000001f,"cache matches direct pose");
    Require(cache.Update(11,prepared,values)&&cache.Evaluations()==2,"new frame evaluates once");
    cache.Invalidate();Require(!cache.ApplyTo(candidate,80),"invalidated cache cannot apply stale pose");
}
static void Read(FILE*file,void*destination,size_t bytes){Require(std::fread(destination,1,bytes,file)==bytes,"complete fixture field");}
static float Native(const char *path){
    FILE *file=nullptr;Require(!fopen_s(&file,path,"rb")&&file,"open private native fixture");
    char magic[4];uint32_t count=0,palm=0,total=0;Read(file,magic,4);Read(file,&count,4);Read(file,&palm,4);Read(file,&total,4);
    Require(!std::memcmp(magic,"HFP1",4)&&count<=20&&total<=4096,"fixture identity/bounds");
    Rig rig={};rig.count=count;rig.palmBaseRow=palm;Read(file,&rig.bindPalm,48);
    for(unsigned i=0;i<count;++i){Joint &j=rig.joints[i];Read(file,&j.baseRow,4);Read(file,&j.digit,4);Read(file,&j.parent,4);Read(file,&j.bindLocal,48);Read(file,&j.closedLocal,48);Read(file,&j.inverseBindGlobal,48);}
    std::vector<float> source(total);Read(file,source.data(),total*4);Require(std::fgetc(file)==EOF,"no trailing fixture data");std::fclose(file);
    Prepared prepared={};Require(Prepare(rig,prepared),"prepare measured native joints");
    if(palm==51||palm==105){
        HandArticulation::Runtime runtime;
        const std::wstring wide(path,path+std::strlen(path));
        Require(runtime.Initialize(wide.c_str(),palm)&&runtime.Ready(),"runtime validates private rig file");
        float zero[5]={};std::vector<float> active=source;
        Require(runtime.Apply(123,zero,active.data(),active.size(),false),"runtime applies prepared pose");
        HandArticulation::Runtime wrong;
        Require(!wrong.Initialize(wide.c_str(),palm==51?105:51),"runtime rejects wrong hand bank");
    }
    const std::string oraclePath=std::string(path).substr(0,std::string(path).find_last_of("/\\")+1)+"oracle.bin";
    Require(!fopen_s(&file,oraclePath.c_str(),"rb")&&file,"open independent Rodrigues oracle");
    uint32_t samples=0,joints=0;Read(file,magic,4);Read(file,&samples,4);Read(file,&joints,4);
    Require(!std::memcmp(magic,"HFO1",4)&&samples<=1000&&joints==count,"oracle identity/bounds");
    float maxError=0;
    for(unsigned sample=0;sample<samples;++sample){
        float values[5];Read(file,values,sizeof(values));Affine expected[MaxJoints];Read(file,expected,count*48);
        std::vector<float> actual=source;
        Require(Apply(prepared,values,actual.data(),actual.size()),"measured pose applies");
        bool written[4096]={};
        for(unsigned i=0;i<count;++i){const unsigned start=(rig.joints[i].baseRow+1)*4;
            for(unsigned value=0;value<12;++value){const float error=std::fabs(actual[start+value]-expected[i].m[value]);maxError=std::max(maxError,error);Require(error<0.000004f,"native pose matches independent oracle");written[start+value]=true;}
        }
        for(unsigned i=0;i<total;++i)if(!written[i])Require(!std::memcmp(&actual[i],&source[i],4),"non-finger floats byte-identical");
        if(sample==samples-1){
            for(unsigned i=0;i<count;++i){const Joint&joint=rig.joints[i];Affine skin;std::memcpy(skin.m,actual.data()+(joint.baseRow+1)*4,48);Require(Rigid(skin),"intermediate skin remains rigid");}
        }
    }
    Require(std::fgetc(file)==EOF,"no trailing oracle data");std::fclose(file);
    float closed[5]={1,1,1,1,1};std::vector<float> exact=source;
    Require(Apply(prepared,closed,exact.data(),exact.size(),true),"exact closed native input");
    Require(!std::memcmp(source.data(),exact.data(),total*4),"entire closed palette identical");
    std::printf("PASS native fixture %s: %u samples, max oracle error %.9g\n",path,samples,maxError);
    return maxError;
}
static void RagdollRotationDrift(){
    // World transforms from the Frontline re-grab capture.
    const Affine bones[]={
        {{-.3879566133f,.9005816013f,-.1960362482f,106.9200341f,
          -.8623975985f,-.2796310239f,.4220094507f,30.73141543f,
          .3252437647f,.3327761324f,.8851400875f,-19.40529104f}},
        {{.09483807951f,.9333084344f,.3462966865f,106.8716973f,
          .8973083284f,-.2307888165f,.3762820534f,30.28826721f,
          .43111666f,.2750424799f,-.8593575644f,-19.61813368f}},
        {{.7852008297f,-.6035844595f,.1382874399f,107.0565688f,
          -.1781548378f,-.006335600167f,.983993491f,30.33405152f,
          -.5930173751f,-.7972899635f,-.1125088036f,-20.150245f}},
    };
    Affine corrected=Identity();
    for(const auto& bone:bones){
        Require(!Rigid(bone),"strict check rejects captured ragdoll rotation");
        Require(RemoveSmallRotationDrift(bone,corrected)&&Rigid(corrected),"captured ragdoll rotation corrected");
        for(unsigned i:{3u,7u,11u})Require(corrected.m[i]==bone.m[i],"ragdoll translation preserved");
    }
    const auto valid=corrected;
    Require(RemoveSmallRotationDrift(valid,corrected)&&!std::memcmp(&valid,&corrected,sizeof(valid)),"rigid pose unchanged");
    auto invalid=Identity();invalid.m[0]=-1;
    Require(!RemoveSmallRotationDrift(invalid,corrected),"reflected pose rejected");
    invalid=Identity();invalid.m[1]=.01f;
    Require(!RemoveSmallRotationDrift(invalid,corrected),"sheared pose rejected");
    invalid=Identity();invalid.m[0]=1.01f;
    Require(!RemoveSmallRotationDrift(invalid,corrected),"scaled pose rejected");
    invalid.m[0]=std::numeric_limits<float>::quiet_NaN();
    Require(!RemoveSmallRotationDrift(invalid,corrected),"nonfinite pose rejected");
    Require(!std::memcmp(&valid,&corrected,sizeof(valid)),"invalid pose leaves previous result intact");
}
int main(int argc,char**argv){Controls();RagdollRotationDrift();for(int i=1;i<argc;++i)Native(argv[i]);std::printf("PASS %u articulation/control checks\n",checks);return 0;}
