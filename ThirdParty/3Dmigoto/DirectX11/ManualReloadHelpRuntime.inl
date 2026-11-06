#include "ManualReloadHelp.h"
namespace ManualReloadHelpRuntime {
using namespace NativeVisualReplay;
using ManualReloadHelp::Step;
static SRWLOCK lock=SRWLOCK_INIT;
static ManualReloadHelp::Sequence sequence;
struct View {
    ManualReloadHelp::Snapshot state;
    ManualReloadHandling::Sample sample;
    ManualReloadHandling::Handling handler;
    ManualReloadRenderRuntime::Profile profile;
    ManualReloadLooseRuntime::Presentation loose;
    ManualReloadLooseRuntime::Native native;
    ManualReloadBreakAction::Session looseSession;
    ManualReloadShambler::Mechanism pump;
    ManualReloadBigun::Mechanism bigun;
    float angle=0,parts[3][12]={};bool partsValid=false;
};
static bool Safe(){return VRMenu::ManualReloadActive()&&VRMenu::GetSettings().reloadHelp
    &&IsGameplayModeActive()&&!VRMenu::IsOpen()&&!IsPauseMenuExpected()&&!IsNativeMainMenuCached()
    &&!IsInventoryMenuHeld()&&!IsJournalPresented()&&!ScriptedHandPerformanceActive()
    &&!VRMenu::GetSettings().gamepadMode&&!VRMenu::GetSettings().leftHandedMode;}
static View Read(){
    View v;const auto now=GetTickCount64();auto& s=v.state;
    {
        using namespace ManualReloadLooseRuntime;
        AcquireSRWLockShared(&ManualReloadLooseRuntime::lock);
        const bool current=valid&&native.allowed&&now-observed<=250&&presentation.owner==native.owner
            &&presentation.receiverValid&&G->frame_no-presentation.receiverFrame<=1;
        if(current){
            v.native=native;v.loose=presentation;v.looseSession=session;v.angle=angle;
            v.pump=shamblerMechanism;v.bigun=bigunMechanism;
            v.partsValid=bigunFrame.valid&&bigunFrame.owner==native.owner&&G->frame_no-bigunFrame.frame<=1;
            if(v.partsValid){memcpy(v.parts[0],bigunFrame.target[17],48);memcpy(v.parts[1],bigunFrame.target[1],48);memcpy(v.parts[2],bigunFrame.target[22],48);}
            s.valid=true;s.owner=native.owner;s.visible=native.quiet&&renderReady&&geometryReady&&renderOwner==native.owner;
        }
        ReleaseSRWLockShared(&ManualReloadLooseRuntime::lock);
    }
    if(s.valid){
        const auto& n=v.native;const auto& a=v.looseSession.NativeAmmo();
        s.loose=true;s.shambler=n.shambler;s.bigun=n.bigun;s.rounds=a.rounds;s.capacity=a.capacity;s.reserve=a.reserve;
        s.held=v.looseSession.Held();s.pending=v.looseSession.Pending().Valid();s.open=v.looseSession.Open();
        s.closed=n.bigun?v.bigun.opening<=.001f:v.angle==0;
        s.pump=n.shambler&&v.pump.needed;s.hammer=n.bigun&&v.bigun.needsCock;
        return v;
    }
    ManualReloadRuntime::NativeState native;ManualReload::Session session;ManualReload::Ack receipt;
    {
        using namespace ManualReloadRuntime;
        AcquireSRWLockShared(&ManualReloadRuntime::lock);native=shared.native;session=shared.session;receipt=shared.receipt;
        s.valid=shared.nativeValid&&native.allowed&&now-shared.observedAt<=250;
        s.visible=s.valid&&native.quiet&&shared.renderReady&&shared.renderOwner==native.owner;
        ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    }
    if(!s.valid)return v;
    {
        using namespace ManualReloadRenderRuntime;
        AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);v.sample=handlingSample;v.handler=handling;v.profile=profile;
        s.valid=s.valid&&profile.owner==native.owner&&handlingSampleOwner==native.owner;
        s.visible=s.visible&&s.valid&&handlingSample.valid&&G->frame_no-handlingFrame<=1;
        ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
    }
    s.owner=native.owner;s.phase=session.State();s.rounds=native.ammo.magazine+native.ammo.chamber;
    s.capacity=native.ammo.capacity;s.reserve=native.ammo.reserve;
    s.held=v.handler.HandHeld();s.fresh=session.Carried().fresh;s.pending=session.Pending().Valid();
    if(receipt.owner==s.owner&&receipt.issued&&receipt.verified
        &&(receipt.before.type!=receipt.after.type||receipt.before.reserve>receipt.after.reserve)
        &&receipt.after.magazine+receipt.after.chamber>receipt.before.magazine+receipt.before.chamber)s.loadReceipt=receipt.sequence;
    s.latch=s.cover=native.beltBox||native.tikhar;
    s.latchOpen=v.handler.LatchAngle()>=(native.tikhar?ManualReloadTikhar::UsableAngle(true):ManualReloadAbzats::UsableAngle(true));
    s.coverOpen=v.handler.CoverAngle()>=(native.tikhar?ManualReloadTikhar::UsableAngle(false):ManualReloadAbzats::UsableAngle(false));
    s.latchClosed=v.handler.LatchAngle()==0;s.coverClosed=v.handler.CoverAngle()==0;
    return v;
}
static void Update(bool pressed,bool blocked){
    const bool enabled=VRMenu::ManualReloadActive()&&VRMenu::GetSettings().reloadHelp;
    View v;if(enabled)v=Read();v.state.visible=v.state.visible&&Safe();
    AcquireSRWLockExclusive(&lock);sequence.Update(enabled,pressed,blocked,v.state);ReleaseSRWLockExclusive(&lock);
}
static void Pair(ManualReloadHelp::Geometry& g,const float parent[12],const float bounds[6],
    const float current[12],const float preview[12],const float color[3]){
    float m[12];const float ghost[]={.18f,.65f,1.f};
    MountMultiply(parent,current,m);g.Box(m,bounds,color);
    MountMultiply(parent,preview,m);g.Box(m,bounds,ghost);
}
static void MagazineBounds(const View& v,float out[6]){
    float boxes[12];const auto& p=v.profile;
    ManualReloadGuide::CollisionBoxes(nullptr,boxes,p.strip,p.bullpup,p.beltBox,p.vsv,p.tikhar,p.helsing,p.hellbreath,p.flame,p.extended);
    for(unsigned i=0;i<3;++i){out[i]=(std::min)(boxes[i],boxes[6+i]);out[3+i]=(std::max)(boxes[3+i],boxes[9+i]);}
}
static bool Build(const View& v,Step step,ManualReloadHelp::Geometry& g){
    const float t=float(GetTickCount64()%1800)/1800.f;
    const float f=ManualReloadHandling::Smooth((std::min)(1.f,t*1.3f));
    const float brightness=.7f+.3f*std::sin(t*3.14159265359f);
    const float color[]={brightness,.85f*brightness,.12f};
    const float ghost[]={.18f,.65f,1.f};
    if(step==Step::Pouch){
        // Same calibrated body/arm mount and canvas extent as the actual pouch.
        float pouch[12],canvas[12],m[12];
        if(!ManualReloadLooseRuntime::Pouch(pouch))return false;
        for(unsigned r=0;r<3;++r)pouch[r*4+3]-=G->vrEyeOffsetView[0][r];
        const float scale=ManualReloadHandling::Scale(v.state.loose?v.loose.receiver:v.sample.seat);
        const bool quad=v.state.loose&&v.native.quad;
        if(quad)ReloadPouchGeometry::DupletQuadCanvas(scale,canvas);
        else if(v.profile.helsing)ReloadPouchGeometry::HelsingCanvas(scale,canvas);
        else if(v.profile.hellbreath)ReloadPouchGeometry::HellbreathCanvas(scale,canvas);
        else if(v.profile.flame)ReloadPouchGeometry::FlameCanvas(scale,canvas);
        else if(v.profile.tikhar)ReloadPouchGeometry::TikharCanvas(scale,canvas);
        else if(v.profile.vsv)ReloadPouchGeometry::VSVCanvas(scale,canvas);
        else if(v.profile.extended)ReloadPouchGeometry::ExtendedCanvas(scale,canvas);
        else {const auto identity=HandFingerPose::Identity();memcpy(canvas,identity.m,48);
            if(v.profile.beltBox){const auto* b=ManualReloadAbzats::BoxBounds();canvas[0]=(b[3]-b[0]+.01f)*scale/(2*ReloadPouchGeometry::HalfWidth);canvas[5]=scale;canvas[10]=(b[5]-b[2]+.01f)*scale/(2*ReloadPouchGeometry::HalfDepth);}
        }
        MountMultiply(pouch,canvas,m);
        const float bounds[]={-ReloadPouchGeometry::HalfWidth,ReloadPouchGeometry::Bottom,-ReloadPouchGeometry::HalfDepth,
            ReloadPouchGeometry::HalfWidth,ReloadPouchGeometry::Mouth,ReloadPouchGeometry::HalfDepth};
        g.Box(m,bounds,color);return true;
    }
    if(!v.state.loose){
        const auto& s=v.sample;const auto& p=v.profile;float bounds[6];MagazineBounds(v,bounds);
        if(step==Step::Remove||step==Step::Insert){g.Box(s.seat,bounds,color);return true;}
        if(step==Step::Drop){
            g.Box(s.magazine,bounds,color);
            // Release is unrestricted; a downward cue describes the drop only.
            float a[3],b[3];for(unsigned r=0;r<3;++r)a[r]=b[r]=s.magazine[r*4+3];
            b[1]-=.08f*GetTrackingWorldScale();g.Line(a,b,color);return true;
        }
        if(step==Step::OpenLatch||step==Step::OpenCover||step==Step::CloseLatch||step==Step::CloseCover){
            const bool latch=step==Step::OpenLatch||step==Step::CloseLatch;
            const bool close=step==Step::CloseLatch||step==Step::CloseCover;
            const float currentAngle=latch?v.handler.LatchAngle():v.handler.CoverAngle();
            const float maximum=p.tikhar?ManualReloadTikhar::OpenAngle(latch):ManualReloadAbzats::OpenAngle(latch);
            const float target=currentAngle+((close?0:maximum)-currentAngle)*f;float current[12],preview[12];
            if(p.tikhar){ManualReloadTikhar::Hinge(latch,currentAngle,current);ManualReloadTikhar::Hinge(latch,target,preview);}
            else{ManualReloadAbzats::Hinge(latch,currentAngle,current);ManualReloadAbzats::Hinge(latch,target,preview);}
            Pair(g,s.receiver,p.tikhar?ManualReloadTikhar::LeafBounds(latch):ManualReloadAbzats::LeafBounds(latch),current,preview,color);return true;
        }
        if(step==Step::Bolt&&s.boltValid){
            // The handle datum and travel are the physical interaction's measured values.
            const float marker[]={-.012f,-.012f,-.012f,.012f,.012f,.012f};
            float home[12],moving[12];memcpy(home,s.boltHome,48);memcpy(moving,home,48);
            const auto* axis=ManualReloadBolt::PullAxis(p.strip);
            const float fraction=t<.65f?ManualReloadHandling::Smooth(t/.65f):1-ManualReloadHandling::Smooth((t-.65f)/.35f);
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)moving[r*4+3]+=s.receiver[r*4+c]*axis[c]*ManualReloadGuide::Travel(p.strip,p.vsv)*fraction;
            g.Box(home,marker,color);g.Box(moving,marker,ghost);return true;
        }
        return false;
    }
    const auto& n=v.native;const auto& s=v.loose;float current[12],preview[12],parent[12];
    if(step==Step::Insert){
        float target[12],center[3]={};
        if(n.bigun){if(!v.partsValid)return false;memcpy(target,v.parts[2],48);const auto* c=ManualReloadBigun::Chamber(v.state.rounds);if(!c)return false;memcpy(center,c,12);}
        else if(n.shambler)MountMultiply(s.receiver,ManualReloadShambler::Port(),target);
        else{
            ManualReloadLoose::Hinge(n.revolver,v.angle,current);MountMultiply(s.receiver,current,target);
            unsigned side=0;while(side<n.ammo.capacity&&(v.looseSession.NativeAmmo().Live()&(1u<<side)))++side;
            if(n.revolver)side=v.state.rounds;
            if(n.quad){const auto* b=ManualReloadDupletQuad::Bounds(ManualReloadDupletQuad::NextSlot(v.state.rounds));if(!b)return false;center[0]=(b[0]+b[3])*.5f;center[1]=(b[1]+b[4])*.5f;center[2]=b[2];}
            else {ManualReloadRevolver::Socket(0,current);if(n.revolver)ManualReloadRevolver::Socket(side,current);else ManualReloadDuplet::Socket(side,current);for(unsigned r=0;r<3;++r)center[r]=current[r*4+3];}
        }
        g.Ring(target,center,n.revolver?.009f:.016f,color);return true;
    }
    if(step==Step::Open||step==Step::Close){
        const bool close=step==Step::Close;
        if(n.bigun){
            if(!v.partsValid)return false;
            ManualReloadBigun::Opening(v.bigun.emptyOpening,v.bigun.opening,current);float inverse[12];if(!MountInverse(current,inverse))return false;
            ManualReloadBigun::Opening(v.bigun.emptyOpening,v.bigun.opening+((close?0.f:1.f)-v.bigun.opening)*f,preview);
            float inverseReceiver[12],relative[12],base[12];if(!MountInverse(s.receiver,inverseReceiver))return false;
            MountMultiply(inverseReceiver,v.parts[0],relative);MountMultiply(inverse,relative,base);
            MountMultiply(preview,base,current);MountMultiply(s.receiver,current,parent);
            g.Box(v.parts[0],ManualReloadBigun::LoopBounds(),color);g.Box(parent,ManualReloadBigun::LoopBounds(),ghost);return true;
        }
        ManualReloadLoose::Hinge(n.revolver,v.angle,current);
        ManualReloadLoose::Hinge(n.revolver,v.angle+((close?0:ManualReloadLoose::OpenAngle(n.revolver))-v.angle)*f,preview);
        // Bounds are the existing measured cylinder/barrel acquisition bounds.
        const float cylinder[]={-.02490234375f,.0611572265625f,-.024169921875f,.0234375f,.109130859375f,.0289306640625f};
        const float barrels[]={-.0435791015625f,.022705078125f,.1029052734375f,.043212890625f,.123779296875f,.5064697265625f};
        Pair(g,s.receiver,n.revolver?cylinder:barrels,current,preview,color);return true;
    }
    if(step==Step::Pump){
        ManualReloadShambler::Pose pose,animated;
        ManualReloadShambler::PumpPose(v.pump.distance,v.pump.returning,pose,v.pump.cycles);
        const float fraction=t<.5f?t*2:2-2*t;
        ManualReloadShambler::PumpPose(ManualReloadShambler::Travel*fraction,t>=.5f,animated,v.pump.cycles);
        Pair(g,s.receiver,ManualReloadShambler::PumpBounds(),pose.delta[0],animated.delta[0],color);return true;
    }
    if(step==Step::Hammer&&v.partsValid){
        ManualReloadBigun::Mechanism animated=v.bigun;animated.hammer=f;animated.returning=false;
        if(!ManualReloadBigun::HammerTarget(1,animated,GetTickCount64(),preview))return false;
        MountMultiply(s.receiver,preview,parent);g.Box(v.parts[1],ManualReloadBigun::HammerBounds(),color);g.Box(parent,ManualReloadBigun::HammerBounds(),ghost);return true;
    }
    return false;
}
}
bool GetManualReloadHelpGeometry(ManualReloadHelp::Geometry& out){
    out.count=0;if(!ManualReloadHelpRuntime::Safe())return false;
    ManualReloadHelp::Sequence sequence;
    AcquireSRWLockShared(&ManualReloadHelpRuntime::lock);sequence=ManualReloadHelpRuntime::sequence;ReleaseSRWLockShared(&ManualReloadHelpRuntime::lock);
    if(!sequence.Active())return false;
    const auto view=ManualReloadHelpRuntime::Read();
    if(!view.state.valid||!view.state.visible||view.state.owner!=sequence.Identity())return false;
    return ManualReloadHelpRuntime::Build(view,sequence.Current(),out)&&out.count;
}
