#include "../ThirdParty/3Dmigoto/DirectX11/WorldContact.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace WorldContact;
static unsigned checks=0;
static void Require(bool condition,const char* message){++checks;if(!condition){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
static bool Near(float a,float b,float epsilon=1.e-4f){return std::fabs(a-b)<epsilon;}
struct Plane {Vec normal;float distance;};
struct Planes {
    Plane planes[3];unsigned count=1,calls=0;bool fail=false;
    bool operator()(const WorldCollisionQuery::Transform& pose,const Proxy& proxy,Vec direction,
        float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked){
        ++calls;if(fail)return false;blocked=false;float closest=distance+1;
        const auto& q=pose.q;
        const Vec axis={1-2*(q[1]*q[1]+q[2]*q[2]),2*(q[0]*q[1]+q[2]*q[3]),2*(q[0]*q[2]-q[1]*q[3])};
        for(unsigned i=0;i<count;++i){const auto& p=planes[i];
            const float extent=proxy.geometry.radius+proxy.geometry.halfHeight*std::fabs(Dot(axis,p.normal))+inflation;
            const float separation=Dot(pose.p,p.normal)-p.distance-extent;
            const float approach=-Dot(direction,p.normal);
            const float travel=separation<0?separation:approach>1.e-7f?separation/approach:distance+1;
            if(travel<=distance&&travel<closest){closest=travel;blocked=true;
                hit.distance=travel;hit.normal=p.normal;hit.actor=this;hit.shape=this;}
        }return true;
    }
};
static Affine At(float x,float y,float z,float angle=0){
    const Quaternion q={0,0,std::sin(angle*.5f),std::cos(angle*.5f)};
    const float p[]={x,y,z};return HandFingerPose::Transform(q,p);
}
int main(){
    Proxy sphere;sphere.geometry.radius=.05f;
    unsigned ambiguousCalls=0;
    auto coincident=[&](const WorldCollisionQuery::Transform& pose,const Proxy&,Vec direction,
        float distance,float,WorldCollisionQuery::Hit& hit,bool& blocked)->WorldCollisionQuery::Answer{
        ++ambiguousCalls;const float length=Length(pose.p),radius=.3f;blocked=false;
        if(length<radius){
            hit.distance=length-radius;blocked=true;
            if(length==0)return {false,true};
            hit.normal=Mul(pose.p,1/length);return true;
        }
        const float approach=-Dot(pose.p,direction),disc=approach*approach-length*length+radius*radius;
        if(disc>=0&&approach>=0){const float travel=approach-std::sqrt(disc);
            if(travel<=distance){blocked=true;hit.distance=travel;hit.normal=Mul(Add(pose.p,Mul(direction,travel)),1/radius);}}
        return true;
    };
    auto degenerate=Resolve(At(0,0,0),At(0,0,0),&sphere,1,coincident);
    Require(degenerate.valid&&degenerate.contact&&Length(Position(degenerate.pose))>=.3f,"coincident MTD recovery validates the original capsule");
    Require(degenerate.queries==ambiguousCalls&&ambiguousCalls<=32,"all recovery probes consume the shared query budget");
    Limits tiny;tiny.queries=2;
    degenerate=Resolve(At(0,0,0),At(0,0,0),&sphere,1,coincident,tiny);
    Require(!degenerate.valid&&degenerate.queries==2,"exhaustion during initial recovery never publishes an unchecked pose");
    auto unresolved=[](const WorldCollisionQuery::Transform&,const Proxy&,Vec,float,float,
        WorldCollisionQuery::Hit&,bool&)->WorldCollisionQuery::Answer{return {false,true};};
    degenerate=Resolve(At(0,0,0),At(0,0,0),&sphere,1,unresolved);
    Require(!degenerate.valid&&degenerate.queries==7,"ambiguous recovery remains bounded when every probe fails");
    Planes world;world.planes[0]={{1,0,0},0};
    auto start=At(1,0,0),desired=At(2,.2f,.3f,.7f);
    auto result=Resolve(start,desired,&sphere,1,world);
    Require(result.valid&&!result.contact,"clear movement");
    Require(!std::memcmp(result.pose.m,desired.m,sizeof(desired.m)),"clear pose remains byte exact");
    result=Resolve(start,At(-1,0,0),&sphere,1,world);
    Require(result.valid&&result.contact&&Near(result.pose.m[3],.052f),"translation stops outside wall");
    result=Resolve(start,At(-100,3,0),&sphere,1,world);
    Require(result.valid&&result.contact&&Near(result.pose.m[3],.052f,2.e-4f)&&Near(result.pose.m[7],3),"fast travel cannot tunnel and slides");
    result=Resolve(At(.03f,0,0),At(.03f,0,0),&sphere,1,world);
    Require(result.valid&&result.contact&&result.pose.m[3]>=.05f,"starting overlap recovers");
    world.count=2;world.planes[1]={{0,1,0},0};
    result=Resolve(At(1,1,0),At(-1,-2,4),&sphere,1,world);
    Require(result.valid&&result.pose.m[3]>=.05f&&result.pose.m[7]>=.05f,"corner stays outside both planes");
    Require(Near(result.pose.m[11],4),"corner retains free-axis translation");
    world.count=1;
    Proxy longShape;longShape.geometry.radius=.02f;longShape.geometry.halfHeight=.45f;
    // Endpoints are clear while the intermediate rotation crosses the wall.
    const float pi=3.14159265358979323846f;
    start=At(.2f,0,0,pi*.5f);desired=At(.2f,0,0,pi*1.5f);
    result=Resolve(start,desired,&longShape,1,world);
    Require(result.valid&&result.contact,"rotation arc blocked despite clear endpoints");
    Require(RotationAngle(start,result.pose)<pi*.5f,"rotation stops before crossing wall");
    Require(result.queries<=32,"rotation query cap");
    Require(HandFingerPose::Rigid(result.pose),"contact pose stays rigid");
    // Native regression: an inflated starting overlap reports distance zero
    // and -sweepDirection, even while the actual capsules are clear. With
    // three knife/hand proxies this previously starved withdrawal for seconds.
    Proxy withdrawing[3]={longShape,longShape,longShape};
    for(auto& p:withdrawing)p.geometry.radius=.05f;
    auto nativeInflation=[&](const WorldCollisionQuery::Transform& pose,const Proxy& p,Vec direction,
        float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked){
        if(!world(pose,p,direction,distance,inflation,hit,blocked))return false;
        if(inflation>0&&blocked&&hit.distance<0){hit.distance=0;hit.normal=Mul(direction,-1);}
        return true;
    };
    start=At(.052f,0,0,pi*.5f);
    const float withdrawalPosition[]={.352f,0,0};
    auto spin=HandFingerPose::Transform({std::sin(.6f),0,0,std::cos(.6f)},withdrawalPosition);
    auto turn=At(0,0,0,pi*.5f);desired=Product(turn,spin);desired.m[3]=.352f;desired.m[7]=0;
    result=Resolve(start,desired,withdrawing,3,nativeInflation);
    Require(result.valid&&!result.budgetLimited,"rotating withdrawal does not starve its query budget");
    Require(!std::memcmp(result.pose.m,desired.m,sizeof(desired.m)),"clear rotating withdrawal reaches the exact requested pose in one frame");
    Require(result.queries<=32,"rotating withdrawal retains the shared query cap");
    Limits budget;budget.queries=2;
    result=Resolve(start,desired,&longShape,1,world,budget);
    Require(result.valid&&result.budgetLimited&&result.queries==2,"exhaustion retains checked pose");
    world.fail=true;result=Resolve(start,desired,&sphere,1,world);
    Require(!result.valid,"native failure never claims resolved contact");world.fail=false;
    auto invalid=start;invalid.m[0]=invalid.m[4]=invalid.m[8]=0.f;
    result=Resolve(invalid,desired,&sphere,1,world);Require(!result.valid,"invalid input rejected");
    result=Resolve(At(-2,0,0),At(-2,0,0),&sphere,1,world);Require(!result.valid,"unbounded recovery rejected");
    for(unsigned axis=0;axis<3;++axis){
        const Vec lo={-.1f,-.2f,-.3f};Vec hi={.1f,.2f,.3f};
        if(axis==0)hi.x=1;if(axis==1)hi.y=1;if(axis==2)hi.z=1;
        Proxy fit;Require(FromBounds(lo,hi,fit),"measured bounds fit");
        Require(HandFingerPose::Rigid(fit.local),"fit rotation is proper rigid");
        const Vec centre=Position(fit.local),v={fit.local.m[0],fit.local.m[4],fit.local.m[8]};
        for(unsigned corner=0;corner<8;++corner){
            const Vec p={corner&1?hi.x:lo.x,corner&2?hi.y:lo.y,corner&4?hi.z:lo.z};
            const Vec d=Sub(p,centre);const float t=(std::max)(-fit.geometry.halfHeight,(std::min)(fit.geometry.halfHeight,Dot(d,v)));
            Require(Length(Sub(d,Mul(v,t)))<=fit.geometry.radius+1.e-6f,"capsule encloses box corner");
        }
    }
    // Independent dense arc controls: no published capsule may penetrate the
    // analytic plane, including combined large rotations/translations.
    for(unsigned i=0;i<400;++i){
        const float a=float(i)*.071f,b=float(i)*.053f;
        start=At(.7f,.3f,0,a);desired=At(.1f+float(i%11)*.07f,.4f,0,b);
        world.calls=0;result=Resolve(start,desired,&longShape,1,world);
        Require(result.valid,"bounded arc solve valid");
        const float extent=.02f+.45f*std::fabs(result.pose.m[0]);
        if(result.pose.m[3]<extent-1.e-5f)std::fprintf(stderr,"arc=%u x=%.9f extent=%.9f queries=%u budget=%d angle=%.9f\n",i,result.pose.m[3],extent,result.queries,result.budgetLimited,RotationAngle(start,result.pose));
        Require(result.pose.m[3]>=extent-1.e-5f,"published capsule clear of plane");
        Require(result.queries==world.calls&&result.queries<=32,"oracle calls accounted exactly");
    }
    std::printf("PASS: world contact %u checks\n",checks);return 0;
}
