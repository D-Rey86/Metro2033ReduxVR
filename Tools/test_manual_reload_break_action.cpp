#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadOpening.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadFlick.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadRevolver.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadBreakAction;
static void Rotation(const float axis[3],float angle,float out[12]){
    const float c=std::cos(angle),s=std::sin(angle),v=1-c,x=axis[0],y=axis[1],z=axis[2];
    const float m[]={c+x*x*v,x*y*v-z*s,x*z*v+y*s,0,y*x*v+z*s,c+y*y*v,y*z*v-x*s,0,z*x*v-y*s,z*y*v+x*s,c+z*z*v,0};
    std::memcpy(out,m,48);
}
static void FlickTests(){
    using namespace ManualReloadFlick;
    const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};
    for(bool rev:{false,true}){
        float axis[3];assert(ClosingAxis(identity,identity,rev,axis));
        assert(axis[rev?2:0]==(rev?-1.f:1.f));
        for(unsigned dt:{8u,11u,14u,20u,33u}){
            // Replay the measured compound stroke, with its axis outside the
            // old acceptance cone but enough rotation toward the hinge.
            const float compound[]={axis[0]*.64f,.7683749f,axis[2]*.64f};
            for(bool mixed:{false,true}){
                Gesture flick;unsigned frame=0;std::uint64_t now=1000;float pose[12],angle=1.8f;
                for(unsigned i=0;i<15;++i){Rotation(axis,0,pose);angle=flick.Update(true,rev,now,frame++,pose,axis,angle,1.4f);now+=dt;}
                // A directional 29-degree flick followed by braking closes; every
                // sample reuses the same physical tracking chart at varied rates.
                float travel=0;
                const float target=mixed?.72f:.50f;
                const float speed=mixed?4.8f:4.f;
                while(travel<target){travel=(std::min)(target,travel+speed*float(dt)/1000.f);Rotation(mixed?compound:axis,travel,pose);angle=flick.Update(true,rev,now,frame++,pose,axis,angle,1.4f);now+=dt;}
                for(unsigned i=0;i<4;++i){angle=flick.Update(true,rev,now,frame++,pose,axis,angle,1.4f);now+=dt;}
                assert(flick.Closing()||angle==0);
                while(flick.Closing()){const float before=angle;angle=flick.Update(true,rev,now,frame++,pose,axis,angle,1.4f);now+=dt;assert(angle>=0&&angle<=1.8f&&angle<=before+.01f);}
                assert(angle==0);
            }
        }
        for(unsigned mode=0;mode<6;++mode){
            Gesture flick;unsigned frame=0;std::uint64_t now=1000;float pose[12],angle=1.8f;
            for(unsigned i=0;i<12;++i){Rotation(axis,0,pose);angle=flick.Update(true,rev,now,frame++,pose,axis,angle,1.4f);now+=11;}
            float wrong[3]={0,1,0};float travel=0;
            for(unsigned i=0;i<20;++i){
                travel+=(mode==0?.003f:.045f);Rotation(mode==1?wrong:axis,mode==2?-travel:travel,pose);
                const bool allowed=mode!=3;
                if(mode==4&&i==0)now+=250;
                if(mode==5)frame=11; // repeated polling is not new pose data
                angle=flick.Update(allowed,rev,now,frame++,pose,axis,angle,1.4f);now+=11;
            }
            for(unsigned i=0;i<5;++i){angle=flick.Update(mode!=3,rev,now,frame++,pose,axis,angle,1.4f);now+=11;}
            assert(!flick.Closing()&&angle==1.8f);
        }
        // Part of a short flick falls before the first full-speed sample.
        // That leading travel is required to reach the distance threshold.
        Gesture splitOnset;unsigned frame=0;std::uint64_t now=1000;float angle=1.8f,pose[12];
        auto sample=[&](float radians){
            Rotation(axis,radians,pose);
            angle=splitOnset.Update(true,rev,now,frame++,pose,axis,angle,1.4f);
            now+=10;
        };
        for(unsigned i=0;i<15;++i)sample(0);
        sample(.022f);sample(.046f);
        for(unsigned i=1;i<=8;++i)sample(.046f+.027f*i);
        sample(.265f);sample(.265f);
        assert(splitOnset.Closing());
        for(unsigned t=0;t<=Duration(rev);++t){const float f=ClosingFraction(rev,t);assert(std::isfinite(f)&&f>=0&&f<=1);}
        // Changing the head/virtual view changes the mapped hinge direction,
        // but a stationary tracking-space controller never forms a gesture.
        Gesture still;float head[12],receiver[12],mapped[3];
        for(unsigned i=0;i<200;++i){const float y[]={0,1,0};Rotation(y,float(i)*.04f,head);Rotation(y,-float(i)*.04f,receiver);assert(ClosingAxis(head,receiver,rev,mapped));assert(still.Update(true,rev,1000+i*11,i,identity,mapped,1.8f,1.4f)==1.8f&&!still.Closing());}
    }
    // Reproduce the short Duplet snap that fell below the shared thresholds.
    // Small bumps, slow rotations and strokes opposite the hinge stay open.
    for(unsigned dt:{8u,11u,14u,20u,33u})for(unsigned mode=0;mode<5;++mode){
        const bool revolver=mode==4;
        const float axis[]={revolver?0.f:1.f,0.f,revolver?-1.f:0.f};
        const float limit=mode==1?.10f:.19f;
        const float rate=mode==2?1.f:1.9f;
        Gesture flick;float pose[12],angle=1.8f;unsigned frame=0;std::uint64_t now=1000;
        auto sample=[&](float rotation){
            Rotation(axis,rotation,pose);
            angle=flick.Update(true,revolver,now,frame++,pose,axis,angle,1.4f);
            now+=dt;
        };
        for(unsigned i=0;i<16;++i)sample(0);
        float travel=0;
        while(travel<limit){
            travel=(std::min)(limit,travel+rate*float(dt)/1000.f);
            sample(mode==3?-travel:travel);
        }
        for(unsigned i=0;i<4;++i)sample(mode==3?-travel:travel);
        assert((flick.Closing()||angle==0)==(mode==0));
    }
    // Flick directly out of a manual partial-open release, including an
    // elbow-led diagonal lift and a snap that starts while the barrels are held.
    for(unsigned dt:{8u,11u,14u,20u,33u})for(unsigned mode=0;mode<6;++mode){
        Gesture flick;
        const float axis[]={1,0,0};
        const float initial=mode==5?0.f:.50f;
        unsigned frame=0;std::uint64_t now=1000;float pose[12],angle=initial;
        auto sample=[&](float t,bool held){
            Rotation(axis,mode==0?2.8f*t:0,pose);
            pose[3]=.65f*t;
            pose[7]=mode==2?-t:mode==0||mode==3?0:t;
            angle=flick.Update(true,false,now,frame++,pose,axis,angle,1.4f,nullptr,held);
            now+=dt;
        };
        sample(0,true);
        const float seconds=mode==4?.45f:.10f;
        for(float t=float(dt)/1000.f;t<seconds;t+=float(dt)/1000.f)
            sample(.105f*t/seconds,mode==1);
        sample(.105f,mode==1);
        for(unsigned i=0;i<4;++i)sample(.105f,mode==1);
        assert((flick.Closing()||(initial>0&&angle==0))==(mode==0));
        if(mode==1){
            // Establish only the last held pose as the starting point.
            for(unsigned i=1;i<=5;++i)sample(.105f+.027f*i,false);
            for(unsigned i=0;i<4;++i)sample(.24f,false);
            assert(flick.Closing()||angle==0);
        }
        if(mode<=1){
            while(flick.Closing())sample(mode==0?.105f:.24f,false);
            assert(angle==0);
        }
    }
    // A rolled receiver lifts with the wrist even when the rotation has
    // no component about the hinge axis.
    {
        Gesture flick;
        const float roll[]={0,0,1},pitch[]={1,0,0};
        float receiver[12],hinge[3],up[3],pose[12],angle=.6f;
        Rotation(roll,1.5707963f,receiver);
        assert(ClosingAxis(identity,receiver,false,hinge)&&UpwardPitchAxis(identity,receiver,up));
        assert(std::abs(hinge[0])<.001f&&up[0]>.99f);
        for(unsigned i=0;i<12;++i){
            Rotation(pitch,.04f*(std::min)(i,6u),pose);
            angle=flick.Update(true,false,1000+11*i,i,pose,hinge,angle,1.4f,nullptr,i==0,up);
        }
        assert(flick.Closing());
    }
    // A fully open Duplet can reverse abruptly after an upward snap.
    // The reversal is the stop signal once the forward stroke qualifies.
    for(bool rotate:{false,true})for(bool enoughTravel:{false,true}){
        Gesture flick;
        float pose[12],angle=1.8611f;
        const float axis[]={1,0,0};
        unsigned frame=0;
        auto sample=[&](float travel){
            Rotation(axis,rotate?travel:0,pose);
            if(!rotate)pose[7]=travel;
            angle=flick.Update(true,false,1000+frame*16,frame,pose,axis,angle,1.4f);
            ++frame;
        };
        for(unsigned i=0;i<10;++i)sample(0);
        const float step=rotate?(enoughTravel?.08f:.04f):(enoughTravel?.026f:.014f);
        sample(step);
        sample(step*2);
        sample(0);
        assert(flick.Closing()==enoughTravel);
    }
    // An elbow-led rightward sweep contains translation without barrel roll.
    // Test acceptance and rejection independently of the angular path, at
    // several headset rates and while changing the world-facing direction.
    for(unsigned dt:{8u,11u,14u,20u,33u})for(unsigned mode=0;mode<9;++mode){
        Gesture flick;float pose[12],angle=1.8f;std::memcpy(pose,identity,48);
        const float right[]={.6f,0,.8f},roll[]={0,0,-1};unsigned frame=0;std::uint64_t now=1000;
        for(unsigned i=0;i<16;++i){angle=flick.Update(true,true,now,frame++,pose,roll,angle,1.4f,right);now+=dt;}
        const float distance=mode==2?.035f:.16f;
        const float speed=mode==3?.12f:1.2f;float travel=0;
        while(travel<distance){
            travel=(std::min)(distance,travel+speed*float(dt)/1000.f);
            for(unsigned i=0;i<3;++i)pose[i*4+3]=(mode==1?-1.f:1.f)*travel*(mode==4?(i==1?1.f:0.f):right[i]);
            if(mode==5)frame=15;
            if(mode==6)now+=100;
            angle=flick.Update(mode!=7,mode!=8,now,frame++,pose,roll,angle,1.4f,right);now+=dt;
        }
        for(unsigned i=0;i<4;++i){angle=flick.Update(mode!=7,mode!=8,now,frame++,pose,roll,angle,1.4f,right);now+=dt;}
        assert((flick.Closing()||angle==0)==(mode==0));
    }
}
int main(){
    FlickTests();
    for(bool revolver:{false,true}){
        ManualReloadOpening::Button button;const float stop=revolver?1.8352f:1.8611f;
        assert(button.Update(true,true,revolver,1000,0,stop,1.4f)==0); // held on owner acquisition
        button.Update(false,true,revolver,1010,0,stop,1.4f);
        float angle=button.Update(true,true,revolver,1020,0,stop,1.4f);assert(angle==0&&button.Running());
        angle=button.Update(true,true,revolver,1020+ManualReloadOpening::Duration(revolver),angle,stop,1.4f);
        assert(angle==stop&&!button.Running());
        assert(button.Update(true,true,revolver,5000,0,stop,1.4f)==0); // no held-button restart
        button.Update(false,false,revolver,5010,0,stop,1.4f);
        assert(button.Update(true,false,revolver,5020,0,stop,1.4f)==0);
        assert(button.Update(true,true,revolver,5030,0,stop,1.4f)==0); // blocked press not deferred
        button.Update(false,true,revolver,5040,0,stop,1.4f);
        button.Update(true,true,revolver,5050,.4f,stop,1.4f);
        angle=button.Update(true,true,revolver,5050+ManualReloadOpening::Duration(revolver),.4f,stop,1.4f);
        assert(angle==stop);
        button.Update(false,true,revolver,6000,stop,stop,1.4f);
        angle=button.Update(true,true,revolver,6010,stop,stop,1.4f);
        assert(button.Running()&&angle==stop);
        angle=button.Update(true,true,revolver,6010+ManualReloadOpening::ClosingDuration(revolver),angle,stop,1.4f);
        assert(angle==0&&!button.Running());
        assert(button.Update(true,true,revolver,6500,angle,stop,1.4f)==0);
        // Closing from a physically opened hinge uses its actual angle.
        button.Update(false,true,revolver,6600,1.5f,stop,1.4f);
        button.Update(true,true,revolver,6610,1.5f,stop,1.4f);
        angle=button.Update(false,true,revolver,6610+ManualReloadOpening::ClosingDuration(revolver),1.5f,stop,1.4f);
        assert(angle==0&&!button.Running());
        // Ownership/menu interruption cancels movement and consumes the press.
        button.Update(true,true,revolver,7000,0,stop,1.4f);
        assert(button.Running());
        assert(button.Update(true,false,revolver,7010,.2f,stop,1.4f)==.2f&&!button.Running());
        assert(button.Update(true,true,revolver,7020,.2f,stop,1.4f)==.2f&&!button.Running());
        for(unsigned t=0;t<=ManualReloadOpening::Duration(revolver);++t){const float f=ManualReloadOpening::Fraction(revolver,t);assert(std::isfinite(f)&&f>=0&&f<=1);}
    }

    Owner owner;owner.player=1;owner.equipment=2;owner.weapon=3;owner.configuration=4;owner.inventoryReference=5;owner.epoch=6;owner.lifetime=7;
    Ammo partial{8,1,18,2,3,1};
    assert(partial.Valid()&&partial.Live()==2);
    Session session;assert(session.Observe(owner,partial));
    assert(!session.PickUp()&&!session.Seat(0));
    assert(session.SetOpen(true)&&session.BlocksFire()&&session.Ejected()==1);
    assert(session.PickUp()&&!session.PickUp()&&!session.SetOpen(false));
    assert(!session.Seat(1)&&session.Seat(0)&&!session.Seat(0));
    const auto command=session.Pending();
    Ack ack{owner,partial,{8,2,17,2,3,0},command.sequence,true};
    assert(session.Acknowledge(ack)&&!session.Acknowledge(ack));
    assert(!session.Held()&&session.Open()&&session.NativeAmmo().Total()==19);
    assert(session.SetOpen(false)&&!session.BlocksFire()&&!session.PickUp());
    Ammo empty{8,0,2,2,2,3};assert(empty.Valid());
    session.Observe(owner,empty);session.SetOpen(true);assert(session.Ejected()==3);
    for(unsigned side:{1u,0u}){
        assert(session.PickUp()&&session.Seat(side));const auto before=session.NativeAmmo();
        auto after=before;++after.rounds;--after.reserve;after.present|=1u<<side;after.spent&=~(1u<<side);
        assert(session.Acknowledge({owner,before,after,session.Pending().sequence,true}));
    }
    assert(session.NativeAmmo().rounds==2&&session.NativeAmmo().reserve==0&&!session.PickUp());
    // Dropping carries no debit/refund; a reserve change cannot duplicate ammo.
    session.Observe(owner,partial);session.SetOpen(true);assert(session.PickUp());
    const auto total=session.NativeAmmo().Total();assert(session.Drop()&&session.NativeAmmo().Total()==total);
    assert(session.PickUp()&&session.Seat(0));const auto sequence=session.Pending().sequence;
    auto foreign=owner;++foreign.lifetime;assert(!session.Acknowledge({foreign,partial,ack.after,sequence,true}));
    assert(session.Pending().Valid());
    // A native receipt that credits reserve, loads twice or alters the other
    // live barrel is rejected. Aborting never tries a compensating transfer.
    auto bad=ack;bad.sequence=sequence;bad.after.reserve=18;
    assert(!session.Acknowledge(bad)&&!session.Pending().Valid()&&!session.BlocksFire());
    session.Observe(owner,partial);session.SetOpen(true);session.PickUp();session.Seat(0);
    auto changed=owner;++changed.viewGeneration;session.Observe(changed,partial);
    assert(!session.Pending().Valid()&&!session.Held()&&!session.Open());
    Ammo upgrade=partial;upgrade.capacity=3;assert(!upgrade.Valid());
    float hinge[12];assert(Hinge(1.5f,hinge));
    const float pivot[]={0,PivotY,PivotZ};
    for(unsigned row=0;row<3;++row){float value=hinge[row*4+3];for(unsigned col=0;col<3;++col)value+=hinge[row*4+col]*pivot[col];assert(std::abs(value-pivot[row])<.000001f);}
    assert(!Hinge(NAN,hinge));
    const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};
    float closed[12];std::memcpy(closed,identity,48);
    assert(ManualReloadDuplet::Part(11229,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull));
    assert(!ManualReloadDuplet::Part(11229,0,0));
    const float foreEnd[]{0.f,.065f,.26f}, idlePalm[]{.039f,-.251f,.049f};
    assert(ManualReloadDuplet::NearClosedBarrels(foreEnd,.045f));
    assert(!ManualReloadDuplet::NearClosedBarrels(idlePalm,.045f));
    const float underside[]={0.f,.02f,.218f}, bareBarrel[]={0.f,.095f,.38f};
    assert(ManualReloadDuplet::NearForeEndGrip(underside,.045f));
    assert(ManualReloadDuplet::NearForeEndGrip(foreEnd,.045f));
    const float rearWood[]={0.f,.052f,.15f}, woodSide[]={-.03f,.063f,.236f}, aboveWood[]={0.f,.109f,.21f};
    assert(ManualReloadDuplet::NearForeEndGrip(rearWood,.045f));
    assert(ManualReloadDuplet::NearForeEndGrip(woodSide,.045f));
    assert(!ManualReloadDuplet::NearForeEndGrip(aboveWood,.045f));
    assert(!ManualReloadDuplet::NearForeEndGrip(bareBarrel,.045f));
    assert(ManualReloadDuplet::NearClosedBarrels(bareBarrel,.045f));
    float barrel[12];Hinge(ManualReloadDuplet::OpenAngle,barrel);
    float woodReference[12], openedWoodReference[12];
    std::memcpy(woodReference,identity,48);
    for(unsigned r=0;r<3;++r)woodReference[r*4+3]=rearWood[r];
    NativeVisualReplay::MountMultiply(barrel,woodReference,openedWoodReference);
    assert(ManualReloadDuplet::NearHingedForeEnd(openedWoodReference,ManualReloadDuplet::OpenAngle,.045f));
    for(unsigned side:{0u,1u}){
        float local[12],shell[12];std::memcpy(local,identity,48);local[3]=side?.0391845703125f:0;local[11]=-.0728759765625f;
        NativeVisualReplay::MountMultiply(barrel,local,shell);
        assert(ManualReloadDuplet::SeatNear(identity,ManualReloadDuplet::OpenAngle,shell,side));
        shell[3]+=.074f;assert(ManualReloadDuplet::SeatNear(identity,ManualReloadDuplet::OpenAngle,shell,side));
        shell[3]+=.002f;assert(!ManualReloadDuplet::SeatNear(identity,ManualReloadDuplet::OpenAngle,shell,side));
    }
    float palette[1000]={};for(unsigned i=0;i<11;++i)std::memcpy(palette+4+i*12,identity,48);
    float original[1000];std::memcpy(original,palette,sizeof(palette));
    assert(!ManualReloadDuplet::Patch(11229,palette,1000,identity,0,0,3)&&!std::memcmp(original,palette,sizeof(palette)));
    assert(ManualReloadDuplet::Patch(11229,palette,1000,identity,1.4f,0,3));
    for(unsigned i=0;i<10;++i)assert(!std::memcmp(original+4+i*12,palette+4+i*12,48));
    assert(std::memcmp(original+4+10*12,palette+4+10*12,48));
    assert(!ManualReloadDuplet::Patch(11229,palette,20,identity,1.4f,0,3));
    // The native Revolver stores live rounds as a prefix and retains a separate
    // case-presence mask. Individual acknowledged loads must preserve every
    // previous live round without crediting discarded cases to reserve.
    Ammo cylinder{9,0,8,6,63,63};assert(cylinder.Valid());
    session.Observe(owner,cylinder);session.SetOpen(true);assert(session.Ejected()==63);
    for(unsigned side=0;side<6;++side){
        assert(session.PickUp()&&session.Seat(side));const auto before=session.NativeAmmo();
        auto after=before;++after.rounds;--after.reserve;after.present=(1u<<after.rounds)-1;after.spent=0;
        assert(session.Acknowledge({owner,before,after,session.Pending().sequence,true}));
    }
    assert(session.NativeAmmo().rounds==6&&session.NativeAmmo().reserve==2&&!session.PickUp());
    auto partialCylinder=cylinder;partialCylinder.rounds=3;partialCylinder.spent=56;
    assert(partialCylinder.Valid()&&partialCylinder.Live()==7);
    session.Observe(owner,partialCylinder);session.SetOpen(true);session.PickUp();session.Seat(3);
    auto wrong=partialCylinder;++wrong.rounds;--wrong.reserve;wrong.present=23;wrong.spent=0;
    assert(wrong.Valid()&&!session.Acknowledge({owner,partialCylinder,wrong,session.Pending().sequence,true}));
    const float pivotR[]={ManualReloadRevolver::PivotX,ManualReloadRevolver::PivotY,ManualReloadRevolver::PivotZ};
    for(float a:{0.f,.5f,ManualReloadRevolver::OpenAngle}){
        assert(ManualReloadRevolver::Hinge(a,hinge));
        for(unsigned r=0;r<3;++r){float v=hinge[r*4+3];for(unsigned c=0;c<3;++c)v+=hinge[r*4+c]*pivotR[c];assert(std::abs(v-pivotR[r])<.000001f);}
    }
    for(unsigned side=0;side<6;++side){
        float socket[12],unit[12],open[12];ManualReloadRevolver::Socket(side,socket);ManualReloadRevolver::Hinge(ManualReloadRevolver::OpenAngle,open);
        socket[3]-=-.000732421875f;socket[7]-=.10015869140625f;socket[11]-=.0230712890625f;
        NativeVisualReplay::MountMultiply(open,socket,unit);
        assert(ManualReloadRevolver::SeatNear(identity,ManualReloadRevolver::OpenAngle,unit,side));
        unit[11]+=.074f;assert(ManualReloadRevolver::SeatNear(identity,ManualReloadRevolver::OpenAngle,unit,side));
        unit[11]+=.002f;assert(!ManualReloadRevolver::SeatNear(identity,ManualReloadRevolver::OpenAngle,unit,side));
    }
    for(unsigned part:{1224u,6273u,6840u}){
        std::memset(palette,0,sizeof(palette));const auto bones=ManualReloadRevolver::Bones(part);
        for(unsigned i=0;i<bones;++i)std::memcpy(palette+4+12*i,identity,48);
        std::memcpy(original,palette,sizeof(palette));
        assert(!ManualReloadRevolver::Patch(part,palette,1000,identity,0,0,63)&&!std::memcmp(original,palette,sizeof(palette)));
        assert(ManualReloadRevolver::Patch(part,palette,1000,identity,1.5f,0,63));
        for(unsigned i=0;i<bones;++i)assert(bool(std::memcmp(original+4+12*i,palette+4+12*i,48))==ManualReloadRevolver::Moving(ManualReloadRevolver::Global(part,i)));
    }
    {
        const float indexedCylinder[]={-1.f,0,0,.04f,0,-1.f,0,.17f,0,0,1.f,.03f};
        std::memset(palette,0,sizeof(palette));
        for(unsigned i:{0u,6u,8u,9u,11u})std::memcpy(palette+4+12*i,indexedCylinder,48);
        float open[12],expected[12];
        assert(ManualReloadRevolver::Hinge(ManualReloadRevolver::OpenAngle,open));
        NativeVisualReplay::MountMultiply(open,indexedCylinder,expected);
        assert(ManualReloadRevolver::Patch(6840,palette,1000,identity,ManualReloadRevolver::OpenAngle,0,63,indexedCylinder));
        for(unsigned i=0;i<6;++i){
            assert(ManualReloadVisual::Zero(palette+4+12*i));
            assert(ManualReloadVisual::Near(palette+4+12*(i+6),expected));
        }
    }
    assert(!ManualReloadRevolver::Hinge(NAN,hinge));
    puts("Break-action reload transaction tests passed.");
}
