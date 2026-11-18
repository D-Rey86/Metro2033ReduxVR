#include "../ThirdParty/3Dmigoto/DirectX11/WorldCollisionRig.h"
#include <cstdio>
#include <cstdlib>
using namespace WorldCollisionRig;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"rig check %u failed\n",checks);std::exit(1);}}
int main(){
    unsigned calls=0;bool failed=false;
    auto clear=[&](const WorldCollisionQuery::Transform&,const Proxy&,Vec,float,float,WorldCollisionQuery::Hit&,bool& blocked){
        ++calls;blocked=false;return !failed;
    };
    Identity key;key.scene=1;key.controller=2;key.geometry=3;key.generation=4;key.epoch=5;key.device=6;key.scale=1;
    History history;auto desired=HandFingerPose::Identity();Proxy proxy;proxy.geometry.radius=.05f;
    Check(history.Solve(7,key,desired,&proxy,1,clear,Limits{}));Check(calls==1&&!history.changed);
    Check(history.Solve(7,key,desired,&proxy,1,clear,Limits{}));Check(calls==1);
    desired.m[3]=1;Check(history.Solve(8,key,desired,&proxy,1,clear,Limits{}));Check(calls==3&&!history.changed);
    Check(std::memcmp(history.pose.m,desired.m,48)==0);
    Vec point={1,2,3},original=point;
    Check(!history.ContactPoint(8,key,point));Check(std::memcmp(&point,&original,sizeof(point))==0);
    history.changed=true;
    const float shift[]={-.75f,.04f,.02f};
    history.correction=HandFingerPose::Transform({0,.38268343f,0,.92387953f},shift);
    Check(!history.ContactPoint(9,key,point));Check(std::memcmp(&point,&original,sizeof(point))==0);
    auto other=key;++other.recenter;Check(!history.ContactPoint(8,other,point));
    Check(history.ContactPoint(8,key,point));
    Check(Length(Sub(point,Point(history.correction,original)))<.000001f);
    // Applying the world correction to a local bolt point must agree with
    // transforming that point by the corrected gun, including rotation.
    const Vec bolt={-.31f,.02f,.07f};point=Point(desired,bolt);
    Check(history.ContactPoint(8,key,point));
    Check(Length(Sub(point,Point(Product(history.correction,desired),bolt)))<.000001f);
    point={NAN,2,3};Check(!history.ContactPoint(8,key,point));
    history.changed=false;
    failed=true;Check(!history.Solve(9,key,desired,&proxy,1,clear,Limits{}));Check(!history.valid);
    failed=false;++key.scene;Check(history.Solve(10,key,desired,&proxy,1,clear,Limits{}));Check(!history.changed);
    // Several supplementary mesh parts can make each cast cost more than one
    // query. A blocked turn must not permanently starve sliding along a wall.
    History rubbing;rubbing.valid=true;rubbing.identity=key;rubbing.frame=20;
    rubbing.pose=HandFingerPose::Identity();rubbing.pose.m[3]=.052f;
    const float blockedPosition[]={-.15f,.6f,0};
    auto rubbingTarget=HandFingerPose::Transform({0,0,std::sin(.6f),std::cos(.6f)},blockedPosition);
    auto expensiveWall=[&](const WorldCollisionQuery::Transform& p,const Proxy& shape,Vec direction,
        float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked){
        const float separation=p.p.x-shape.geometry.radius-inflation;
        const float along=direction.x<0?separation/-direction.x:distance+1;
        blocked=separation<0||along<=distance;
        if(blocked){hit.normal={1,0,0};hit.distance=separation<0?separation:along;}
        return WorldCollisionQuery::Answer(true,false,4);
    };
    Limits freeHand;freeHand.freeHandSliding=true;
    const auto firstSlide=Resolve(rubbing.pose,rubbingTarget,&proxy,1,expensiveWall,freeHand);
    Check(firstSlide.valid&&firstSlide.pose.m[3]>=.05f-1.e-6f&&firstSlide.pose.m[7]>.59f
        &&firstSlide.queries<=freeHand.queries);
    for(unsigned frame=21;frame<33;++frame){
        Check(rubbing.Solve(frame,key,rubbingTarget,&proxy,1,expensiveWall,Limits{}));
        Check(rubbing.queries<=32&&rubbing.pose.m[3]>=.05f-1.e-6f);
    }
    Check(rubbing.pose.m[7]>.59f);
    rubbingTarget.m[3]=.5f;
    for(unsigned frame=33;frame<45;++frame)
        Check(rubbing.Solve(frame,key,rubbingTarget,&proxy,1,expensiveWall,Limits{}));
    Check(std::memcmp(rubbing.pose.m,rubbingTarget.m,48)==0);
    // A central knuckle envelope sets the radius while the narrower
    // fingertip and wrist envelopes fit inside the end caps.
    const Vec points[]={{-.12f,-.01f,0},{-.12f,.01f,0},{.15f,-.01f,0},{.15f,.01f,0},
        {0,-.04f,0},{0,.04f,0},{0,0,-.035f},{0,0,.035f}};
    Proxy enclosing,tight;
    const Vec lo={-.12f,-.04f,-.035f},hi={.15f,.04f,.035f};
    Check(FromBounds(lo,hi,enclosing)&&FitCapsule(points,8,lo,hi,tight));
    Check(tight.geometry.radius<enclosing.geometry.radius-.01f);
    Check(tight.geometry.radius+tight.geometry.halfHeight<enclosing.geometry.radius+enclosing.geometry.halfHeight-.04f);
    for(const auto p:points){
        const auto q=Sub(p,Position(tight.local));
        const float ax=(std::max)(-tight.geometry.halfHeight,(std::min)(q.x,tight.geometry.halfHeight));
        Check(Length(Sub(q,{ax,0,0}))<=tight.geometry.radius+1.e-6f);
    }
    Proxy box;
    const Vec fixtureLow={.075f,-.224f,.115f},fixtureHigh={.269f,-.035f,1.056f},palm={.13f,-.16f,.42f};
    Check(BoxBounds(fixtureLow,fixtureHigh,palm,1.5f,true,box)&&box.useBox);
    const auto center=Position(box.local);
    Check(std::fabs(center.z+box.box.half.z-(fixtureHigh.z-palm.z)*1.5f)<1.e-6f);
    Check(std::fabs(center.x-box.box.half.x+(fixtureHigh.x-palm.x)*1.5f)<1.e-6f);
    Check(std::fabs(center.x+box.box.half.x+(fixtureLow.x-palm.x)*1.5f)<1.e-6f);
    // A native zero-depth contact has a direction-dependent fallback normal.
    // Withdrawing from the triangle must clear the box without using that normal.
    auto boxOrigin=HandFingerPose::Identity(),boxTarget=boxOrigin;
    boxOrigin.m[7]=box.box.half.y-center.y;
    boxTarget.m[7]=boxOrigin.m[7]+.3f;
    auto zeroDepth=[&](const WorldCollisionQuery::Transform& p,const Proxy& shape,Vec direction,
        float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked){
        const float clearance=p.p.y-shape.box.half.y-inflation;
        blocked=clearance<.0005f||(direction.y<0&&clearance<=-direction.y*distance);
        if(blocked){hit.distance=0;hit.normal=Mul(direction,-1);}
        return WorldCollisionQuery::Answer(true);
    };
    const auto withdrawn=Resolve(boxOrigin,boxTarget,&box,1,zeroDepth,Limits{});
    Check(withdrawn.valid&&withdrawn.queries<=4
        &&std::memcmp(withdrawn.pose.m,boxTarget.m,sizeof(boxTarget.m))==0);
    const float eye[]={-.0315f,.002f,-.001f};
    for(unsigned i=0;i<101;++i){
        const float theta=i*.041f;const float position[]={123.4f,-4.5f,7.8f};
        const auto view=HandFingerPose::Transform({0,std::sin(theta*.5f),0,std::cos(theta*.5f)},position);
        Affine worldFromHead;Check(WorldFromHeadChart(view.m,eye,worldFromHead));
        Affine head=HandFingerPose::Identity();head.m[3]=.2f;head.m[7]=.3f;head.m[11]=.4f;
        const auto world=Product(worldFromHead,head),inEye=Product(view,world);
        Check(std::fabs(inEye.m[3]-(head.m[3]-eye[0]))<.00003f);
        Check(std::fabs(inEye.m[7]-(head.m[7]-eye[1]))<.00003f);
        Check(std::fabs(inEye.m[11]-(head.m[11]-eye[2]))<.00003f);
        Affine correction=HandFingerPose::Identity();correction.m[3]=-.4f;correction.m[7]=.02f;
        Affine inHead;Check(HeadCorrection(worldFromHead,correction,inHead));
        const auto viaHead=Product(worldFromHead,Product(inHead,head)),viaWorld=Product(correction,world);
        for(unsigned n=0;n<12;++n)Check(std::fabs(viaHead.m[n]-viaWorld.m[n])<.00005f);
        Affine scaled=head;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)scaled.m[r*4+c]*=1.3f;
        Affine root;const Vec anchor={.8f,-.2f,.1f};Check(Root(scaled,anchor,1.3f,root));
        const auto p=Point(scaled,anchor);Check(Length(Sub(p,Position(root)))==0);
    }
    std::printf("World collision rig: %u checks passed\n",checks);
}
