#include "../ThirdParty/3Dmigoto/DirectX11/BodyThrowableGrab.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowables.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableSpace.h"
#include <cstdio>
#include <cstdlib>
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"body grab check %u failed\n",checks);std::exit(1);}}
int main(){
    for(unsigned item=0;item<4;++item){
        const float* bounds=BodyThrowableHeldGeometry::PickupBounds(item);
        float box[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        for(unsigned r=0;r<3;++r)box[r*4+3]=(bounds[r]+bounds[r+3])*.5f;
        const EquipmentBody::Point half={.01f,.01f,.01f};
        Check(BodyThrowableGrab::Hit(item,box,half));
        Check(BodyThrowableGrab::CentreDistanceSquared(item,box)==0);
        box[3]+=.02f;
        Check(std::abs(BodyThrowableGrab::CentreDistanceSquared(item,box)-.0004f)<1e-7f);
        box[3]-=.02f;
        box[0]=box[5]=0;box[1]=-1;box[4]=1;Check(BodyThrowableGrab::Hit(item,box,half));
        for(unsigned axis=0;axis<3;++axis){const float prior=box[axis*4+3];box[axis*4+3]=bounds[axis+3]+.0101f;
            Check(!BodyThrowableGrab::Hit(item,box,half));box[axis*4+3]=prior;}
        box[11]=NAN;Check(!BodyThrowableGrab::Hit(item,box,half));
    }
    float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    Check(!BodyThrowableGrab::Hit(4,identity,{.01f,.01f,.01f}));
    for(unsigned h=0;h<2;++h)for(unsigned i=0;i<4;++i)
        Check(PhysicalThrowables::RigidAffine(BodyThrowableHeldGeometry::ReferenceFromItem(h,i)));
    // First milestone releases/returns are reservations only, including a knife
    // released away from its holder. No native stock request may be generated.
    Check(BodyThrowableHeldGeometry::AvailableItems(1)==1);
    Check(BodyThrowableHeldGeometry::AvailableItems(2)==14);
    Check(BodyThrowableHeldGeometry::AvailableItems(3)==15);
    Check(BodyThrowableHeldGeometry::GripProfile(0)==0);
    Check(BodyThrowableHeldGeometry::GripProfile(1)==1);
    Check(BodyThrowableHeldGeometry::GripProfile(2)==1);
    Check(BodyThrowableHeldGeometry::GripProfile(3)==1);
    Check(BodyThrowableHeldGeometry::GripProfile(4)==2);
    for(unsigned h=0;h<2;++h)for(unsigned item=0;item<4;++item){
        PhysicalThrowables::Interaction interaction;PhysicalThrowables::Context c;
        c.enabled=true;c.player=1;c.epoch=1;c.known=15;for(auto& count:c.counts)count=3;
        c.devices[0]=1;c.devices[1]=2;for(auto& hand:c.hands){hand.valid=hand.free=true;}
        interaction.Update(c);interaction.Update(c);c.hands[h].contact=int(item);c.hands[h].grip=true;
        Check(interaction.Update(c).action==PhysicalThrowables::Action::Acquire);
        Check(interaction.Owner()==int(h)&&interaction.DisplayCount(item,3)==2);
        c.hands[h].contact=-1;Check(interaction.Update(c).action==PhysicalThrowables::Action::None);
        c.hands[h].grip=false;const auto event=interaction.Update(c);
        Check(event.action==PhysicalThrowables::Action::Return||event.action==PhysicalThrowables::Action::Cancel);
        Check(interaction.Owner()<0&&!interaction.Pending()&&interaction.DisplayCount(item,3)==3);
    }
    for(unsigned donor=0;donor<2;++donor){
        using namespace PhysicalThrowables;
        Interaction interaction;
        Context c;
        c.enabled=true;c.player=1;c.epoch=1;c.known=2;c.counts[1]=3;
        c.devices[0]=1;c.devices[1]=2;
        for(auto& hand:c.hands)hand.valid=hand.free=true;
        const unsigned recipient=1-donor;
        auto& from=c.hands[donor];auto& to=c.hands[recipient];
        interaction.Update(c);
        from.grip=true;from.contact=1;
        Check(interaction.Update(c).action==Action::Acquire);
        to.grip=true;
        Check(interaction.Update(c).action==Action::None);
        to.transferContact=true;
        Check(interaction.Update(c).action==Action::None);
        to.grip=false;
        interaction.Update(c);
        to.grip=true;to.trigger=true;
        Check(interaction.Update(c).action==Action::Transfer);
        Check(interaction.Owner()==int(recipient)&&!interaction.Armed()&&interaction.DisplayCount(1,3)==2);
        from.grip=false;
        Check(interaction.Update(c).action==Action::None);
        to.trigger=false;
        interaction.Update(c);
        to.trigger=true;
        Check(interaction.Update(c).action==Action::Arm);
        from.grip=true;from.transferContact=true;
        Check(interaction.Update(c).action==Action::None&&interaction.Owner()==int(recipient));
    }
    std::printf("Body throwable pickup: %u checks passed\n",checks);
}
