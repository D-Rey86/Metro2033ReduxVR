#include "../ThirdParty/3Dmigoto/DirectX11/WorldStaticContact.h"
#include <cstdio>
#include <cstdlib>
using namespace WorldStaticContact;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"static geometry check %u failed\n",checks);std::exit(1);}}
int main(){
    // Shipped lower-crate instance, independently decoded from level.bin.
    const float matrix[]={.9542028308f,-.000237832f,-.2991602719f,0,
        .2991600335f,.0020733553f,.9542004466f,0,.0003933262f,-.9999976158f,.0020495513f,0,
        414.87185669f,1.5714429617f,-2.0563316345f,1};
    WorldCollisionQuery::Transform pose;float scales[3];Check(MeshPose(matrix,pose,scales));
    Check(Length(Sub(pose.p,{414.87185669f,1.5714429617f,-2.0563316345f}))==0);
    const Vec lo={-.787735343f,0,-.533913016f},hi={.787735343f,.753666639f,.517669618f};
    const auto world=TransformBounds(matrix,lo,hi);Check(world.valid);
    Check(world.low.x>414&&world.high.x<416&&world.low.y>1&&world.high.y<2.2f);
    // Native pose and PxMeshScale must reproduce the authored transform for
    // arbitrary positive nonuniform scales, including a nearly vertical crate.
    for(unsigned n=0;n<101;++n){float m[16];std::memcpy(m,matrix,sizeof(m));
        for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)m[c*4+r]*=(c+1)*(.5f+n*.01f);
        Check(MeshPose(m,pose,scales));
        const float qpos[]={pose.p.x,pose.p.y,pose.p.z};const auto rigid=HandFingerPose::Transform({pose.q[0],pose.q[1],pose.q[2],pose.q[3]},qpos);
        const Vec v={.37f,-.21f,.43f};const auto actual=Point(rigid,{v.x*scales[0],v.y*scales[1],v.z*scales[2]});
        const Vec expected={m[0]*v.x+m[4]*v.y+m[8]*v.z+m[12],m[1]*v.x+m[5]*v.y+m[9]*v.z+m[13],m[2]*v.x+m[6]*v.y+m[10]*v.z+m[14]};
        Check(Length(Sub(actual,expected))<.0001f);
        const auto bounds=TransformBounds(m,lo,hi);Check(bounds.valid&&bounds.Contains(bounds));
    }
    float invalid[16];std::memcpy(invalid,matrix,sizeof(invalid));invalid[0]*=-1;invalid[1]*=-1;invalid[2]*=-1;
    Check(!MeshPose(invalid,pose,scales));std::memcpy(invalid,matrix,sizeof(invalid));invalid[4]+=.2f;Check(!MeshPose(invalid,pose,scales));
    std::memcpy(invalid,matrix,sizeof(invalid));invalid[0]=NAN;Check(!MeshPose(invalid,pose,scales));
    std::memcpy(invalid,matrix,sizeof(invalid));invalid[0]=invalid[1]=invalid[2]=0;Check(!MeshPose(invalid,pose,scales));
    WorldCollisionQuery::Capsule capsule;capsule.radius=.1f;capsule.halfHeight=.5f;
    for(unsigned n=0;n<100;++n){const float a=n*.073f;pose.q[0]=pose.q[2]=0;pose.q[1]=std::sin(a*.5f);pose.q[3]=std::cos(a*.5f);pose.p={1,2,3};
        const auto bounds=SweepBounds(pose,capsule,{0,0,1},2,.03f);
        const Vec axis={std::cos(a),0,-std::sin(a)};
        for(float t:{0.f,.37f,1.f})for(float sign:{-1.f,1.f}){Bounds sample;sample.Include(Add(Add(pose.p,Mul(axis,sign*.5f)),{0,0,2*t}),.13f);Bounds tolerant=bounds;tolerant.Include(Sub(bounds.low,{.000001f,.000001f,.000001f}));tolerant.Include(Add(bounds.high,{.000001f,.000001f,.000001f}));Check(tolerant.Contains(sample));}
    }
    WorldCollisionQuery::Box box;box.half={.08f,.12f,.47f};
    const float angle=.622f;
    pose.q[0]=pose.q[2]=0;pose.q[1]=std::sin(.5f*angle);pose.q[3]=std::cos(.5f*angle);pose.p={1,2,3};
    const auto sweptBox=SweepBounds(pose,box,{0,0,1},2,.03f);
    const float extentX=.03f+std::cos(angle)*box.half.x+std::sin(angle)*box.half.z;
    const float extentZ=.03f+std::sin(angle)*box.half.x+std::cos(angle)*box.half.z;
    Check(std::fabs(sweptBox.low.x-(1-extentX))<1.e-6f);
    Check(std::fabs(sweptBox.high.z-(5+extentZ))<1.e-6f);
    WorldCollisionQuery::Hit hit,candidate;bool blocked=false;candidate.normal={0,1,0};candidate.distance=.4f;
    Bounds wide,small,other;wide.Include({0,0,0},100);small.Include({0,0,0},3);other.Include({105,0,0},1);
    const auto retry=RefreshBounds(wide,small,false,0);Check(retry.Contains(small)&&retry.high.x-retry.low.x==6);
    const auto next=RefreshBounds(wide,small,false,1);Check(next.high.x-next.low.x==8);
    const auto expanded=RefreshBounds(small,other,true,1);Check(expanded.Contains(small)&&expanded.Contains(other));
    const auto margin=RefreshBounds(Bounds{},small,false,1);Check(margin.low.x==-4&&margin.high.x==4);
    Bounds previous=margin;
    for(unsigned n=0;n<101;++n){Bounds demand;demand.Include({float(n),0,0},3);
        const auto current=RefreshBounds(previous,demand,false,1);Check(current.Contains(demand));
        Check(current.high.x-current.low.x==8);previous=current;
    }
    Check(Select(candidate,hit,blocked)&&blocked&&hit.distance==.4f);candidate.distance=.7f;Check(Select(candidate,hit,blocked)&&hit.distance==.4f);
    candidate.distance=-.02f;Check(Select(candidate,hit,blocked)&&hit.distance==-.02f);candidate.distance=-.1f;Check(Select(candidate,hit,blocked)&&hit.distance==-.1f);
    candidate.normal={NAN,0,0};Check(!Select(candidate,hit,blocked));
    // An aggregate scene+mesh oracle accounts native calls, not logical casts.
    Proxy proxy;proxy.geometry.radius=.05f;unsigned calls=0;
    auto oracle=[&](const WorldCollisionQuery::Transform&,const Proxy&,Vec,float,float,WorldCollisionQuery::Hit&,bool& b){
        b=false;++calls;return WorldCollisionQuery::Answer(true,false,3);
    };
    auto initial=HandFingerPose::Identity(),desired=initial;desired.m[3]=1;Limits limits;limits.queries=6;
    auto result=Resolve(initial,desired,&proxy,1,oracle,limits);Check(result.valid&&result.queries==6&&calls==2);
    calls=0;auto exhausted=[&](const WorldCollisionQuery::Transform&,const Proxy&,Vec,float,float,WorldCollisionQuery::Hit&,bool& b){
        b=false;return ++calls==1?WorldCollisionQuery::Answer(true,false,3):WorldCollisionQuery::Answer(false,false,2,true);
    };
    result=Resolve(initial,desired,&proxy,1,exhausted,limits);Check(result.valid&&result.budgetLimited&&result.queries==5);
    Check(std::memcmp(result.pose.m,initial.m,sizeof(initial.m))==0);
    std::printf("World static contact: %u checks passed\n",checks);
}
