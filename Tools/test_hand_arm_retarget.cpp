#include "../ThirdParty/3Dmigoto/DirectX11/HandArmRetarget.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
using namespace HandArmRetarget;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
static void Near(Vector a,Vector b,double tolerance=1e-5){Check(Length(Subtract(a,b))<tolerance);}
int main(){
    Source source={{2,3,4},{3,3,4},{3,4,4},{0,0,1}};
    HandArmIK::Chain chain={{7,22,34},1,1,{-1,1,0},{0,1,0}};
    HandArmIK::Result solve;Check(HandArmIK::Solve(chain,{6,23,34},{0,1,0},solve));
    Deltas out;Check(Build(source,chain.shoulder,solve,out));
    const Affine expected={{0,-1,0,10,1,0,0,20,0,0,1,30}};
    for(unsigned i=0;i<12;++i){Check(std::fabs(out.upper.m[i]-expected.m[i])<1e-5);Check(std::fabs(out.lower.m[i]-expected.m[i])<1e-5);}
    Near(Point(out.upper,source.shoulder),chain.shoulder);Near(Point(out.upper,source.elbow),solve.elbow);
    Near(Point(out.lower,source.elbow),solve.elbow);Near(Point(out.lower,source.wrist),solve.wrist);
    const auto before=out;solve.reachClamped=true;Check(!Build(source,chain.shoulder,solve,out));Check(!std::memcmp(&out,&before,sizeof(out)));
    solve.reachClamped=false;source.normal={0,0,0};Check(!Build(source,chain.shoulder,solve,out));Check(!std::memcmp(&out,&before,sizeof(out)));
    Affine delta=expected;Check(!SegmentDelta({0,0,0},{1,0,0},{0,0,1},{0,0,0},{2,0,0},{0,0,1},delta));
    Check(!std::memcmp(&delta,&expected,sizeof(delta)));
    double angle=999;Affine twist;Check(TwistAtPivot({1,0,0},{2,3,4},.8,twist));
    Near(Point(twist,{2,3,4}),{2,3,4});Check(Twist(twist,{1,0,0},angle));Check(std::fabs(angle-.8)<1e-6);
    Check(Twist(twist,{-1,0,0},angle));Check(std::fabs(angle+.8)<1e-6);
    Check(UnwrapNear(-3.13,3.13,angle));Check(angle>3.13&&angle<3.16);
    const Affine perpendicular={{1,0,0,0,0,-1,0,0,0,0,-1,0}};
    angle=999;Check(!Twist(perpendicular,{0,1,0},angle));Check(angle==999);
    const Vector reach={0,0,1},restBend={0,-1,0},palmElbow={0,0,-1};
    const Vector base=WristBendHint(restBend,reach,palmElbow);
    Near(base,restBend);
    Check(TwistAtPivot(palmElbow,{0,0,0},1.3,twist));
    Near(WristBendHint(restBend,reach,Point(twist,palmElbow)),base);
    const auto outward=WristBendHint(restBend,reach,{1,0,0});
    const auto inward=WristBendHint(restBend,reach,{-1,0,0});
    Check(outward.x>0&&inward.x<0);
    HandArmIK::Chain hintChain={{0,0,0},.3,.3,reach,restBend};
    HandArmIK::Result outwardArm,inwardArm;
    Check(HandArmIK::Solve(hintChain,{0,0,.4},outward,outwardArm));
    Check(HandArmIK::Solve(hintChain,{0,0,.4},inward,inwardArm));
    Near(outwardArm.wrist,inwardArm.wrist);
    Check(outwardArm.elbow.x>inwardArm.elbow.x);
    Check(Dot(outwardArm.bendDirection,restBend)>std::cos(.35));
    for(double side:{-1.,1.}){
        const auto body=HandFingerPose::Identity();
        const Vector shoulder={side*.185,0,0},outwardAxis={side,0,0},forward={0,0,.35};
        Check(CrossBodyReachWeight(Add(shoulder,forward),shoulder,body,outwardAxis)==0);
        Check(CrossBodyReachWeight({0,-.35,0},shoulder,body,outwardAxis)==0);
        const double weight=CrossBodyReachWeight(forward,shoulder,body,outwardAxis);
        Check(weight==1);
        const auto midway=Add(Scale(shoulder,.5),forward);
        Check(std::fabs(CrossBodyReachWeight(midway,shoulder,body,outwardAxis)-.5)<1e-12);
        HandArmIK::Chain across={shoulder,.3,.3,reach,restBend};
        HandArmIK::Result plain,stable;
        Check(HandArmIK::Solve(across,forward,restBend,plain));
        Check(HandArmIK::Solve(across,forward,Add(restBend,Scale(outwardAxis,weight)),stable));
        Check(Dot(Subtract(stable.elbow,plain.elbow),outwardAxis)>.10);
        Near(stable.wrist,forward);
        Affine turned;
        Check(TwistAtPivot({0,1,0},{},.7,turned));
        Check(std::fabs(CrossBodyReachWeight(Point(turned,midway),Point(turned,shoulder),
            turned,Point(turned,outwardAxis))-.5)<1e-6);
    }
    // The old pole changes sign across a nearly vertical reach. A 2 mm
    // wrist displacement must preserve the established elbow side.
    for(unsigned side=0;side<2;++side){
        const auto body=HandFingerPose::Identity();
        const Vector pole={0,-1,0};
        const HandArmIK::Chain lowReach={{},.3,.28,pole,{1,0,0}};
        Vector previous;
        HandArmIK::Result start;
        for(int i=0;i<=120;++i){
            const Vector wrist={0,-.33,i==0?-.001:.001};
            Vector direction,preferred,bend,local;
            Check(Normalize(wrist,direction));
            Check(StablePole(pole,direction,body,preferred));
            Check(ContinuousElbowBend(pole,preferred,direction,body,side,i?&previous:nullptr,1./90,bend,local));
            HandArmIK::Result result;
            Check(HandArmIK::Solve(lowReach,wrist,bend,result));
            Near(result.wrist,wrist);
            if(i==0){
                start=result;
                Check(side?result.elbow.x>0:result.elbow.x<0);
            }else Near(result.elbow,start.elbow,.003);
            previous=local;
        }
        // A torso turn carries that bend with the player in tracking space.
        {
            Affine turned;
            Check(TwistAtPivot({0,1,0},{},1.1,turned));
            Vector direction,carried,bend,local;
            Check(Normalize(Point(turned,{0,-.33,.001}),direction));
            Check(ContinuousElbowBend(Point(turned,pole),Point(turned,{0,0,1}),direction,turned,
                side,&previous,1./90,bend,local));
            Check(HandArmIK::ProjectBend(Point(turned,previous),direction,carried));
            Near(bend,carried);
        }
        // A forward reach has a well-conditioned downwards bend. It
        // converges from either side at the existing angular limit.
        const Vector forward={0,0,1};
        for(unsigned i=0;i<60;++i){
            Vector bend,local,carried;
            Check(HandArmIK::ProjectBend(previous,forward,carried));
            Check(ContinuousElbowBend(pole,pole,forward,body,side,&previous,1./90,bend,local));
            Check(Dot(carried,bend)>=std::cos(SleeveAngularStep(1./90))-1e-12);
            previous=local;
        }
        Near(previous,pole);

        // A 4 cm circle that passes through the pole alignment must remain
        // continuous through the alignment and the join between revolutions.
        Vector lastElbow;
        for(unsigned i=0;i<=360;++i){
            const double circleAngle=i*std::acos(-1.0)/90;
            const Vector wrist={.04*std::sin(circleAngle),-.33,.04*(1+std::cos(circleAngle))};
            Vector direction,preferred,bend,local;
            Check(Normalize(wrist,direction));
            Check(StablePole(pole,direction,body,preferred));
            Check(ContinuousElbowBend(pole,preferred,direction,body,side,i?&previous:nullptr,1./90,bend,local));
            HandArmIK::Result result;
            Check(HandArmIK::Solve(lowReach,wrist,bend,result));
            Near(result.wrist,wrist);
            if(i)Near(result.elbow,lastElbow,.003);
            previous=local;
            lastElbow=result.elbow;
        }
    }
    std::mt19937 random(91);std::uniform_real_distribution<double> unit(-1,1),positive(.1,.8);
    for(unsigned n=0;n<2000;++n){
        Vector upper,lower;Check(Normalize({unit(random),unit(random),unit(random)},upper));
        Check(Normalize({unit(random),unit(random),unit(random)},lower));
        Vector normal;Check(Normalize(Cross(upper,lower),normal));
        const double a=positive(random),b=positive(random);
        Source original;original.shoulder={unit(random),unit(random),unit(random)};
        original.elbow=Add(original.shoulder,Scale(upper,a));original.wrist=Add(original.elbow,Scale(lower,b));original.normal=normal;
        // Independently forward-construct a whole-chain rigid transform, then
        // recover it through the IK and segment-frame path. Endpoint and full
        // matrix agreement must hold for both links and translated pivots.
        Vector axis;Check(Normalize({unit(random),unit(random),unit(random)},axis));
        const double theta=unit(random)*3,s=std::sin(theta*.5);
        const HandFingerPose::Quaternion q={float(axis.x*s),float(axis.y*s),float(axis.z*s),float(std::cos(theta*.5))};
        const float translation[3]={float(unit(random)),float(unit(random)),float(unit(random))};
        const Affine move=HandFingerPose::Transform(q,translation);
        const Vector shoulder=Point(move,original.shoulder),elbow=Point(move,original.elbow),wrist=Point(move,original.wrist);
        HandArmIK::Chain target={shoulder,Length(Subtract(elbow,shoulder)),Length(Subtract(wrist,elbow)),Subtract(wrist,shoulder),Subtract(elbow,shoulder)};
        Check(HandArmIK::Solve(target,wrist,Subtract(elbow,shoulder),solve));Check(!solve.reachClamped);
        Check(Build(original,shoulder,solve,out));
        for(unsigned i=0;i<12;++i){Check(std::fabs(out.upper.m[i]-move.m[i])<1e-5);Check(std::fabs(out.lower.m[i]-move.m[i])<1e-5);}
        Near(Point(out.upper,original.shoulder),shoulder);Near(Point(out.upper,original.elbow),elbow);
        Near(Point(out.lower,original.elbow),elbow);Near(Point(out.lower,original.wrist),wrist);
    }
    std::printf("PASS %u arm retarget geometry checks\n",checks);
}
