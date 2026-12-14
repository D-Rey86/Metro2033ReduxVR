#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadFaceGesture.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadShoulder.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadHandling;
using namespace ManualReload;
static Owner OwnerValue(){Owner o;o.player=1;o.equipment=2;o.weapon=3;o.configuration=4;o.inventoryReference=5;o.epoch=6;o.viewGeneration=7;return o;}
static Ammo AmmoValue(unsigned mag=29,unsigned ch=1,unsigned reserve=17){Ammo a;a.stock=8;a.magazine=mag;a.chamber=ch;a.reserve=reserve;a.capacity=30;return a;}
static void Identity(float m[12]){const auto a=HandFingerPose::Identity();std::memcpy(m,a.m,48);}
static Context Initial(){Context c;c.owner=OwnerValue();c.enabled=true;c.now=1000;c.sample.valid=true;
    Identity(c.sample.rawReference);c.sample.rawReference[7]=-.11f;c.sample.rawReference[11]=.035f;
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);Identity(c.sample.seat);Identity(c.sample.magazine);Identity(c.sample.worldMagazine);Identity(c.sample.supply);Identity(c.sample.receiver);
    c.sample.supply[3]=-.4f;c.sample.supply[7]=-.4f;c.sample.supplyValid=true;return c;}
static void AckNative(Session& s,const Ammo& after){Ack ack;ack.owner=s.Identity();ack.sequence=s.Pending().sequence;ack.issued=ack.verified=true;ack.before=s.NativeAmmo();ack.after=after;assert(s.Acknowledge(ack));}
static void Grab(Handling& h,Context& c,Session& s){c.grip=false;h.Update(c,s);++c.now;c.grip=true;assert(h.Update(c,s)==Cue::Grab);}
static void HandAtMagazine(Context& c,const Handling& h,const float mag[12]){
    float inverse[12];assert(MountInverse(h.Attachment(),inverse));MountMultiply(mag,inverse,c.sample.rawReference);std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
    std::memcpy(c.sample.magazine,mag,48);std::memcpy(c.sample.worldMagazine,mag,48);
}
static void CompleteSample(Context& c,const Render& r){
    c.sample.guideAngle=r.angle;c.sample.guidePositionError=r.positionError;c.sample.guideRotationError=r.rotationError;c.sample.guideBlend=r.blend;c.sample.boltDistance=r.boltDistance;c.sample.guideVisible=true;
    std::memcpy(c.sample.visibleReference,r.reference,48);if(r.magazineOverride||r.guide)std::memcpy(c.sample.magazine,r.magazine,48);
}
static Render Evaluate(const Handling& h,Context& c){const auto eye=HandFingerPose::Identity();return h.Evaluate(c.sample.rawReference,c.sample.seat,c.sample.supply,eye.m,c.sample.boltHome,c.sample.receiver,c.now);}
static void StartBolt(Handling& h,Context& c,Session& s,bool strip=false,float offset=0){
    s.Observe(OwnerValue(),AmmoValue(0,0,46));assert(s.BeginExtraction(false)&&s.FinishExtraction());
    AckNative(s,AmmoValue(0,0,46));assert(s.Stow()&&s.PickUpFresh()&&s.BeginInsertion()&&s.FinishInsertion());
    c=Initial();c.sample.strip=strip;Identity(c.sample.boltHome);c.sample.boltHome[3]=.04f;c.sample.boltValid=true;
    std::memcpy(c.sample.rawReference,c.sample.boltHome,48);c.sample.rawReference[7]+=offset;
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
    Grab(h,c,s);assert(h.State()==Mode::Bolt&&s.State()==Phase::NeedsCycle);
}
int main(){
    for (bool onSupport : {false,true}) for (bool direct : {false,true}) {
        Context c=Initial(); Handling h; Session s;
        c.sample.strip=true;c.palmOnSupport=onSupport;
        s.Observe(c.owner,AmmoValue());
        Identity(c.sample.contactHandBox);
        c.sample.contactHandBox[11]=.085f;
        c.sample.contactHandHalf={.04f,.04f,.04f};
        // Measured support palm is 98 mm from the strip, despite the
        // finger box touching it. An intentional direct pickup still wins.
        c.sample.visibleReference[3]=.0145f;
        c.sample.visibleReference[7]=direct?0.f:-.0585f;
        c.sample.visibleReference[11]=direct?.085f:.1885f;
        std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);
        h.Update(c,s);++c.now;c.grip=true;
        assert(h.Update(c,s)==((direct||!onSupport)?Cue::Grab:Cue::None));
    }
    {
        int gun = 0, replacement = 0;
        FaceGesture face;
        const auto sample = [&](bool down, unsigned now) { return face.Update(down, true, 1, 1, &gun, now); };
        sample(false, 0);
        assert(!sample(true, 10).nativeReload);
        assert(sample(false, 409).dropMagazine == &gun);
        assert(!sample(false, 410).dropMagazine);

        sample(true, 500);
        assert(!sample(true, 899).nativeReload);
        assert(sample(true, 900).nativeReload == &gun);
        assert(sample(true, 974).nativeReload == &gun);
        assert(!sample(true, 975).nativeReload && !sample(true, 1200).nativeReload);
        const auto afterHold = sample(false, 1201);
        assert(!afterHold.dropMagazine && !afterHold.nativeReload);

        sample(true, 1300);
        const auto thresholdRelease = sample(false, 1700);
        assert(!thresholdRelease.dropMagazine && thresholdRelease.nativeReload == &gun);
        assert(sample(false, 1774).nativeReload == &gun);
        assert(!sample(false, 1775).nativeReload);

        sample(true, 1800);
        face.Update(true, false, 1, 1, nullptr, 1830);
        assert(!sample(true, 2300).nativeReload && !sample(false, 2301).dropMagazine);
        for (const auto interruption : {0, 1, 2}) {
            sample(true, 2400);
            const auto interrupted = face.Update(false, true, interruption == 0 ? 2 : 1,
                interruption == 1 ? 2 : 1, interruption == 2 ? &replacement : &gun, 2500);
            assert(!interrupted.dropMagazine && !interrupted.nativeReload);
            sample(false, 2510);
        }
        sample(true, 2600);
        assert(sample(false, 2630).dropMagazine == &gun);
    }
    {
        int a=0,b=0;
        const auto owner=reinterpret_cast<std::uintptr_t>(&a);
        assert(ManualReload::ManualButton(false,&a,owner));
        assert(!ManualReload::ManualButton(false,&b,owner));
        assert(!ManualReload::ManualButton(false,nullptr,0));
        assert(ManualReload::ManualButton(true,nullptr,owner));
    }
    for (unsigned variant=0;variant<4;++variant) for(bool fresh:{false,true}) {
        const bool bullpup=variant==1;
        auto c = Initial();
        c.sample.vsv=variant==2;
        c.sample.extended=variant==3;
        c.sample.originalWeaponOrientation = true;
        c.sample.bullpup = bullpup;
        if (variant) {
            const float* bounds = bullpup?ManualReloadBullpup::ShellBounds():
                c.sample.vsv?ManualReloadVSV::ShellBounds():ManualReloadExtendedKalash::ShellBounds();
            for (unsigned axis = 0; axis < 3; ++axis)
                c.sample.rawReference[axis * 4 + 3] = (bounds[axis] + bounds[axis + 3]) * .5f;
        }
        // Keep the support hand reflected while this receiver and magazine
        // retain stock winding. Pouch orientation must not affect the grip.
        ReflectLocalX(c.sample.rawReference);
        std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
        Session s;
        Handling h;
        s.Observe(c.owner,fresh?AmmoValue(0,1,46):AmmoValue());
        if(fresh){
            assert(s.RestoreEmptyMagazine());
            c.pouchContactKnown=c.pouchContact=true;
            ReflectLocalX(c.sample.supply);
        }
        Grab(h,c,s);
        assert(h.HandHeld() && ReversesWinding(h.Attachment()));
        const auto* fit=ManualReloadGrip::ReferenceFromMagazine(false,bullpup,false,c.sample.vsv);
        const auto* top=c.sample.extended?ManualReloadExtendedKalash::Top():c.sample.vsv?ManualReloadVSV::Top():
            bullpup?bullpupTop:kalashTop;
        // Landmark and the authored longitudinal and vertical directions
        // must exactly follow the mirrored hand, for every supported shape.
        for(unsigned r=0;r<12;r+=4){
            const auto* got=h.Attachment()+r;
            assert(got[0]==-fit[r] && got[1]==fit[r+1] && got[2]==fit[r+2]);
            assert(std::abs(got[3]+got[0]*top[0]-fit[r+3]-fit[r]*top[0])<1e-6f);
        }
        ++c.now;
        const auto held = Evaluate(h,c);
        assert(held.valid && ReversesWinding(held.reference) && !ReversesWinding(held.magazine));
        if(!fresh)AckNative(s,AmmoValue(0,1,46));
        float moved[12];
        std::memcpy(moved,c.sample.seat,48);
        moved[7] -= .15f;
        HandAtMagazine(c,h,moved);
        ++c.now;
        assert(h.Update(c,s) == Cue::None);
        HandAtMagazine(c,h,c.sample.seat);
        ++c.now;
        assert(h.Update(c,s) == Cue::Seat);
    }
    assert(AssistTurn(0.f,.4f)==.4f);
    assert(AssistTurn(0.f,.65f)>.65f);
    assert(AssistTurn(0.f,.75f)==1.f);
    assert(AssistTurn(1.f,.25f)==0.f);
    assert(AssistTurn(.3f,.3f)==.3f);
    {
        float seat[12],carrier[12];
        Identity(seat);
        const auto* tip=ManualReloadHelsing::Top();
        for(float roll:{0.f,1.5707963f,3.14159265f,4.712389f}){
            Identity(carrier);
            const float c=std::cos(roll),s=std::sin(roll);
            carrier[0]=carrier[5]=c;carrier[1]=-s;carrier[4]=s;
            carrier[3]=tip[0]-c*tip[0]+s*tip[1];
            carrier[7]=tip[1]-s*tip[0]-c*tip[1];
            assert(InSocket(seat,carrier,1.f,false,false,false,false,false,true));
        }
        Identity(carrier);
        carrier[5]=carrier[10]=-1.f;
        carrier[7]=2.f*tip[1];carrier[11]=2.f*tip[2];
        assert(!InSocket(seat,carrier,1.f,false,false,false,false,false,true));
    }
    for(const bool leftHanded : {false,true}){
        // A lowered, turned torso still uses the free hand's own shoulder.
        const EquipmentBody::Frame body{{.4f,1.1f,.2f},0.f,1.f,1,true};
        const auto shoulder=ManualReloadShoulder::Center(leftHanded);
        const auto contact=[&](EquipmentBody::Point local){
            return ManualReloadShoulder::Contains(body,body.ToTracking(local),leftHanded);
        };
        assert(contact(shoulder));
        assert(contact({shoulder.x,0.f,shoulder.z}));
        assert(!contact({-shoulder.x,shoulder.y,shoulder.z}));
        assert(!contact({shoulder.x,shoulder.y,-shoulder.z}));
        assert(!contact({shoulder.x,-.55f,shoulder.z}));
        assert(!ManualReloadShoulder::Contains({},body.ToTracking(shoulder),leftHanded));

        Handling h;Session s;auto c=Initial();
        s.Observe(c.owner,AmmoValue(0,0,46));
        assert(s.BeginExtraction(false)&&s.FinishExtraction());
        AckNative(s,AmmoValue(0,0,46));
        assert(s.Stow());
        c.pouchContactKnown=true;
        c.pouchContact=c.sample.supplyValid=contact({shoulder.x,-.55f,shoulder.z});
        h.Update(c,s);
        c.grip=true;++c.now;
        assert(h.Update(c,s)==Cue::None);
        c.pouchContact=c.sample.supplyValid=contact(shoulder);
        std::memcpy(c.sample.supply,c.sample.seat,48);
        ++c.now;
        assert(h.Update(c,s)==Cue::None);
        Grab(h,c,s);
        assert(h.HandHeld()&&s.Carried().fresh&&s.NativeAmmo().reserve==46);
    }
    {
        auto c=Initial();
        Identity(c.sample.pouch.mount);
        c.sample.pouch.mount[3]=-.4f;
        c.sample.pouch.low[0]=-.15f;
        c.sample.pouch.high[0]=.15f;
        c.sample.pouch.low[1]=-.2f;
        c.sample.pouch.high[1]=.06f;
        c.sample.pouch.low[2]=-.04f;
        c.sample.pouch.high[2]=.04f;
        c.sample.pouch.valid=true;
        c.sample.visibleReference[7]=.02f;
        for(float edge:{-.15f,.15f}){
            c.sample.visibleReference[3]=-.4f+edge;
            assert(PouchContact(c));
        }
        c.sample.visibleReference[3]=-.4f+.18f;
        assert(!PouchContact(c));
        c.sample.visibleReference[3]=-.4f;
        c.sample.supplyValid=false;
        assert(!PouchContact(c));
    }
    {
        auto a=HandFingerPose::Identity();
        const float position[]={.05f,.2f,.1f};
        auto b=HandFingerPose::Transform({0,.2f,0,std::sqrt(.96f)},position);
        float proper[12],mirrored[12];
        assert(Blend(a.m,b.m,.35f,proper));
        NativeVisualReplay::ReflectLocalX(a.m);
        NativeVisualReplay::ReflectLocalX(b.m);
        assert(Blend(a.m,b.m,.35f,mirrored));
        assert(NativeVisualReplay::ReversesWinding(mirrored));
        NativeVisualReplay::ReflectLocalX(proper);
        assert(NearPose(proper,mirrored,1e-6f,1e-6f));
        assert(InSocket(a.m,a.m,1.f,true));
        const auto unmirrored=HandFingerPose::Identity();
        assert(!InSocket(a.m,unmirrored.m,1.f,true));
    }
    // The assist extends pickup only. The original contact still takes
    // priority, and a competing control can veto the added reach.
    for (const float scale : {.25f,1.f,4.f}){
        for (const float offset : {.02f,.07f,.13f}){
            for (const bool clear : {false,true}){
                Handling h;Session s;auto c=Initial();
                c.unitsPerMetre=scale;
                c.pouchAssistClear=clear?+[](){return true;}:+[](){return false;};
                s.Observe(c.owner,AmmoValue(0,0,46));
                assert(s.BeginExtraction(false)&&s.FinishExtraction());
                AckNative(s,AmmoValue(0,0,46));
                assert(s.Stow());
                Identity(c.sample.supply);c.sample.vsv=true;
                for(unsigned row=0;row<3;++row)c.sample.supply[row*5]=scale;
                const auto* bounds=ManualReloadVSV::ShellBounds();
                c.sample.visibleReference[3]=(bounds[0]-offset)*scale;
                c.sample.visibleReference[7]=(bounds[1]+bounds[4])*.5f*scale;
                c.sample.visibleReference[11]=(bounds[2]+bounds[5])*.5f*scale;
                std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);
                h.Update(c,s);
                c.grip=true;++c.now;
                const bool expected=offset<.028f||(offset<.10f&&clear);
                assert((h.Update(c,s)==Cue::Grab)==expected);
                assert(s.NativeAmmo().reserve==46);
            }
        }
    }
    {
        const auto* kalash = ManualReloadGrip::ReferenceFromMagazine();
        const auto* vsv = ManualReloadGrip::ReferenceFromMagazine(false, false, false, true);
        const auto* bullpup = ManualReloadGrip::ReferenceFromMagazine(false, true);
        for (unsigned row = 0; row < 3; ++row) {
            // The Kalash/VSV feed axes remain upright. Dustin requested the
            // 2012 top-loading magazine reversed end-for-end from that direction.
            assert(std::abs(kalash[4 * row + 1] - vsv[4 * row + 1]) < .001f);
            assert(std::abs(kalash[4 * row + 1] + bullpup[4 * row + 2]) < .002f);
        }
        const auto* strip = ManualReloadGrip::ReferenceFromMagazine(true);
        // Dot native cartridge +Z with the measured neutral grip's eye forward.
        const float bulletForward = -.32429475f * strip[2]
            - .88230139f * strip[6] - .34114075f * strip[10];
        assert(bulletForward > .5f);
    }
    {
        // Real Steam headset sample, 2026-11-05: the natural Bastard approach
        // was rejected with MR93's reversed strip. Replay the recorded hand
        // and socket, rather than manufacturing a hand pose from the grip.
        const float reference[12] = {0.9682887792587f, 0.08277769386768f, -0.2357238531113f, -0.12646484375f, -0.04967202246189f, -0.8608956336975f, -0.506353020668f, -0.0494384765625f, -0.2448479235172f, 0.5020049214363f, -0.8294831514359f, 0.3666687011719f};
        const float seat[12] = {0.9633256196976f, 0.01682704873383f, -0.2678088247776f, 0.09683331102133f, 0.1912939548492f, 0.6568353176117f, 0.729367017746f, -0.08337995409966f, 0.1881793141365f, -0.753847360611f, 0.6295269727707f, 0.3407749533653f};
        const float oldGrip[12] = {-0.8859645724297f, -0.1314145028591f, -0.444743514061f, 0.08206094801426f, -0.0160229858011f, 0.9671114087105f, -0.2538464963436f, 0.01789245009422f, 0.4634761214256f, -0.2177730500698f, -0.8589325547218f, 0.06257525086403f};
        for (const float scale : {.5f, 1.f, 2.f}) {
            float hand[12], socket[12], before[12], after[12];
            for (unsigned i=0;i<12;++i) { hand[i]=reference[i]*scale; socket[i]=seat[i]*scale; }
            MountMultiply(hand,oldGrip,before);
            MountMultiply(hand,ManualReloadGrip::ReferenceFromMagazine(true),after);
            assert(!InSocket(socket,before,scale,true));
            assert(InSocket(socket,after,scale,true));
            // A distant corrected strip must still remain freely held.
            for(unsigned row=0;row<3;++row)after[row*4+3]+=.5f*scale;
            assert(!InSocket(socket,after,scale,true));
        }
    }
    // R3 drops from the installed gun, never from the support hand. Cover and
    // breech weapons retain their native physical access requirements.
    for(unsigned family=0;family<9;++family){
        Handling h;Session s;auto c=Initial();c.releaseEnabled=true;
        if(family==1)c.sample.strip=true;
        if(family==2)c.sample.bullpup=true;
        if(family==3)c.sample.vsv=true;
        if(family==4)c.sample.helsing=true;
        if(family==5)c.sample.hellbreath=true;
        if(family==6)c.sample.flame=true;
        if(family==7)c.sample.extended=true;
        // Family 8 is shared AKSU/Kalash class geometry.
        s.Observe(c.owner,AmmoValue());Identity(c.sample.worldSeat);
        c.sample.worldSeat[3]=7;c.sample.worldSeat[7]=8;c.sample.worldSeat[11]=9;
        c.sample.worldSeatValid=true;c.sample.visibleReference[3]=100;
        c.enabled=false; // R3 does not require support-hand availability.
        assert(h.Update(c,s)==Cue::None);c.releaseButton=true;
        assert(h.Update(c,s)==Cue::Removed);
        assert(s.Pending().action==Action::Unload&&!h.HandHeld()&&!h.Consumes());
        assert(!std::memcmp(h.ReleaseWorld(),c.sample.worldSeat,48));
        const auto sequence=s.Pending().sequence;
        c.now+=10;c.sample.worldSeat[3]=99;
        assert(h.Update(c,s)==Cue::None&&s.Pending().sequence==sequence);
        AckNative(s,AmmoValue(0,1,46));c.now+=10;
        assert(h.Update(c,s)==Cue::Drop&&s.State()==Phase::Empty);
        assert(h.ReleaseWorld()[3]==7&&h.ReleasedAt()==c.now);
        assert(h.ReleaseVelocity()[0]==0&&h.ReleaseAngular()[0]==0);
        assert(s.NativeAmmo().Total()==47&&!s.Pending().Valid());
        assert(h.Update(c,s)==Cue::None); // held button cannot repeat
    }
    for(unsigned reason=0;reason<8;++reason){
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());
        c.releaseEnabled=true;Identity(c.sample.worldSeat);c.sample.worldSeatValid=true;
        h.Update(c,s);c.releaseButton=true;
        if(reason==0)c.releaseEnabled=false;
        if(reason==1)c.presentationReady=false;
        if(reason==2)c.trigger=true;
        if(reason==3)c.sample.worldSeatValid=false;
        if(reason==4)c.sample.worldSeat[0]=0;
        if(reason==5){++c.owner.weapon;s.Observe(c.owner,AmmoValue());}
        if(reason==6)c.sample.valid=false;
        if(reason==7)c.enabled=c.releaseEnabled=false;
        assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid());
        c.enabled=c.releaseEnabled=c.presentationReady=c.sample.valid=c.sample.worldSeatValid=true;
        c.trigger=false;Identity(c.sample.worldSeat);
        assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid()); // no deferred click
        c.releaseButton=false;h.Update(c,s);c.releaseButton=true;
        assert(h.Update(c,s)==Cue::Removed);
    }
    for(bool tikhar:{false,true}){
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());
        c.sample.tikhar=tikhar;c.sample.beltBox=!tikhar;c.releaseEnabled=true;
        Identity(c.sample.worldSeat);c.sample.worldSeatValid=true;
        h.Update(c,s);c.releaseButton=true;
        assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid()); // cannot pass a closed cover
    }
    for(bool tikhar:{false,true})for(float scale:{.8f,1.2f}){
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());
        c.sample.tikhar=tikhar;c.sample.beltBox=!tikhar;
        c.sample.receiver[0]=-scale;c.sample.receiver[5]=c.sample.receiver[10]=scale;
        const auto* b=tikhar?ManualReloadTikhar::LeafBounds(true):ManualReloadAbzats::LeafBounds(true);
        c.sample.visibleReference[3]=-b[3]*scale-.065f;
        c.sample.visibleReference[7]=(b[1]+b[4])*.5f*scale;
        c.sample.visibleReference[11]=(b[2]+b[5])*.5f*scale;
        std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);
        h.Update(c,s);c.grip=true;assert(h.Update(c,s)==Cue::None);
        c.grip=false;h.Update(c,s);
        c.sample.visibleReference[3]+=.010f;
        std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);
        c.grip=true;assert(h.Update(c,s)==Cue::Grab&&h.State()==Mode::Latch);
    }
    {
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());
        c.presentationReady=false;c.sample.valid=false;
        assert(h.Update(c,s)==Cue::None); // ownership precedes the receiver draw
        c.presentationReady=true;c.sample.valid=true;c.sample.beltBox=true;
        const auto* b=ManualReloadAbzats::LeafBounds(true);
        for(unsigned i=0;i<3;++i)c.sample.visibleReference[i*4+3]=(b[i]+b[i+3])*.5f;
        assert(h.Update(c,s)==Cue::None);
        c.grip=true;
        assert(h.Update(c,s)==Cue::Grab&&h.State()==Mode::Latch);
    }
    {
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());
        c.releaseEnabled=true;Identity(c.sample.worldSeat);c.sample.worldSeatValid=true;
        h.Update(c,s);c.releaseButton=true;assert(h.Update(c,s)==Cue::Removed);
        Ack failed;failed.owner=c.owner;failed.sequence=s.Pending().sequence;
        assert(!s.Acknowledge(failed));assert(h.Update(c,s)==Cue::None);
        assert(h.State()==Mode::None&&s.State()==Phase::Ready); // no prop on failed transfer
    }
    {
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue(0,0,12));
        c.releaseEnabled=true;Identity(c.sample.worldSeat);c.sample.worldSeatValid=true;
        h.Update(c,s);c.releaseButton=true;assert(h.Update(c,s)==Cue::Removed);
        AckNative(s,AmmoValue(0,0,12));assert(h.Update(c,s)==Cue::Drop);
        assert(s.State()==Phase::Empty&&s.NativeAmmo().Total()==12);
        // A fresh unit still uses the original free-carry and seating path.
        c.enabled=true;c.releaseButton=false;std::memcpy(c.sample.visibleReference,c.sample.supply,48);
        c.sample.visibleReference[7]-=.11f;c.sample.visibleReference[11]+=.035f;
        c.grip=false;h.Update(c,s);c.grip=true;assert(h.Update(c,s)==Cue::Grab);
        assert(h.HandHeld()&&s.State()==Phase::Held&&s.Carried().amount==12);
        HandAtMagazine(c,h,c.sample.supply);
        c.releaseButton=true;assert(h.Update(c,s)==Cue::None&&h.HandHeld());
    }

    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();c.sample.strip=true;
        c.sample.visibleReference[3]=-.08f;c.sample.visibleReference[7]=.005f;c.sample.visibleReference[11]=.085f;
        std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);Grab(h,c,s);
        assert(h.IsStrip()&&h.HasMagazine()&&s.State()==Phase::AwaitUnload);
        assert(ManualReloadVisual::Near(h.Attachment(),ManualReloadGrip::ReferenceFromMagazine(true)));
        AckNative(s,AmmoValue(0,1,46));float distant[12];Identity(distant);distant[3]=.5f;
        HandAtMagazine(c,h,distant);assert(h.Update(c,s)==Cue::None&&h.HandHeld());
        HandAtMagazine(c,h,c.sample.seat);c.sample.strip=false;
        assert(h.Update(c,s)==Cue::None&&h.HandHeld()&&!s.Pending().Valid());
        c.sample.strip=true;assert(h.Update(c,s)==Cue::Seat&&s.Pending().action==Action::Load);
    }
    for(bool full:{false,true}){
        Handling h;Context c;Session s;StartBolt(h,c,s,true);assert(h.IsStrip());
        const auto* axis=ManualReloadBolt::PullAxis(true);const float travel=full?ManualReloadGuide::Travel(true):.02f;
        c.now+=100;for(unsigned r=0;r<3;++r)c.sample.rawReference[r*4+3]+=axis[r]*travel;
        CompleteSample(c,Evaluate(h,c));assert(std::abs(c.sample.boltDistance-travel)<.000001f);
        h.Update(c,s);c.grip=false;const auto released=c.now;h.Update(c,s);assert(h.State()==Mode::BoltReturn);
        for(unsigned elapsed:{0u,31u,95u,153u,224u}){
            c.now=released+elapsed;const auto render=Evaluate(h,c);
            assert(render.valid&&std::abs(render.boltDistance-travel*ManualReloadBolt::ReturnFraction(elapsed,true))<.000001f);
            if(elapsed==95)assert(render.boltDistance<0); // Native forward rebound is visual, not extra ammo.
            CompleteSample(c,render);assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid());
        }
        c.now=released+ManualReloadBolt::ReturnDuration(true);CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==(full?Cue::Cycle:Cue::None));assert(s.Pending().Valid()==full);
    }
    for(bool full:{false,true}){
        Handling h;Context c;Session s;StartBolt(h,c,s,false,.045f);
        assert(Evaluate(h,c).boltDistance==0 && !s.Pending().Valid());
        c.now+=100;c.sample.rawReference[11]-=full?ManualReloadGuide::BoltTravel:.03f;
        CompleteSample(c,Evaluate(h,c));h.Update(c,s);assert(!s.Pending().Valid());
        c.grip=false;const auto released=c.now;assert(h.Update(c,s)==Cue::None);
        assert(h.State()==Mode::BoltReturn&&!h.Consumes());
        const float start=c.sample.boltDistance;
        for(unsigned elapsed:{0u,16u,50u,99u,115u}){
            c.now=released+elapsed;const auto render=Evaluate(h,c);
            assert(render.valid&&!render.hand&&!render.guide);
            assert(std::abs(render.boltDistance-start*ManualReloadBolt::ReturnFraction(elapsed))<.000001f);
            CompleteSample(c,render);assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid());
        }
        c.now=released+116;CompleteSample(c,Evaluate(h,c));c.sample.guideVisible=false;
        assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid());
        c.sample.guideVisible=true;c.presentationReady=false;assert(h.Update(c,s)==Cue::None);
        c.presentationReady=true;assert(h.Update(c,s)==(full?Cue::Cycle:Cue::None));assert(h.State()==Mode::None);
        if(full){assert(s.Pending().amount==30);AckNative(s,AmmoValue(29,1,16));assert(s.NativeAmmo().Total()==46);}
        else assert(s.State()==Phase::NeedsCycle&&!s.Pending().Valid());
        assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid());
    }
    { // Only a completed visible full stroke can arm a released cycle.
        Handling h;Context c;Session s;StartBolt(h,c,s);c.now+=100;c.sample.rawReference[11]-=ManualReloadGuide::BoltTravel;
        CompleteSample(c,Evaluate(h,c));c.sample.guideVisible=false;h.Update(c,s);c.grip=false;h.Update(c,s);
        c.now+=116;CompleteSample(c,Evaluate(h,c));assert(h.Update(c,s)==Cue::None&&s.State()==Phase::NeedsCycle&&!s.Pending().Valid());
    }
    { // A final held render sample may arrive on the release input tick.
        Handling h;Context c;Session s;StartBolt(h,c,s);c.now+=100;c.sample.rawReference[11]-=ManualReloadGuide::BoltTravel;
        CompleteSample(c,Evaluate(h,c));c.grip=false;h.Update(c,s);c.now+=116;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::Cycle&&s.Pending().amount==30);
    }
    { // Menu/tracking/owner invalidation cannot queue a delayed load.
        Handling h;Context c;Session s;StartBolt(h,c,s);c.now+=100;c.sample.rawReference[11]-=ManualReloadGuide::BoltTravel;
        CompleteSample(c,Evaluate(h,c));h.Update(c,s);c.grip=false;h.Update(c,s);c.enabled=false;c.now+=200;
        assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid()&&h.State()==Mode::None);
        c.enabled=true;assert(h.Update(c,s)==Cue::None&&!s.Pending().Valid());
    }
    { // Wrist rotation does not rotate the mechanical axis or cancel ownership.
        Handling h;Context c;Session s;StartBolt(h,c,s);c.now+=100;
        c.sample.rawReference[0]=-1;c.sample.rawReference[10]=-1;c.sample.rawReference[11]-=ManualReloadGuide::BoltTravel;
        const auto render=Evaluate(h,c);assert(render.rotationError<.00001f&&render.targetReference[0]==-1);
        CompleteSample(c,render);c.sample.guidePositionError=.2f;c.sample.guideRotationError=3;
        assert(h.Update(c,s)==Cue::None&&h.State()==Mode::Bolt);
    }
    { // Native closing curve is monotonic and stops, independent of refresh rate.
        float previous=1;for(unsigned ms=0;ms<300;++ms){const float x=ManualReloadBolt::ReturnFraction(ms);assert(x>=0&&x<=previous);previous=x;}
        assert(ManualReloadBolt::ReturnFraction(0)==1&&ManualReloadBolt::ReturnFraction(116)==0);
        const auto* datum=ManualReloadBolt::HandleDatum();assert(datum[3]>=.03955078125f&&datum[3]<=.041748046875f);
        assert(datum[7]>=.0113525390625f&&datum[7]<=.0223388671875f&&datum[11]>=.0025634765625f&&datum[11]<=.00732421875f);
    }
    for(bool seated:{false,true}){
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue(0,0,46));
        assert(s.BeginExtraction(false)&&s.FinishExtraction());AckNative(s,AmmoValue(0,0,46));
        assert(s.Stow());
        if(seated){assert(s.PickUpFresh()&&s.BeginInsertion()&&s.FinishInsertion());assert(s.State()==Phase::NeedsCycle);}
        auto c=Initial();c.enabled=false;c.grip=true;
        h.Update(c,s);assert(!h.Consumes()); // an idle empty/chamber session never owned this grip
    }
    {
        Handling h;Session s;auto c=Initial();c.enabled=false;c.grip=true;
        h.Update(c,s);assert(!h.Consumes()); // another tool/unsupported gun owns grip
        s.Observe(OwnerValue(),AmmoValue());h.Update(c,s);assert(!h.Consumes());
        c.enabled=true;h.Update(c,s);assert(!h.Consumes()&&s.State()==Phase::Ready);
        Grab(h,c,s);assert(h.Consumes()&&s.State()==Phase::AwaitUnload);
        c.enabled=false;h.Update(c,s);assert(h.Consumes()&&s.State()==Phase::Ready&&!s.Pending().Valid());
        c.grip=false;h.Update(c,s);assert(!h.Consumes());
        c.grip=true;h.Update(c,s);assert(!h.Consumes());
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();c.grip=true;assert(h.Update(c,s)==Cue::None);assert(s.State()==Phase::Ready);
        c.grip=false;h.Update(c,s);c.grip=true;c.trigger=true;assert(h.Update(c,s)==Cue::None);assert(s.State()==Phase::Ready);
        c.trigger=false;assert(h.Update(c,s)==Cue::None);Grab(h,c,s);assert(s.State()==Phase::AwaitUnload&&h.HasMagazine());
        assert(h.State()==Mode::Carry&&s.Pending().action==Action::Unload);
        AckNative(s,AmmoValue(0,1,46));assert(s.State()==Phase::Held);
        HandAtMagazine(c,h,c.sample.seat);c.now+=100;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::None&&s.State()==Phase::Held); // original must clear first
        float away[12];std::memcpy(away,c.sample.seat,48);away[3]+=.1f;HandAtMagazine(c,h,away);assert(h.Update(c,s)==Cue::None);
        HandAtMagazine(c,h,c.sample.seat);c.sample.magazine[7]-=.05f;
        assert(h.Update(c,s)==Cue::Seat&&c.grip);assert(s.State()==Phase::AwaitLoad);
        AckNative(s,AmmoValue());assert(h.Consumes());c.now+=200;c.grip=false;h.Update(c,s);assert(!h.Consumes()&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();Grab(h,c,s);
        const auto sequence=s.Pending().sequence;float release[12];std::memcpy(release,c.sample.seat,48);release[3]+=.3f;
        HandAtMagazine(c,h,release);c.grip=false;h.Update(c,s);const auto releasedAt=h.ReleasedAt();
        assert(h.State()==Mode::Carry&&s.State()==Phase::AwaitUnload&&s.Pending().sequence==sequence);
        // Release before native acknowledgement waits for that exact receipt.
        // It never cancels the already queued unload or invents a second refund.
        HandAtMagazine(c,h,c.sample.seat);c.now+=100; // moving after release cannot change the drop to a seat
        AckNative(s,AmmoValue(0,1,46));assert(h.Update(c,s)==Cue::Drop);
        assert(h.ReleasedAt()==releasedAt&&!std::memcmp(release,h.ReleaseWorld(),48));
        c.now+=200;h.Update(c,s);assert(s.State()==Phase::Empty&&s.NativeAmmo().Total()==47&&!h.Consumes());
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue(0,0,46));assert(s.BeginExtraction(false)&&s.FinishExtraction());AckNative(s,AmmoValue(0,0,46));assert(s.Stow());
        auto c=Initial();std::memcpy(c.sample.rawReference,c.sample.supply,48);c.sample.rawReference[7]-=.11f;c.sample.rawReference[11]+=.035f;std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
        Grab(h,c,s);assert(s.State()==Phase::Held&&s.Carried().amount==30&&s.NativeAmmo().reserve==46&&!s.Pending().Valid());
        HandAtMagazine(c,h,c.sample.seat);c.now+=100;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::Seat&&c.grip);assert(s.State()==Phase::NeedsCycle&&!s.Pending().Valid());
        c.grip=false;c.now+=200;h.Update(c,s);Identity(c.sample.boltHome);c.sample.boltHome[3]=.04f;c.sample.boltHome[7]=.02f;c.sample.boltHome[11]=-.03f;c.sample.boltValid=true;
        std::memcpy(c.sample.rawReference,c.sample.boltHome,48);std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);c.grip=true;assert(h.Update(c,s)==Cue::Grab);assert(h.State()==Mode::Bolt);
        c.now+=100;c.sample.rawReference[11]-=ManualReloadGuide::BoltTravel;CompleteSample(c,Evaluate(h,c));c.sample.guideVisible=false;assert(h.Update(c,s)==Cue::None);
        c.sample.guideVisible=true;h.Update(c,s);assert(!s.Pending().Valid());c.sample.rawReference[11]+=ManualReloadGuide::BoltTravel;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::Cycle&&s.Pending().amount==30);AckNative(s,AmmoValue(29,1,16));assert(s.NativeAmmo().Total()==46&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();
        c.presentationReady=false;h.Update(c,s);c.grip=true;assert(h.Update(c,s)==Cue::None&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();Grab(h,c,s);
        const auto sequence=s.Pending().sequence;c.presentationReady=false;c.now+=500;h.Update(c,s);
        assert(h.State()==Mode::Carry&&s.State()==Phase::AwaitUnload&&s.Pending().sequence==sequence);
        AckNative(s,AmmoValue(0,1,46));h.Update(c,s);assert(s.State()==Phase::Held);
        c.grip=false;assert(h.Update(c,s)==Cue::Drop&&s.State()==Phase::Empty&&!s.Pending().Valid());
        assert(s.NativeAmmo().Total()==47);
        c.enabled=false;h.Update(c,s);assert(s.State()==Phase::Ready&&s.NativeAmmo().Total()==47);
    }
    for(float scale:{.5f,1.f,2.f}){
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();
        for(float* m:{c.sample.seat,c.sample.rawReference,c.sample.visibleReference})
            for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col)m[r*4+col]*=scale;
        Grab(h,c,s);assert(h.State()==Mode::Carry&&s.Pending().action==Action::Unload);
        const auto sequence=s.Pending().sequence;
        for(unsigned i=0;i<48;++i){
            float magazine[12];assert(ManualReloadGuide::RockPose(c.sample.seat,float(i)*.19f,magazine));
            magazine[3]+=(i%2?1.f:-1.f)*.35f;magazine[7]-=.15f+float(i)*.02f;magazine[11]+=(i%3?1.f:-1.f)*.45f;
            HandAtMagazine(c,h,magazine);c.now+=20;auto rendered=Evaluate(h,c);
            assert(rendered.valid&&!rendered.guide&&NearPose(rendered.magazine,magazine,.00001f,.001f));
            CompleteSample(c,rendered);h.Update(c,s);
            assert(h.State()==Mode::Carry&&!h.ReturningAttached()&&s.Pending().sequence==sequence);
        }
        AckNative(s,AmmoValue(0,1,46));
        for(unsigned axis=0;axis<3;++axis)for(float direction:{-1.f,1.f}){
            float magazine[12];std::memcpy(magazine,c.sample.seat,48);magazine[axis*4+3]+=direction*.5f;
            HandAtMagazine(c,h,magazine);c.now+=20;const auto rendered=Evaluate(h,c);CompleteSample(c,rendered);h.Update(c,s);
            assert(rendered.valid&&!rendered.guide&&NearPose(rendered.magazine,magazine,.00001f,.001f));
            assert(h.State()==Mode::Carry&&s.State()==Phase::Held&&!s.Pending().Valid());
        }
    }
    {
        const auto i=HandFingerPose::Identity();float out[12];assert(Blend(i.m,i.m,0,out)&&!std::memcmp(out,i.m,48));
        float displaced[12];std::memcpy(displaced,i.m,48);displaced[3]=.025f;
        assert(!NearPose(i.m,displaced,.002f));assert(NearPose(i.m,i.m,.002f));
        for(float scale:{.5f,1.f,2.f}){float m[12];std::memcpy(m,i.m,48);m[0]=m[5]=m[10]=scale;float hand[12];std::memcpy(hand,i.m,48);hand[7]=-.11f*scale;hand[11]=.035f*scale;
            ManualReloadGuide::RockGrab grab;assert(grab.Capture(hand,m));float rockPose[12],inverse[12],target[12];assert(ManualReloadGuide::RockPose(m,.2f,rockPose));assert(MountInverse(grab.Attachment(),inverse));MountMultiply(rockPose,inverse,target);
            const auto p=grab.Project(m,target);assert(p.valid&&std::abs(p.angle-.2f)<.000001f&&p.positionError<.000001f);
            assert(Blend(m,rockPose,.5f,out));assert(std::abs(Scale(out)-scale)<.000001f);
        }
    }

    { // Menus/tracking loss preserve physical possession; switching only rebinds native state.
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());Grab(h,c,s);AckNative(s,AmmoValue(0,1,46));h.Update(c,s);
        const auto unit=s.Carried();c.carryEnabled=true;c.carrySuspended=true;c.enabled=false;c.grip=false;c.sample.valid=false;c.now+=5000;
        assert(h.Update(c,s)==Cue::None&&h.HasMagazine()&&s.State()==Phase::Held&&s.NativeAmmo().reserve==46);
        auto other=c.owner;other.weapon=44;other.configuration=45;auto foreign=AmmoValue(14,1,8);foreign.stock=88;s.Observe(other,foreign);c.owner=other;c.retainedUnit=unit;
        c.carrySuspended=false;c.sample.valid=true;c.grip=true;assert(h.Update(c,s)==Cue::None&&h.HasMagazine());
        float free[12];Identity(free);free[3]=1.2f;free[7]=-.8f;free[11]=-.5f;HandAtMagazine(c,h,free);assert(h.Update(c,s)==Cue::None&&h.HasMagazine());
        c.grip=false;assert(h.Update(c,s)==Cue::Drop&&!h.HasMagazine());assert(s.NativeAmmo().magazine==14&&s.NativeAmmo().reserve==8&&!s.Pending().Valid());
    }
    { // Switching back to the emptied Kalash permits seating without a second unload/refund.
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());Grab(h,c,s);AckNative(s,AmmoValue(0,1,46));h.Update(c,s);const auto unit=s.Carried();const auto original=c.owner;
        auto other=original;other.weapon=33;auto foreign=AmmoValue(14,1,6);foreign.stock=99;s.Observe(other,foreign);c.owner=other;c.retainedUnit=unit;c.carryEnabled=true;c.enabled=false;
        assert(h.Update(c,s)==Cue::None&&h.HasMagazine());auto returned=original;++returned.viewGeneration;s.Observe(returned,AmmoValue(0,1,46));assert(s.RestoreEmptyMagazine());c.owner=returned;c.enabled=true;
        float clear[12];std::memcpy(clear,c.sample.seat,48);clear[3]+=.1f;HandAtMagazine(c,h,clear);assert(h.Update(c,s)==Cue::None);
        HandAtMagazine(c,h,c.sample.seat);c.grip=false;assert(h.Update(c,s)==Cue::Seat&&s.State()==Phase::AwaitLoad&&s.Pending().amount==29&&s.Pending().owner==returned);
        AckNative(s,AmmoValue());assert(s.NativeAmmo().Total()==47);
    }
    { // A retained unit cannot seat into a loaded gun or a different ammunition pool.
        Session s;auto owner=OwnerValue();auto ammo=AmmoValue(0,1,3);s.Observe(owner,ammo);Unit unit;unit.stock=8;unit.type=0;unit.amount=29;
        assert(s.AdoptHeld(owner,ammo,unit)&&s.Carried().amount==3&&s.NativeAmmo().reserve==3&&!s.Pending().Valid());s.Abort();
        ammo.magazine=2;s.Observe(owner,ammo);assert(!s.AdoptHeld(owner,ammo,unit));ammo.magazine=0;unit.stock=90;assert(!s.AdoptHeld(owner,ammo,unit));
    }
    { // A seated magazine survives native owner rebinding without bypassing the bolt.
        auto owner=OwnerValue();Unit unit;unit.stock=8;unit.amount=30;unit.type=0;unit.fresh=true;Session s;auto ammo=AmmoValue(0,0,46);s.Observe(owner,ammo);
        assert(s.RestoreSeated(owner,ammo,unit)&&s.State()==Phase::NeedsCycle&&!s.Pending().Valid());s.Invalidate();++owner.viewGeneration;s.Observe(owner,ammo);
        assert(s.RestoreSeated(owner,ammo,unit)&&s.State()==Phase::NeedsCycle&&!s.Pending().Valid());assert(s.FinishCycle());AckNative(s,AmmoValue(29,1,16));assert(s.NativeAmmo().Total()==46);
        s.Abort();ammo=AmmoValue(0,1,46);s.Observe(owner,ammo);assert(s.RestoreSeated(owner,ammo,unit)&&s.State()==Phase::AwaitLoad&&s.Pending().amount==30);
    }

    { // The next magazine can be acquired immediately after release, with no return-hand lockout.
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());Grab(h,c,s);AckNative(s,AmmoValue(0,1,46));h.Update(c,s);
        float release[12];Identity(release);release[3]=.6f;HandAtMagazine(c,h,release);c.grip=false;assert(h.Update(c,s)==Cue::Drop&&!h.Consumes());
        std::memcpy(c.sample.visibleReference,c.sample.supply,48);c.sample.visibleReference[7]-=.11f;c.sample.visibleReference[11]+=.035f;std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);c.now+=10;c.grip=true;
        assert(h.Update(c,s)==Cue::Grab&&h.HasMagazine()&&s.Carried().fresh);
    }
    { // Approved physical snap volume, independent of palm radius and mesh scale.
        const auto identity=HandFingerPose::Identity();
        for(float units:{.25f,.5f,1.f,2.f,4.f})for(float meshScale:{.5f,1.f,2.f}){
            float seat[12],magazine[12];std::memcpy(seat,identity.m,48);seat[0]=seat[5]=seat[10]=meshScale;
            for(unsigned axis=0;axis<3;++axis)for(float direction:{-1.f,1.f}){
                std::memcpy(magazine,seat,48);magazine[axis*4+3]=direction*.0599f*units;assert(InSocket(seat,magazine,units));
                magazine[axis*4+3]=direction*.0601f*units;assert(!InSocket(seat,magazine,units));
            }
            for(float degrees:{59.9f,60.1f,180.f}){
                const float angle=degrees*3.14159265358979323846f/180;std::memcpy(magazine,seat,48);
                magazine[0]=magazine[10]=cosf(angle)*meshScale;magazine[2]=sinf(angle)*meshScale;magazine[8]=-sinf(angle)*meshScale;
                constexpr float top[]={-.00018310546875f,-.0018310546875f,.00933837890625f};
                for(unsigned r=0;r<3;++r)for(unsigned col=0;col<3;++col)magazine[r*4+3]+=(seat[r*4+col]-magazine[r*4+col])*top[col];
                assert(InSocket(seat,magazine,units)==(degrees<60.f));
            }
        }
    }
    {
        // Dustin identified MR31/MR32 as upright but front/back reversed.
        // Keep the measured long-axis direction and reverse its front vector.
        const auto* grasp=ManualReloadGrip::ReferenceFromMagazine();
        const float priorTop[3]={0,-1,0},priorFront[3]={0.8763249104f,0,-0.4817205118f};
        float topDot=0,frontDot=0;
        for(unsigned row=0;row<3;++row){topDot+=grasp[row*4+1]*priorTop[row];frontDot+=grasp[row*4+2]*priorFront[row];}
        assert(topDot>.99999f&&frontDot<-.99999f);
        // Approach orientation never becomes the carried orientation. Original
        // and fresh acquisitions share one measured grasp and retain mesh scale.
        for(bool fresh:{false,true})for(float scale:{.5f,1.f,2.f})for(float angle:{0.f,1.f,3.14159265f}){
            Handling h;Session s;s.Observe(OwnerValue(),fresh?AmmoValue(0,1,46):AmmoValue());
            if(fresh)assert(s.RestoreEmptyMagazine());
            auto c=Initial();const auto identity=HandFingerPose::Identity();
            std::memcpy(c.sample.seat,identity.m,48);std::memcpy(c.sample.supply,identity.m,48);
            c.sample.seat[0]=c.sample.seat[5]=c.sample.seat[10]=scale;
            c.sample.supply[0]=c.sample.supply[5]=c.sample.supply[10]=scale;
            c.sample.visibleReference[0]=cosf(angle);c.sample.visibleReference[2]=sinf(angle);
            c.sample.visibleReference[8]=-sinf(angle);c.sample.visibleReference[10]=cosf(angle);
            c.sample.visibleReference[7]=-.11f*scale;c.sample.visibleReference[11]=.035f*scale;
            std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);Grab(h,c,s);
            const auto* expected=ManualReloadGrip::ReferenceFromMagazine();
            for(unsigned i=0;i<12;++i)assert(std::abs(h.Attachment()[i]-expected[i]*scale)<.000001f);
        }
        float curls[5];ManualReloadGrip::Curls(curls);for(float v:curls)assert(v>=0&&v<=1);
    }
    std::puts("PASS: canonical original/fresh grasp independent of pickup angle, grip edges, free extraction, one unload, delayed acknowledgement, tactical/empty bolt sequences, automatic 6 cm / 60 degree seating, original clearance arming, no reacquisition while grip remains held, scaled snap boundaries");
}
