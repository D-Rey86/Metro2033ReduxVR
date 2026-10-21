#include "../ThirdParty/3Dmigoto/DirectX11/HandArmIK.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace HandArmIK;
static unsigned checks=0;
static void Require(bool value,const char*label){++checks;if(!value){std::fprintf(stderr,"FAIL %s\n",label);std::exit(2);}}
static void Close(double a,double b,const char*label){Require(std::fabs(a-b)<=2e-10,label);}
static void Verify(const Chain&chain,const Result&r){
    Close(Length(Subtract(r.elbow,chain.shoulder)),chain.upperLength,"upper length preserved");
    Close(Length(Subtract(r.wrist,r.elbow)),chain.lowerLength,"lower length preserved");
    Close(Dot(r.reachDirection,r.bendDirection),0,"bend perpendicular to reach");
    Close(Length(r.bendDirection),1,"bend unit length");
}
int main(){
    Chain chain{{2,-3,4},.3410705029964447,.27870160341262856,{1,0,0},{0,1,0}};
    Result result;
    Require(Solve(chain,{2.4,-3,4},{0,1,0},result),"native length pair reachable target");Verify(chain,result);
    Close(result.elbow.x-chain.shoulder.x,(.4*.4+chain.upperLength*chain.upperLength-chain.lowerLength*chain.lowerLength)/.8,"independent cosine law");
    Close(result.wrist.x,2.4,"reachable target preserved");Require(!result.reachClamped,"reachable target not clamped");
    Require(Solve(chain,{4,-3,4},{0,1,0},result),"overreach solved");Verify(chain,result);
    Require(result.reachClamped,"overreach reported");Close(result.solvedDistance,chain.upperLength+chain.lowerLength,"maximum exact reach");
    Require(Solve(chain,chain.shoulder,{1,0,0},result),"coincident unequal chain solved with references");Verify(chain,result);
    Require(result.usedReferenceReach&&result.usedReferenceBend&&result.reachClamped,"singular and clamp reported");
    Chain equal=chain;equal.upperLength=equal.lowerLength=.3;
    Require(Solve(equal,equal.shoulder,{0,1,0},result),"equal chain can fold at shoulder");Verify(equal,result);
    Close(Length(Subtract(result.wrist,equal.shoulder)),0,"folded wrist at target");
    // A forward-constructed chain has an independently known elbow and wrist.
    // Exercise changing reach/pole directions and length ratios in 3D.
    for(unsigned i=0;i<2000;++i){
        const double yaw=i*.071,pitch=.7*std::sin(i*.023),angle=.05+3.0*(i%127)/126.0;
        Vector reach{std::cos(yaw)*std::cos(pitch),std::sin(pitch),std::sin(yaw)*std::cos(pitch)};
        Vector bend{-std::sin(yaw),0,std::cos(yaw)};
        Chain c=chain;c.upperLength=.15+.4*(i%83)/82.0;c.lowerLength=.12+.4*(i%61)/60.0;
        const double distance=std::sqrt(c.upperLength*c.upperLength+c.lowerLength*c.lowerLength-2*c.upperLength*c.lowerLength*std::cos(angle));
        const Vector target=Add(c.shoulder,Scale(reach,distance));
        Require(Solve(c,target,bend,result),"3D forward chain solved");Verify(c,result);
        Close(Length(Subtract(result.wrist,target)),0,"3D target reconstructed");
        Require(Dot(Subtract(result.elbow,c.shoulder),bend)>=0,"elbow retains measured pole side");
    }
    const Result before=result;
    Chain invalid=chain;invalid.referenceReach={};
    Require(!Solve(invalid,invalid.shoulder,{0,1,0},result),"coincident target requires reference reach");
    invalid=chain;invalid.referenceBend={1,0,0};
    Require(!Solve(invalid,{2.4,-3,4},{1,0,0},result),"parallel pole needs measured fallback");
    invalid=chain;invalid.upperLength=0;Require(!Solve(invalid,{2.4,-3,4},{0,1,0},result),"zero bone rejected");
    Require(!Solve(chain,{std::numeric_limits<double>::quiet_NaN(),0,0},{0,1,0},result),"nonfinite target rejected");
    Require(!std::memcmp(&before,&result,sizeof(result)),"all rejected inputs leave result unchanged");
    std::printf("PASS %u arm geometry checks; no runtime IK acceptance claimed\n",checks);
}
