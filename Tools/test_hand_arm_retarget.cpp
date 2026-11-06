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
