#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include "../ThirdParty/3Dmigoto/DirectX11/NextGenConvexContact.h"
#include "../ThirdParty/3Dmigoto/DirectX11/WorldContact.h"
static unsigned checks=0;
static void Require(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
int main(){
    using namespace WorldContact;
    WorldCollisionQuery::Capsule capsule;capsule.radius=.2f;
    WorldCollisionQuery::Transform pose;
    WorldCollisionQuery::Hit hit;hit.actor=reinterpret_cast<void*>(0x1234);hit.shape=reinterpret_cast<void*>(0x5678);
    hit.face=23;hit.flags=7;hit.position={2,3,4};hit.distance=0;hit.normal={-1,0,0};
    const auto original=hit;unsigned calls=0;
    auto measured=[&](Vec& n,float& d){++calls;n={1,0,0};d=.0057f;return true;};
    NextGenConvexContact::Query one(capsule,pose,1);
    Require(!one.Refine(hit,measured)&&calls==0,"no MTD work beyond remaining solve budget");
    Require(!std::memcmp(&hit,&original,sizeof(hit)),"budget rejection is atomic");
    const auto exhausted=one.Complete(WorldCollisionQuery::Answer(true));
    Require(!exhausted.valid&&exhausted.budgetLimited&&exhausted.cost==1,"budget exhaustion retains exact cost");
    NextGenConvexContact::Query query(capsule,pose,3);
    Require(query.Refine(hit,measured)&&calls==1,"measured native penetration admitted");
    Require(hit.distance==-.0057f&&hit.normal.x==1,"signed MTD replaces unusable initial hit");
    auto expected=original;expected.distance=-.0057f;expected.normal={1,0,0};
    Require(!std::memcmp(&hit,&expected,sizeof(hit)),"all native ownership metadata retained");
    Require(query.Complete(WorldCollisionQuery::Answer(true,false,1)).cost==2,"native MTD counts as one physics calculation");
    Require(!query.Refine(hit,measured)&&calls==1,"ordinary signed hits use existing result");
    for(unsigned bad=0;bad<6;++bad){
        NextGenConvexContact::Query invalid(capsule,pose,2);hit=original;
        auto rejected=[&](Vec& n,float& d){n={1,0,0};d=.01f;
            if(bad==0)return false;if(bad==1)d=0;if(bad==2)d=-1;
            if(bad==3)d=std::numeric_limits<float>::infinity();if(bad==4)n.x=2;
            if(bad==5)n.z=std::numeric_limits<float>::quiet_NaN();return true;};
        Require(!invalid.Refine(hit,rejected)&&!std::memcmp(&hit,&original,sizeof(hit)),"invalid native result cannot partially change a hit");
        Require(invalid.extra==1,"failed native calculation still consumes budget");
    }
    // Independent analytic sphere/box-face oracle. Rotate the whole fixture so
    // recovery cannot accidentally assume the world's X axis. The sphere stays
    // strictly inside the other two face extents of the finite convex box.
    for(unsigned rotation=0;rotation<40;++rotation){
        const float angle=rotation*.157f;const Vec normal={std::cos(angle),0,std::sin(angle)};
        Proxy proxy;proxy.geometry=capsule;
        Affine initial=HandFingerPose::Identity(),target=initial;
        Translate(initial,Mul(normal,.195f));Translate(target,Mul(normal,.6f));
        auto run=[&](bool corrected){
            auto oracle=[&](const WorldCollisionQuery::Transform& p,const Proxy& shape,Vec direction,float distance,float,
                WorldCollisionQuery::Hit& h,bool& blocked){
                const float separation=Dot(p.p,normal)-shape.geometry.radius;
                WorldCollisionQuery::Answer answer(true);blocked=false;
                if(separation<0){
                    // Captured failure contract: an initial hit supplies no
                    // usable MTD despite the native penetration API knowing it.
                    blocked=true;h.distance=0;h.normal=Mul(direction,-1);
                    if(corrected){NextGenConvexContact::Query q(shape.geometry,p,32);
                        auto native=[&](Vec& n,float& depth){n=normal;depth=-separation;return true;};
                        q.Refine(h,native);answer=q.Complete(answer);}
                }else if(Dot(direction,normal)<0){
                    const float travel=separation/-Dot(direction,normal);
                    if(travel<=distance){blocked=true;h.distance=travel;h.normal=normal;}
                }
                return answer;
            };
            return Resolve(initial,target,&proxy,1,oracle);
        };
        const auto broken=run(false),corrected=run(true);
        Require(broken.valid&&!std::memcmp(broken.pose.m,initial.m,sizeof(initial.m)),"zero MTD reproduces trapped withdrawal");
        Require(corrected.valid&&!std::memcmp(corrected.pose.m,target.m,sizeof(target.m)),"native MTD recovery releases to exact clear target");
        Require(corrected.queries<=5&&!corrected.budgetLimited,"recovery stays inside shared native query budget");
    }
    std::printf("PASS: NextGen convex MTD, atomic native metadata, budget and rotated withdrawal (%u checks)\n",checks);
}
