#include "../ThirdParty/3Dmigoto/DirectX11/ManualReload.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadPouchReserve.h"
#include <cassert>
#include <cstdio>
using namespace ManualReload;
static Owner OwnerOne(){Owner o;o.player=1;o.equipment=2;o.weapon=3;o.configuration=4;o.inventoryReference=5;o.epoch=6;return o;}
static Ammo Rounds(unsigned mag,unsigned chamber,unsigned reserve){Ammo a;a.stock=7;a.magazine=mag;a.chamber=chamber;a.reserve=reserve;a.capacity=30;return a;}
static Ack NativeAck(const Session& s,const Ammo& before,const Ammo& after){Ack a;a.owner=s.Identity();a.sequence=s.Pending().sequence;a.issued=a.verified=true;a.before=before;a.after=after;return a;}
static void Remove(Session& s){
    const auto before=s.NativeAmmo();assert(s.BeginExtraction(false));assert(s.BlocksFire());assert(s.FinishExtraction());
    auto after=before;after.reserve+=after.magazine;after.magazine=0;
    assert(s.Acknowledge(NativeAck(s,before,after)));assert(s.State()==Phase::Held);
}
int main(){
    const auto owner=OwnerOne();
    { // Pouch contents follow physical ownership until the native debit.
        using namespace ReloadPouchReserve;
        Session s;assert(s.Observe(owner,Rounds(20,1,76)));
        Remove(s);
        auto ammo=s.NativeAmmo();
        assert(Available(ammo,ammo.StockFor(0),s,owner)==76);
        assert(s.Stow()&&s.PickUpFresh());
        assert(Available(ammo,ammo.StockFor(0),s,owner)==66);
        assert(s.BeginInsertion()&&s.FinishInsertion());
        assert(Available(ammo,ammo.StockFor(0),s,owner)==66);
        assert(Available(ammo,{8,17},s,owner)==17);
        const auto after=Rounds(30,1,66);
        assert(s.Acknowledge(NativeAck(s,ammo,after)));
        assert(Available(after,after.StockFor(0),s,owner)==66);
        const auto packed=Split(66,30);
        assert(packed.full==2&&packed.partial==6&&Split(66,1).full==66&&Split(0,30).full==0);
        const auto magazines=Arrange(.028f,.125f,.189f,1,false);
        const auto shells=Arrange(.03113f,.03113f,.07288f,1,true);
        assert(magazines.Slots()==5&&shells.Slots()==21);
        for(const auto& carrier:{magazines,shells}){
            assert(carrier.Slots()<=MaxCarrierSlots);
            for(unsigned i=0;i<carrier.Slots();++i){
                float x,y,z;carrier.Slot(i,x,y,z);
                assert(std::abs(x)<=carrier.spacing*(carrier.columns-1)*.5f&&y<=0&&z>=0);
                for(unsigned j=0;j<i;++j){
                    float otherX,otherY,otherZ;carrier.Slot(j,otherX,otherY,otherZ);
                    assert(x!=otherX||y!=otherY||z!=otherZ);
                }
            }
        }
    }
    { // A pending transaction cannot follow a replacement owner or view.
        for(unsigned member=0;member<9;++member){
            auto stale=owner;
            switch(member){case 0:++stale.player;break;case 1:++stale.equipment;break;
            case 2:++stale.weapon;break;case 3:++stale.configuration;break;
            case 4:++stale.inventoryReference;break;case 5:++stale.epoch;break;
            case 6:++stale.lifetime;break;case 7:++stale.recenter;break;
            case 8:++stale.viewGeneration;break;}
            Session s;assert(s.Observe(owner,Rounds(1,1,7)));
            assert(s.BeginExtraction(false)&&s.FinishExtraction());
            auto ack=NativeAck(s,Rounds(1,1,7),Rounds(0,1,8));
            ack.owner=stale;
            assert(!s.Acknowledge(ack));
        }
    }
    { // A partial original does not cap the fresh supply; only reserve does.
        for(unsigned reserve : {0u,20u,21u,60u}){
            Session s;assert(s.Observe(owner,Rounds(9,1,reserve)));Remove(s);
            assert(s.Carried().amount==9&&!s.Carried().fresh);
            assert(s.Stow()&&s.PickUpFresh());
            const unsigned expected=reserve<21?reserve+9:30;
            assert(s.Carried().fresh&&s.Carried().amount==expected);
            assert(s.BeginInsertion()&&s.FinishInsertion());
            assert(s.Pending().amount==expected);
            assert(s.Acknowledge(NativeAck(s,Rounds(0,1,reserve+9),Rounds(expected,1,reserve+9-expected))));
            assert(s.NativeAmmo().magazine==expected&&s.NativeAmmo().Total()==reserve+10);
        }
    }
    { // Actual tactical conservation and chamber preservation, including reuse.
        Session s;assert(s.Observe(owner,Rounds(29,1,17)));assert(!s.BeginExtraction(true));Remove(s);
        assert(s.Carried().amount==29&&!s.BlocksFire());assert(s.NativeAmmo().reserve==46);
        assert(s.BeginInsertion());assert(s.FinishInsertion());const auto command=s.Pending();
        assert(command.amount==29&&s.State()==Phase::AwaitLoad);
        const auto ack=NativeAck(s,Rounds(0,1,46),Rounds(29,1,17));assert(s.Acknowledge(ack));
        assert(!s.Acknowledge(ack));assert(!s.Busy()&&!s.HandHeld());
    }
    { // A remaining chamber can fire; reinsertion must then wait for cycling.
        Session s;s.Observe(owner,Rounds(29,1,17));Remove(s);s.Observe(owner,Rounds(0,0,46));
        assert(s.BlocksFire());assert(s.BeginInsertion()&&s.FinishInsertion());
        assert(s.State()==Phase::NeedsCycle&&!s.Pending().Valid());assert(!s.FinishInsertion());
        assert(s.FinishCycle());const auto command=s.Pending();assert(!s.FinishCycle());
        assert(s.Pending().sequence==command.sequence);
        assert(s.Acknowledge(NativeAck(s,Rounds(0,0,46),Rounds(28,1,17))));
    }
    { // Stowing is a visual/reservation release, never an additional refund.
        Session s;s.Observe(owner,Rounds(7,1,5));Remove(s);assert(s.NativeAmmo().reserve==12);
        assert(s.Stow()&&s.State()==Phase::Empty&&s.NativeAmmo().reserve==12);
        assert(s.PickUpFresh()&&s.Carried().amount==12&&s.Carried().fresh);
        assert(s.NativeAmmo().reserve==12);s.Abort();assert(s.NativeAmmo().reserve==12);
    }
    { // A native pool consumer can reduce a virtual unit; it cannot duplicate it.
        Session s;s.Observe(owner,Rounds(0,1,9));Remove(s);s.Stow();s.PickUpFresh();
        s.Observe(owner,Rounds(0,1,3));assert(s.Carried().amount==3);
        s.BeginInsertion();s.FinishInsertion();assert(s.Pending().amount==3);
        assert(s.Acknowledge(NativeAck(s,Rounds(0,1,3),Rounds(3,1,0))));
    }
    { // A command claims exactly once, against its complete current owner.
        Session s;s.Observe(owner,Rounds(29,1,17));s.BeginExtraction(false);s.FinishExtraction();
        Mailbox box;box.Publish(s.Pending());Command copy;auto other=owner;++other.epoch;
        assert(!box.Claim(other,copy));assert(box.Claim(owner,copy));assert(!box.Claim(owner,copy));
        const auto late=NativeAck(s,Rounds(29,1,17),Rounds(0,1,46));
        s.Observe(other,Rounds(14,0,20));assert(!s.Acknowledge(late));assert(s.NativeAmmo().magazine==14);
        s.BeginExtraction(false);s.FinishExtraction();box.Publish(s.Pending());assert(box.Claim(other,copy));
    }
    { // An unissued/expired request cannot be retried or credited as a transfer.
        Session s;s.Observe(owner,Rounds(29,1,17));s.BeginExtraction(false);s.FinishExtraction();
        auto ack=NativeAck(s,Rounds(29,1,17),Rounds(29,1,17));ack.issued=false;
        assert(!s.Acknowledge(ack)&&!s.Pending().Valid()&&!s.Busy());assert(s.NativeAmmo().reserve==17);
    }
    { // Reject impossible acknowledgements without synthesizing a compensating write.
        Session s;s.Observe(owner,Rounds(29,1,17));s.BeginExtraction(false);s.FinishExtraction();
        assert(!s.Acknowledge(NativeAck(s,Rounds(29,1,17),Rounds(0,1,45))));
        assert(!s.Pending().Valid()&&!s.Busy());
        s.Observe(owner,Rounds(0,1,45));assert(s.NativeAmmo().reserve==45);
    }
    { // Type/stock replacement and tracking loss invalidate all transient ownership.
        Session s;s.Observe(owner,Rounds(29,1,17));Remove(s);auto gold=Rounds(0,0,396);gold.type=3;gold.stock=8;
        s.Observe(owner,gold);assert(!s.Busy()&&!s.HandHeld()&&!s.Pending().Valid());
        s.Invalidate();assert(!s.Bound()&&!s.BeginExtraction(false));
    }
    { // A military magazine is selected before spending its reserve.
        auto normal=Rounds(0,1,17);
        normal.selectable=true;normal.alternate={8,9};
        Session s;assert(s.Observe(owner,normal)&&s.RestoreEmptyMagazine());
        assert(s.PickUpFresh(3)&&s.Carried().stock==8&&s.Carried().amount==9);
        unsigned seatedType=0;
        assert(!s.SeatedRounds(seatedType));
        assert(s.Stow()&&s.NativeAmmo().alternate.reserve==9);
        assert(s.PickUpFresh(3)&&s.BeginInsertion()&&s.FinishInsertion());
        assert(s.State()==Phase::NeedsCycle&&s.BlocksFire()&&!s.Pending().Valid());
        assert(s.SeatedRounds(seatedType)&&seatedType==3&&s.NativeAmmo().type==0);
        assert(s.FinishCycle()&&s.Pending().unit.type==3&&s.Pending().amount==9);
        assert(s.SeatedRounds(seatedType)&&seatedType==3);
        auto military=Rounds(8,1,0);
        military.stock=8;military.type=3;military.selectable=true;military.alternate={7,18};
        assert(s.Acknowledge(NativeAck(s,normal,military)));
        assert(!s.SeatedRounds(seatedType));
        assert(s.NativeAmmo().type==3&&s.NativeAmmo().alternate.reserve==18);
    }
    { // The no-bolt rifle commits a typed swap on seating. Empty selected
      // reserves never fall back and the other pool must also reconcile.
        auto military=Rounds(0,0,20);
        military.stock=8;military.type=3;military.selectable=true;military.cycleWhenEmpty=false;
        military.alternate={7,0};
        Session s;assert(s.Observe(owner,military)&&s.RestoreEmptyMagazine());
        assert(!s.PickUpFresh(0)&&s.State()==Phase::Empty);
        military.alternate.reserve=5;
        assert(s.Observe(owner,military)&&s.PickUpFresh(0));
        assert(s.BeginInsertion()&&s.FinishInsertion()&&s.State()==Phase::AwaitLoad);
        unsigned seatedType=3;
        assert(s.SeatedRounds(seatedType)&&seatedType==0&&s.NativeAmmo().type==3);
        auto bad=Rounds(5,0,0);bad.cycleWhenEmpty=false;bad.selectable=true;bad.alternate={8,19};
        assert(!s.Acknowledge(NativeAck(s,military,bad))&&s.NativeAmmo().type==3);
    }
    { // Practice magazines use native unlimited stock and retain a live chamber.
        auto loaded=Rounds(23,1,30);loaded.stock=owner.weapon;loaded.unlimited=true;
        auto removed=loaded;removed.magazine=0;
        Session s;assert(s.Observe(owner,loaded)&&s.BeginExtraction(false)&&s.FinishExtraction());
        assert(s.Acknowledge(NativeAck(s,loaded,removed))&&s.Carried().amount==23);
        assert(s.Stow()&&s.PickUpFresh()&&s.Carried().amount==30);
        assert(s.BeginInsertion()&&s.FinishInsertion()&&s.State()==Phase::AwaitLoad);
        auto filled=loaded;filled.magazine=29;
        assert(s.Acknowledge(NativeAck(s,removed,filled))&&s.NativeAmmo().reserve==30);

        auto empty=removed;empty.chamber=0;
        assert(s.Observe(owner,empty)&&s.RestoreEmptyMagazine()&&s.PickUpFresh());
        assert(s.BeginInsertion()&&s.FinishInsertion()&&s.State()==Phase::NeedsCycle);
        assert(s.FinishCycle()&&s.Acknowledge(NativeAck(s,empty,filled)));

        assert(s.BeginExtraction(false)&&s.FinishExtraction());
        const auto late=NativeAck(s,filled,removed);
        auto finite=filled;finite.unlimited=false;
        assert(s.Observe(owner,finite)&&!s.Acknowledge(late)&&!s.Busy());
    }
    std::puts("PASS: reload acknowledgements, finite and unlimited stock, cycling, stow, stale-owner rejection and one-time command claims");
}
