#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHelp.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadHelp;
using ManualReload::Phase;
static Snapshot Initial(){Snapshot s;s.owner.player=1;s.owner.equipment=2;s.owner.weapon=3;s.owner.configuration=4;s.owner.inventoryReference=5;s.owner.epoch=1;s.valid=s.visible=true;s.capacity=30;s.reserve=60;return s;}
static void Arm(Sequence& q,Snapshot& s){q.Update(true,false,false,s);q.Update(true,true,false,s);}
static void Tick(Sequence& q,Snapshot& s,Step expected){q.Update(true,false,false,s);assert(q.Current()==expected);}
int main(){
    // A help request never edits the snapshot or invents progress after time.
    for(bool chambered:{false,true}){
        Sequence q;auto s=Initial();Arm(q,s);assert(q.Current()==Step::Remove);
        for(unsigned i=0;i<10000;++i)Tick(q,s,Step::Remove);
        s.phase=Phase::AwaitUnload;s.pending=true;Tick(q,s,Step::Remove);
        s.pending=false;s.phase=Phase::Held;Tick(q,s,Step::Drop);
        s.phase=Phase::Empty;Tick(q,s,Step::Pouch);
        s.reserve=0;Tick(q,s,Step::Pouch);s.reserve=60;
        s.phase=Phase::Held;s.fresh=true;Tick(q,s,Step::Insert);
        s.phase=chambered?Phase::AwaitLoad:Phase::NeedsCycle;s.pending=chambered;
        Tick(q,s,chambered?Step::Insert:Step::Bolt);
        s.phase=Phase::AwaitLoad;s.pending=true;Tick(q,s,chambered?Step::Insert:Step::Bolt);
        s.pending=false;s.phase=Phase::Ready;s.loadReceipt=7;Tick(q,s,Step::None);assert(!q.Active());
        // A held button after completion does not start another reload guide.
        Arm(q,s);assert(q.Active());q.Update(true,true,false,s);assert(q.Active());
    }
    // Abzats/Tikhar prerequisites, partial motion and reversed closing order.
    for(unsigned family=0;family<2;++family){
        Sequence q;auto s=Initial();s.latch=s.cover=true;Arm(q,s);assert(q.Current()==Step::OpenLatch);
        s.latchClosed=false;Tick(q,s,Step::OpenLatch);s.latchOpen=true;Tick(q,s,Step::OpenCover);
        s.coverClosed=false;Tick(q,s,Step::OpenCover);s.coverOpen=true;Tick(q,s,Step::Remove);
        s.phase=Phase::Empty;Tick(q,s,Step::Pouch);s.phase=Phase::Held;s.fresh=true;Tick(q,s,Step::Insert);
        s.phase=Phase::NeedsCycle;Tick(q,s,Step::CloseCover);s.coverClosed=true;Tick(q,s,Step::CloseLatch);
        s.latchClosed=true;s.phase=Phase::AwaitLoad;s.pending=true;Tick(q,s,Step::CloseLatch);
        s.pending=false;s.phase=Phase::Ready;s.loadReceipt=12;Tick(q,s,Step::None);
    }
    // Duplet, quad and Revolver stay at insertion until native acknowledgement.
    for(unsigned capacity:{2u,4u,6u}){
        Sequence q;auto s=Initial();s.loose=true;s.capacity=capacity;Arm(q,s);assert(q.Current()==Step::Open);
        s.closed=false;Tick(q,s,Step::Open);s.open=true;Tick(q,s,Step::Pouch);
        for(unsigned round=0;round<capacity;++round){
            s.held=true;Tick(q,s,Step::Insert);s.pending=true;Tick(q,s,Step::Insert);
            s.pending=false;s.held=false;s.rounds=round+1;Tick(q,s,round+1==capacity?Step::Close:Step::Pouch);
        }
        s.open=false;Tick(q,s,Step::Open); // not a closed stop yet: closure not completed
        s.closed=true;Tick(q,s,Step::None);
    }
    {Sequence q;auto s=Initial();s.loose=s.shambler=true;s.capacity=6;Arm(q,s);assert(q.Current()==Step::Pouch);
        s.held=true;Tick(q,s,Step::Insert);s.held=false;s.rounds=1;s.pump=true;Tick(q,s,Step::Pump);
        for(unsigned i=0;i<100;++i)Tick(q,s,Step::Pump);
        s.pump=false;Tick(q,s,Step::Pouch);s.rounds=6;Tick(q,s,Step::None);}
    {Sequence q;auto s=Initial();s.loose=s.bigun=true;s.capacity=6;Arm(q,s);assert(q.Current()==Step::Open);
        s.closed=false;s.open=true;Tick(q,s,Step::Pouch);s.rounds=1;s.hammer=true;Tick(q,s,Step::Close);
        s.open=false;s.closed=true;Tick(q,s,Step::Hammer);s.hammer=false;Tick(q,s,Step::Open);
        s.open=true;s.closed=false;Tick(q,s,Step::Pouch);s.rounds=6;Tick(q,s,Step::Close);
        s.open=false;s.closed=true;Tick(q,s,Step::None);}
    {Sequence q;auto s=Initial();q.Update(true,true,true,s);assert(!q.Active());q.Update(true,true,false,s);assert(!q.Active());
        Arm(q,s);s.visible=false;s.phase=Phase::Empty;Tick(q,s,Step::Remove);s.visible=true;Tick(q,s,Step::Pouch);
        ++s.owner.weapon;Tick(q,s,Step::None);Arm(q,s);q.Update(false,false,false,s);assert(!q.Active());}
    {Sequence q;auto s=Initial();s.loose=true;s.open=true;s.closed=false;s.rounds=2;s.reserve=0;Arm(q,s);assert(q.Current()==Step::Close);
        s.open=false;s.closed=true;Tick(q,s,Step::None);}
    Geometry g;const float identity[]={1,0,0,0,0,1,0,0,0,0,1,1};const float bounds[]={-.1f,-.2f,-.3f,.1f,.2f,.3f},color[]={1,1,0};
    g.Box(identity,bounds,color);assert(g.count==24);const float point[]={0,0,0};g.Ring(identity,point,.01f,color);assert(g.count==56);
    for(unsigned i=0;i<100;++i)g.Box(identity,bounds,color);assert(g.count<=Geometry::Capacity&&g.count%2==0);
    for(unsigned i=0;i<g.count;++i)for(float v:g.vertices[i].point)assert(std::isfinite(v));
    puts("PASS: actual-state reload guidance, native acknowledgements, prerequisites, R3 edges, owner/suspension gates, six-round loops and bounded geometry");
}
