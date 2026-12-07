#include "../ThirdParty/3Dmigoto/DirectX11/HandArmReach.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandArmRetarget.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandArmFit.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using namespace HandArmRetarget;
static unsigned checks=0;
static void Check(bool v){++checks;if(!v){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
int main(){
    const auto body=HandFingerPose::Identity();
    const Source source={{0,0,0},{.34,0,0},{.34,.28,0},{0,0,1}};
    for(unsigned az=0;az<40;++az)for(unsigned el=0;el<21;++el)for(double distance:{0.,.001,.059,.061,.3,.62,.7,.8,1.,1.5,2.}){
        const double a=az*.15707963267948966,b=el*.15707963267948966-1.5707963267948966;
        const Vector target={distance*std::cos(b)*std::cos(a),distance*std::sin(b),distance*std::cos(b)*std::sin(a)};
        HandArmReach::Result reach;Check(HandArmReach::Follow({-.15,0,0},{0,0,0},target,.34,.28,{0,-1,0},reach));
        Check(HandArmIK::Finite(reach.shoulder));
        Vector direction,bend;
        if(!Normalize(Subtract(target,reach.shoulder),direction))direction={1,0,0};
        Check(StablePole({0,-1,0},direction,body,bend));
        Check(std::abs(Length(Subtract(reach.shoulder,Vector{-.15,0,0}))-.15)<1e-8);
        HandArmIK::Result solved;const HandArmIK::Chain chain={reach.shoulder,.34*reach.lengthScale,.28*reach.lengthScale,{1,0,0},bend};
        Check(HandArmIK::Solve(chain,target,bend,solved));Check(!solved.reachClamped);
        StretchDeltas d;Check(BuildStretch(source,reach.shoulder,solved,d));
        Check(Length(Subtract(Point(d.scaled.lower,source.wrist),target))<1e-5);
        Check(Length(Subtract(Point(d.scaled.upper,source.elbow),solved.elbow))<1e-5);
        Check(std::fabs(Length(Subtract(solved.elbow,reach.shoulder))-.34*reach.lengthScale)<1e-8);
        Check(std::fabs(Length(Subtract(solved.wrist,solved.elbow))-.28*reach.lengthScale)<1e-8);
        if(distance<=.62&&distance>=.06)Check(reach.lengthScale==1);
    }
    for(unsigned axis=0;axis<3;++axis)for(unsigned i=0;i<=720;++i){
        const double angle=i*std::acos(-1.0)/360;float zero[3]={};
        const float sine=float(std::sin(angle/2));
        HandFingerPose::Quaternion q={axis==0?sine:0,axis==1?sine:0,axis==2?sine:0,float(std::cos(angle/2))};
        const auto pose=HandFingerPose::Transform(q,zero);
        double first,continuous,previous=.7;bool held,held2;
        Check(ContinuousTwist(pose,{1,0,0},nullptr,first,held));Check(std::isfinite(first));
        Check(ContinuousTwist(pose,{1,0,0},&previous,continuous,held2));Check(std::isfinite(continuous));
        if(held){Check(first==0);Check(held2&&continuous==previous);}
    }
    double unchanged=.12;bool held=false;auto invalid=body;invalid.m[0]=std::numeric_limits<float>::quiet_NaN();
    Check(!ContinuousTwist(invalid,{1,0,0},nullptr,unchanged,held));Check(unchanged==.12);
    // Stateful repeated turns used to accumulate 2*pi per revolution. Because
    // sleeve bones apply fractions of that angle, identical wrist poses then
    // produced different sleeve matrices. Exercise both signs and refresh rates.
    const double pi=SleeveHalfTurn;
    for(double hz:{60.,72.,90.,120.,144.})for(double sign:{-1.,1.}){
        const double dt=1/hz;SleeveTwist previous;
        for(unsigned frame=0;frame<unsigned(hz*8);++frame){
            const double rotation=sign*frame*dt*pi;
            Affine pose;Check(TwistAtPivot({1,0,0},{},rotation,pose));
            SleeveTwist next;bool fallback;
            Check(BoundedSleeveTwist(pose,{1,0,0},&previous,dt,next,fallback));
            Check(!fallback&&std::fabs(next.angle)<=SleeveTwistLimit&&std::fabs(next.input)<2*pi);
            Check(std::fabs(next.angle-previous.angle)<=4*pi*dt+1e-12);previous=next;
        }
        for(unsigned frame=0;frame<unsigned(hz);++frame){
            SleeveTwist next;bool fallback;Check(BoundedSleeveTwist(body,{1,0,0},&previous,dt,next,fallback));previous=next;
        }
        Check(std::fabs(previous.angle)<1e-7&&std::fabs(previous.input)<1e-7);
        // Normal motion below the sleeve speed limit remains exact.
        Affine pose;Check(TwistAtPivot({1,0,0},{},.01,pose));SleeveTwist next;bool fallback;
        Check(BoundedSleeveTwist(pose,{1,0,0},&previous,dt,next,fallback));Check(std::fabs(next.angle-.01)<1e-6);
        const Affine swing={{1,0,0,0,0,-1,0,0,0,0,-1,0}};
        Check(BoundedSleeveTwist(swing,{0,1,0},&next,dt,previous,fallback));
        Check(fallback&&previous.input==next.input&&previous.angle==next.angle);

        // This is the wrist reversal seen on the Prologue cuff. Traverse the
        // half-turn in each direction and return to the same ordinary pose.
        bool started=false;
        for(int i=140;i<=270;++i){
            const int degrees=i<=205?i:410-i;
            Check(TwistAtPivot({1,0,0},{},sign*degrees*pi/180,pose));
            Check(BoundedSleeveTwist(pose,{1,0,0},started?&previous:nullptr,dt,next,fallback));
            Check(!fallback&&std::fabs(next.input-sign*degrees*pi/180)<1e-6);
            if(started){
                const double direction=i<=205?sign:-sign;
                Check(direction*(next.angle-previous.angle)>0);
            }
            previous=next;started=true;
        }
        Check(std::fabs(previous.angle-sign*140*pi/180)<1e-6);
    }
    SleeveTwist untouched{.12,.12};
    Check(!BoundedSleeveTwist(invalid,{1,0,0},nullptr,.01,untouched,held));Check(untouched.angle==.12);
    Check(!BoundedSleeveTwist(body,{1,0,0},nullptr,-.01,untouched,held));Check(untouched.angle==.12);
    const SleeveTwist wound{4*pi,4*pi};
    Check(!BoundedSleeveTwist(body,{1,0,0},&wound,.01,untouched,held));Check(untouched.angle==.12);
    Vector pole={1,2,3};Check(!StablePole({}, {},body,pole));Check(pole.x==1&&pole.y==2&&pole.z==3);
    const auto fit=HandArmFit::Default();Check(fit.height==-.111468792f&&fit.depth==-.200684905f);
    std::printf("PASS %u visible reach/twist/default checks\n",checks);
}
