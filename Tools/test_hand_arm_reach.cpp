#include "../ThirdParty/3Dmigoto/DirectX11/HandArmReach.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
using namespace HandArmReach;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){printf("FAIL %u\n",checks);exit(1);}}
int main(){
    const double maximumReach=.77;
    const double inset=.00001;
    Check(Length(WristCorrection({0,-.6,.2},maximumReach,inset))==0);
    const Vector standing={.14,-.91,.18};
    const auto correction=WristCorrection(standing,maximumReach,inset);
    Check(fabs(Length(Add(standing,correction))-(maximumReach-inset))<1e-12);
    Check(correction.y>0&&correction.x<0&&correction.z<0);
    Check(fabs(LimitTranslation({0,0,.75},{0,0,-.08},maximumReach)-.25)<1e-12);
    Check(LimitTranslation({0,0,maximumReach},{0,0,-.08},maximumReach)==0);
    Check(LimitTranslation({0,0,maximumReach},{0,0,.08},maximumReach)==1);
    Check(LimitTranslation({0,0,.81},{0,0,.02},maximumReach)==1);
    Check(LimitTranslation({0,0,.81},{0,0,-.02},maximumReach)==0);
    const Vector offset={.16,.40,.61},step={.05,0,-.08};
    const double permitted=LimitTranslation(offset,step,maximumReach);
    Check(permitted>0&&permitted<1);
    Check(fabs(Length(Subtract(offset,Scale(step,permitted)))-maximumReach)<1e-12);
    Result out;Check(Solve({0,0,0},{.15,0,0},{.4,0,0},.34,.28,{0,-1,0},out));Check(!out.adjusted&&out.shoulder.x==.15);
    Check(Solve({0,0,0},{.15,0,0},{0,0,.7},.34,.28,{0,-1,0},out));Check(out.adjusted);
    Check(fabs(Length(out.shoulder)-.15)<1e-12);Check(fabs(Length(Subtract({0,0,.7},out.shoulder))-.62)<1e-12);
    // Analytic two-sphere circle in z=constant; nearest rest lies at positive x.
    const double z=(.15*.15+.7*.7-.62*.62)/(2*.7);
    Check(fabs(out.shoulder.z-z)<1e-12&&fabs(out.shoulder.x-sqrt(.15*.15-z*z))<1e-12&&out.shoulder.y==0);
    Check(Solve({0,0,0},{.15,0,0},{.15,0,0},.34,.28,{0,-1,0},out));Check(out.adjusted);
    Check(fabs(Length(out.shoulder)-.15)<1e-12&&fabs(Length(Subtract({.15,0,0},out.shoulder))-.06)<1e-12);
    const auto saved=out;Check(!Solve({0,0,0},{.15,0,0},{0,0,1},.34,.28,{0,-1,0},out));Check(!memcmp(&saved,&out,sizeof(out)));
    Check(!Solve({0,0,0},{0,0,0},{.1,0,0},.34,.28,{0,-1,0},out));Check(!memcmp(&saved,&out,sizeof(out)));
    for(double side:{-1.,1.}){
        const Vector clavicle={side*.035,0,0},shoulder={side*.185,0,0};
        const Vector wrist={-side*.12,-.14,.74},outward={side,0,0},down={0,-1,0};
        Check(Follow(clavicle,shoulder,wrist,.34,.28,down,out));
        const auto original=out;
        LimitMedialShoulder(clavicle,shoulder,wrist,.34,.28,outward,down,0,out);
        Check(out.shoulder.x==original.shoulder.x&&out.lengthScale==original.lengthScale);
        LimitMedialShoulder(clavicle,shoulder,wrist,.34,.28,outward,down,1,out);
        Check(Dot(Subtract(out.shoulder,clavicle),outward)>.074999);
        Check(fabs(Length(Subtract(out.shoulder,clavicle))-.15)<1e-12);
        HandArmIK::Chain fitted={out.shoulder,.34*out.lengthScale,.28*out.lengthScale,{0,0,1},down};
        HandArmIK::Result solution;
        Check(HandArmIK::Solve(fitted,wrist,down,solution));
        Check(!solution.reachClamped&&Length(Subtract(solution.wrist,wrist))<1e-12);
    }
    std::mt19937 rng(41);std::uniform_real_distribution<double> random(-1,1);
    for(unsigned n=0;n<2000;++n){
        const Vector base={random(rng)*3,random(rng)*3,random(rng)*3};Vector restDirection,targetDirection;
        Check(Normalize({random(rng),random(rng),random(rng)},restDirection));Check(Normalize({random(rng),random(rng),random(rng)},targetDirection));
        const Vector rest=Add(base,Scale(restDirection,.15)),target=Add(base,Scale(targetDirection,.65));
        Check(Solve(base,rest,target,.34,.28,{0,-1,0},out));
        Check(fabs(Length(Subtract(out.shoulder,base))-.15)<1e-12);
        const double reach=Length(Subtract(target,out.shoulder));Check(reach>=.06-1e-12&&reach<=.62+1e-12);
        HandArmIK::Chain chain={out.shoulder,.34,.28,Subtract(target,out.shoulder),restDirection};HandArmIK::Result two;
        Check(HandArmIK::Solve(chain,target,restDirection,two));Check(!two.reachClamped);
        if(!out.adjusted){Check(Length(Subtract(out.shoulder,rest))==0);continue;}
        // Every sampled point of the feasible circle must be at least as far
        // from rest. This independently checks the nearest-shoulder policy.
        const double along=(.15*.15+.65*.65-reach*reach)/(2*.65),radius=sqrt(.15*.15-along*along);Vector u,v;
        Check(ProjectBend(restDirection,targetDirection,u));
        Check(Normalize({targetDirection.y*u.z-targetDirection.z*u.y,targetDirection.z*u.x-targetDirection.x*u.z,targetDirection.x*u.y-targetDirection.y*u.x},v));
        const double chosen=Length(Subtract(out.shoulder,rest));
        for(unsigned i=0;i<16;++i){const double theta=i*2*acos(-1.)/16;const Vector other=Add(base,Add(Scale(targetDirection,along),Add(Scale(u,radius*cos(theta)),Scale(v,radius*sin(theta)))));Check(Length(Subtract(other,rest))+1e-12>=chosen);}
    }
    printf("PASS clavicle-preserving closest shoulder, annulus, unreachable and atomic controls; %u checks\n",checks);
}
