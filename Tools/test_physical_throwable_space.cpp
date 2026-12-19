#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableSpace.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableHandFrame.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HeadAimedThrowableSpace.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace PhysicalThrowables;
using namespace NativeVisualReplay;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"throwable space check %u failed\n",checks);std::exit(1);}}
static void close(const float* a,const float* b,unsigned count,float epsilon=.00008f){
    for(unsigned i=0;i<count;++i)check(std::abs(a[i]-b[i])<epsilon);
}
static void view(float yaw,float pitch,const float camera[3],const float eye[3],float out[12]){
    // Independent analytic world -> eye reference, including pitch and yaw.
    const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
    const float rotation[9]={cy,0,-sy,sp*sy,cp,sp*cy,cp*sy,-sp,cp*cy};
    for(unsigned r=0;r<3;++r){
        for(unsigned c=0;c<3;++c)out[r*4+c]=rotation[r*3+c];
        out[r*4+3]=-eye[r];
        for(unsigned c=0;c<3;++c)out[r*4+3]-=rotation[r*3+c]*camera[c];
    }
}
int main(){
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    {
        float hand[12];std::memcpy(hand,identity,48);ReflectLocalX(hand);
        const float eye[3]={};
        HandFrame frame;check(frame.Store(hand,identity,identity,identity,eye,1,100,3,2,7,11,identity));
        float item[12];std::memcpy(item,identity,48);item[3]=.16f;item[11]=.08f;
        float rendered[12],native[16],physical[3];
        check(frame.ItemFromReference(item,rendered,native,physical));
        check(ReversesWinding(rendered)&&RigidNativePose(native));
        check(std::abs(rendered[3]+.16f)<1e-6f&&std::abs(native[12]+.16f)<1e-6f);
        check(std::abs(rendered[11]-.08f)<1e-6f&&std::abs(native[14]-.08f)<1e-6f);
        check(std::abs(physical[0]+.16f)<1e-6f&&std::abs(physical[2]+.08f)<1e-6f);
    }
    // The visible grip scales with the hand. Native physics keeps a rigid
    // orientation at that very same scaled grip, even for mirrored hands.
    for(float units:{.5f,1.f,2.f})for(float size:{.75f,1.f,1.25f})for(float sign:{-1.f,1.f}){
        const float s=units*size,eye[3]={};
        float parent[12]={sign*s,0,0,.2f,0,s,0,0,0,0,s,.3f};
        const float child[12]={1,0,0,.16f,0,1,0,0,0,0,1,.08f};
        HandFrame frame;
        auto store=[&](float scale){
            return frame.Store(parent,identity,identity,identity,eye,units,100,3,2,7,11,identity,nullptr,scale);
        };
        check(store(s));
        float render[12],native[16],physical[3],tracking[12];
        check(frame.ItemFromReference(child,render,native,physical,tracking));
        const float x=.2f+sign*s*.16f,z=.3f+s*.08f;
        const float expected[3]={x/units,0,-z/units};
        close(physical,expected,3);
        check(std::abs(render[0]-sign*s)<1e-6f&&std::abs(render[3]-x)<1e-6f);
        check(std::abs(native[12]-x)<1e-6f&&std::abs(native[14]-z)<1e-6f&&RigidNativePose(native));
        check(std::abs(tracking[10]+1/units)<1e-6f&&std::abs(tracking[3]-expected[0])<1e-6f);
        check(!store(s*1.1f)&&!store(0)&&!store(-s)&&!store(std::numeric_limits<float>::infinity()));
        parent[1]=.05f*s;
        check(!store(s)&&!frame.valid);
        parent[1]=0;parent[5]*=.95f;
        check(!store(s)&&!frame.valid);
    }
    const float worldItem[12]={0,0,1,-45.11f,1,0,0,2.19f,0,1,0,147.34f};
    const float eyeOffsets[2][3]={{-.032f,.003f,-.002f},{.029f,-.001f,.004f}};
    float expected[16]={};expected[15]=1;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)expected[c*4+r]=worldItem[r*4+c];
    check(RigidNativePose(expected));
    for(unsigned n=0;n<50;++n){
        const float t=float(n),camera[3]={-45.f+.01f*t,2.5f-.013f*t,147.f-.017f*t};
        const float oldCamera[3]={-44.9f,2.7f,147.2f},zero[3]={};
        float oldView[12],oldInverse[12],submitted[12];
        view(-.4f,.28f,oldCamera,zero,oldView);check(MountInverse(oldView,oldInverse));
        MountMultiply(oldView,worldItem,submitted);
        for(unsigned e=0;e<2;++e){
            float newView[12],correction[12],pose[16],eyeItem[12];
            view(.1f*t,-.03f*t,camera,eyeOffsets[e],newView);
            MountMultiply(newView,oldInverse,correction);
            check(SubmittedItemToWorld(newView,correction,submitted,pose));close(pose,expected,16);
            // Independently project native pose through each eye. It must agree
            // with the viewmodel's corrected point, including asymmetric eyes.
            MountMultiply(correction,submitted,eyeItem);
            for(unsigned r=0;r<3;++r){float nativePoint=newView[r*4+3];
                for(unsigned c=0;c<3;++c)nativePoint+=newView[r*4+c]*pose[12+c];
                check(std::abs(nativePoint-eyeItem[r*4+3])<.00008f);
            }
        }
    }
    // Analytic velocity control: head +90deg about Y; world-view +90deg
    // about Z. Translation, eye position and world scale cannot alter speed.
    const float head[12]={0,0,1,.2f,0,1,0,1.7f,-1,0,0,-.4f};
    const float eyeView[12]={0,-1,0,23,1,0,0,-10,0,0,1,54};
    const float velocity[3]={1,2,3},velocityExpected[3]={2,3,-1};
    float actual[3];check(TrackingVelocityToWorld(head,eyeView,1,velocity,actual));close(actual,velocityExpected,3);
    check(TrackingVelocityToWorld(head,eyeView,2,velocity,actual));
    const float doubled[3]={4,6,-2};close(actual,doubled,3);
    float originMoved[12];std::memcpy(originMoved,eyeView,sizeof(originMoved));
    originMoved[3]+=200;originMoved[7]-=50;originMoved[11]+=300;
    check(TrackingVelocityToWorld(head,originMoved,2,velocity,actual));close(actual,doubled,3);
    // Geometric control: physical point displacement through the rendering
    // chart must match mapped velocity. This detects Z, transpose and scale errors.
    const float item[12]={1,0,0,.4f,0,1,0,1.3f,0,0,1,-.6f};
    for(float scale : {.5f,1.f,2.f}){
        float moved[12],p0[12],p1[12],inverseView[12];std::memcpy(moved,item,sizeof(moved));
        for(unsigned r=0;r<3;++r)moved[r*4+3]+=.01f*velocity[r];
        check(TrackingItemToHead(head,item,scale,p0));check(TrackingItemToHead(head,moved,scale,p1));
        check(MountInverse(eyeView,inverseView));check(TrackingVelocityToWorld(head,eyeView,scale,velocity,actual));
        for(unsigned r=0;r<3;++r){float displacement=0;
            for(unsigned c=0;c<3;++c)displacement+=inverseView[r*4+c]*(p1[c*4+3]-p0[c*4+3])*100;
            check(std::abs(displacement-actual[r])<.00005f);
        }
    }
    // Failure preserves outputs and cannot convert a mirrored/scaled basis into
    // a physics pose. This is especially important for stored body display mounts.
    float prior[16],out[16];std::memcpy(prior,expected,sizeof(prior));std::memcpy(out,prior,sizeof(out));
    float bad[12];std::memcpy(bad,identity,sizeof(bad));bad[0]=-1;
    check(!SubmittedItemToWorld(identity,identity,bad,out));close(out,prior,16);
    bad[0]=2;check(!SubmittedItemToWorld(identity,identity,bad,out));close(out,prior,16);
    const float saved[3]={8,9,10};std::memcpy(actual,saved,sizeof(saved));
    check(!TrackingVelocityToWorld(bad,eyeView,1,velocity,actual));close(actual,saved,3);
    check(!TrackingVelocityToWorld(head,bad,1,velocity,actual));close(actual,saved,3);
    for(unsigned i=0;i<12;++i){std::memcpy(bad,identity,sizeof(bad));bad[i]=std::numeric_limits<float>::quiet_NaN();
        check(!SubmittedItemToWorld(bad,identity,identity,out));close(out,prior,16);
        check(!SubmittedItemToWorld(identity,bad,identity,out));close(out,prior,16);
        check(!SubmittedItemToWorld(identity,identity,bad,out));close(out,prior,16);
    }
    check(!SubmittedItemToWorld(nullptr,identity,identity,out));check(!SubmittedItemToWorld(identity,nullptr,identity,out));
    check(!SubmittedItemToWorld(identity,identity,nullptr,out));check(!SubmittedItemToWorld(identity,identity,identity,nullptr));
    check(!TrackingVelocityToWorld(head,eyeView,0,velocity,actual));check(!TrackingVelocityToWorld(head,eyeView,-1,velocity,actual));
    check(!TrackingVelocityToWorld(head,eyeView,1,nullptr,actual));check(!TrackingVelocityToWorld(head,eyeView,1,velocity,nullptr));
    check(!RigidNativePose(nullptr));
    for(unsigned i=0;i<16;++i){std::memcpy(out,prior,sizeof(out));out[i]=std::numeric_limits<float>::infinity();check(!RigidNativePose(out));}
    // One actual submitted-hand frame supplies every item's render, native pose
    // and physical motion origin. This avoids independent camera/hand sampling.
    HandFrame handFrame;
    const float child[12]={0,-1,0,.04f,1,0,0,-.03f,0,0,1,.02f};
    float newView[12],oldView[12],oldInverse[12],correction[12],submitted[12];
    const float oldCamera[3]={-45,2.5f,147},newCamera[3]={-44.9f,2.1f,147.2f},zero[3]={};
    view(-.4f,.3f,oldCamera,zero,oldView);check(MountInverse(oldView,oldInverse));
    MountMultiply(oldView,worldItem,submitted);
    for(unsigned n=0;n<40;++n){
        const float angle=float(n)*.06f;
        view(angle,-.1f,newCamera,eyeOffsets[0],newView);MountMultiply(newView,oldInverse,correction);
        for(float scale : {.5f,1.f,2.f}){
            check(handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],scale,100,3,2,7,11));
            check(handFrame.Matches(100,3,2,7,11));check(handFrame.Matches(101,3,2,7,11));
            check(!handFrame.Matches(102,3,2,7,11));check(!handFrame.Matches(99,3,2,7,11));
            check(!handFrame.Matches(100,4,2,7,11));check(!handFrame.Matches(100,3,1,7,11));
            check(!handFrame.Matches(100,3,2,8,11));check(!handFrame.Matches(100,3,2,7,12));
            ReleaseFrame releaseFrame{100,3,2,1,7,11};
            check(releaseFrame.Matches(handFrame,100));check(releaseFrame.Matches(handFrame,101));
            check(!releaseFrame.Matches(handFrame,102));check(!releaseFrame.Matches(handFrame,99));
            auto newer=handFrame;newer.frame=102;
            // A current hand cannot revive an expired queued release.
            check(!releaseFrame.Matches(newer,102));
            newer=handFrame;newer.recenter++;check(!releaseFrame.Matches(newer,100));
            newer=handFrame;newer.device++;check(!releaseFrame.Matches(newer,100));
            newer=handFrame;newer.epoch++;check(!releaseFrame.Matches(newer,100));
            newer=handFrame;newer.generation++;check(!releaseFrame.Matches(newer,100));
            newer=handFrame;newer.valid=false;check(!releaseFrame.Matches(newer,100));
            auto wrongHand=releaseFrame;wrongHand.hand=2;check(!wrongHand.Matches(handFrame,100));
            check(!ReleaseFrame{}.Matches(handFrame,100));
            float native[16],render[12],previous[12],physical[3],eyeModel[12],expectedChild[12];
            check(handFrame.Item(child,render,native,physical));MountMultiply(worldItem,child,expectedChild);
            check(!handFrame.ItemFromReference(child,render,native,physical));
            check(handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],scale,100,3,2,7,11,identity));
            check(handFrame.referenceValid);check(handFrame.ItemFromReference(child,render,native,physical));
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)check(std::abs(native[c*4+r]-expectedChild[r*4+c])<.00008f);
            MountMultiply(correction,render,eyeModel);
            // Project the PHYSICAL point back through the head chart. The eye
            // sees the exact same point as the submitted native model child.
            float tracking[12],headPoint[12];std::memcpy(tracking,identity,sizeof(tracking));
            for(unsigned r=0;r<3;++r)tracking[r*4+3]=physical[r];
            check(TrackingItemToHead(head,tracking,scale,headPoint));
            for(unsigned r=0;r<3;++r)check(std::abs(headPoint[r*4+3]-eyeOffsets[0][r]-eyeModel[r*4+3])<.00008f);
            std::memcpy(prior,native,sizeof(prior));std::memcpy(previous,render,sizeof(render));
            const float savedPhysical[3]={physical[0],physical[1],physical[2]};
            std::memcpy(bad,child,sizeof(bad));bad[0]=std::numeric_limits<float>::quiet_NaN();
            check(!handFrame.Item(bad,render,native,physical));close(native,prior,16);close(render,previous,12);close(physical,savedPhysical,3);
        }
    }
    check(!handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],1,100,3,2,0,11));
    check(!handFrame.valid);check(!handFrame.Item(child,submitted,out,actual));
    check(!handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],1,100,3,~0u,7,11));
    check(!handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],1,100,3,2,7,0));
    std::memcpy(bad,head,sizeof(bad));bad[0]=2;
    check(!handFrame.Store(submitted,newView,correction,bad,eyeOffsets[0],1,100,3,2,7,11));
    // A posed reference and its item child must compose identically for render,
    // native physics, and the physical release point. Bad/missing references
    // leave valid parent snapshots usable but cannot attach a held item.
    const float reference[12]={0,0,1,.07f,0,1,0,-.02f,-1,0,0,.03f};
    float composed[12],renderA[12],renderB[12],nativeA[16],nativeB[16],pointA[3],pointB[3];
    MountMultiply(reference,child,composed);
    check(handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],1,100,3,2,7,11,reference));
    check(handFrame.Item(composed,renderA,nativeA,pointA));
    check(handFrame.ItemFromReference(child,renderB,nativeB,pointB));
    close(renderA,renderB,12);close(nativeA,nativeB,16);close(pointA,pointB,3);
    std::memcpy(bad,reference,sizeof(bad));bad[0]=std::numeric_limits<float>::quiet_NaN();
    check(handFrame.Store(submitted,newView,correction,head,eyeOffsets[0],1,100,3,2,7,11,bad));
    check(!handFrame.referenceValid);check(!handFrame.ItemFromReference(child,renderB,nativeB,pointB));
    close(renderA,renderB,12);close(nativeA,nativeB,16);close(pointA,pointB,3);
    // A moving contact surface can displace the visible item while its physical
    // hand remains still. Native/render origins follow contact; qualification
    // samples stay byte-identical to the original unblocked tracking frame.
    float rawEye[12];MountMultiply(correction,submitted,rawEye);
    PhysicalThrowables::HandFrame contactA,contactB;
    float displaced[12];std::memcpy(displaced,submitted,sizeof(displaced));displaced[3]+=.25f;displaced[7]-=.1f;
    check(contactA.Store(submitted,newView,correction,head,eyeOffsets[0],1,100,3,2,7,11,reference,rawEye));
    check(contactB.Store(displaced,newView,correction,head,eyeOffsets[0],1,101,3,2,7,11,reference,rawEye));
    check(!std::memcmp(contactA.trackingFromModel,contactB.trackingFromModel,sizeof(contactA.trackingFromModel)));
    check(std::memcmp(contactA.worldFromModel,contactB.worldFromModel,sizeof(contactA.worldFromModel))!=0);
    check(contactA.ItemFromReference(child,renderA,nativeA,pointA));
    check(contactB.ItemFromReference(child,renderB,nativeB,pointB));
    close(pointA,pointB,3);check(std::memcmp(renderA,renderB,sizeof(renderA))!=0);
    check(contactA.ItemFromReference(identity,renderA,nativeA,pointA));
    close(contactA.requestedPalm,nativeA+12,3);
    close(contactB.requestedPalm,nativeA+12,3);
    std::memcpy(bad,rawEye,sizeof(bad));bad[0]=std::numeric_limits<float>::quiet_NaN();
    check(!contactB.Store(displaced,newView,correction,head,eyeOffsets[0],1,101,3,2,7,11,reference,bad));
    // Independent rotating-point control: map actual point displacement, then
    // compare with native omega x native lever. A polar-vector spin sign fails.
    for(unsigned n=0;n<24;++n){
        const float camera[3]={float(n),-2.f,140.f},spinZero[3]={};
        float nativeView[12],trackingHead[12],inverseHead[12];
        view(.13f*n,-.09f*n,camera,spinZero,nativeView);
        view(-.11f*n,.07f*n,camera,spinZero,inverseHead);
        check(MountInverse(inverseHead,trackingHead));
        // Head aiming reuses the inverse view from the coherent hand publication.
        // Rotated tracking charts/controller models and world scale cannot turn
        // it into controller aim; no mutable global camera read is needed later.
        float headWorld[12],headNative[16];check(MountInverse(nativeView,headWorld));
        for(float scale : {.5f,1.f,2.f}){
            PhysicalThrowables::HandFrame published;
            check(published.Store(identity,nativeView,identity,trackingHead,spinZero,scale,100,3,2,7,11));
            check(HeadAimedThrowables::HeadFrame(published.worldFromHeadRotation,headNative));
            for(unsigned r=0;r<3;++r){
                check(std::abs(headNative[r]-headWorld[r*4])<.000001f);
                check(std::abs(headNative[8+r]-headWorld[r*4+2])<.000001f);
            }
            check(headNative[12]==0&&headNative[13]==0&&headNative[14]==0);
        }
        const float omega[3]={.2f+.09f*n,-.4f+.03f*n,.7f-.04f*n};
        const float lever[3]={.12f-.002f*n,-.04f,.08f+.001f*n};
        const double speed=std::sqrt(double(omega[0])*omega[0]+double(omega[1])*omega[1]+double(omega[2])*omega[2]);
        constexpr double dt=.001;
        double rotated[2][3]={};
        for(unsigned side=0;side<2;++side){
            const double angle=(side?1:-1)*speed*dt,c=std::cos(angle),s=std::sin(angle);
            double axis[3],dot=0;for(unsigned r=0;r<3;++r){axis[r]=omega[r]/speed;dot+=axis[r]*lever[r];}
            for(unsigned r=0;r<3;++r)rotated[side][r]=lever[r]*c
                +(axis[(r+1)%3]*lever[(r+2)%3]-axis[(r+2)%3]*lever[(r+1)%3])*s
                +axis[r]*dot*(1-c);
        }
        float physicalSlope[3];for(unsigned r=0;r<3;++r)physicalSlope[r]=float((rotated[1][r]-rotated[0][r])/(2*dt));
        float angular[3];check(TrackingAngularVelocityToWorld(trackingHead,nativeView,omega,angular));
        for(float scale : {.5f,1.f,2.f}){
            float nativeLever[3],slope[3];
            check(TrackingVelocityToWorld(trackingHead,nativeView,scale,lever,nativeLever));
            check(TrackingVelocityToWorld(trackingHead,nativeView,scale,physicalSlope,slope));
            float fromSpin[3];for(unsigned r=0;r<3;++r)fromSpin[r]=angular[(r+1)%3]*nativeLever[(r+2)%3]-angular[(r+2)%3]*nativeLever[(r+1)%3];
            close(fromSpin,slope,3,.00001f);
        }
        trackingHead[3]+=200;trackingHead[7]-=50;nativeView[11]+=300;
        check(TrackingAngularVelocityToWorld(trackingHead,nativeView,omega,actual));close(actual,angular,3);
    }
    std::memcpy(actual,saved,sizeof(saved));
    check(!TrackingAngularVelocityToWorld(head,eyeView,nullptr,actual));close(actual,saved,3);
    check(!TrackingAngularVelocityToWorld(head,eyeView,velocity,nullptr));
    check(!TrackingAngularVelocityToWorld(bad,eyeView,velocity,actual));close(actual,saved,3);
    std::printf("Physical throwable space: %u checks passed\n",checks);return 0;
}
