#pragma once
#include "ManualReload.h"
#include "NativeVisualMount.h"
#include <cmath>
#include <cstring>

// Read-only teaching state. No reload commands, native writes or elapsed-time
// advancement: a step changes only when the real interaction state changes.
namespace ManualReloadHelp {
enum class Step { None, Remove, Drop, Pouch, Insert, OpenLatch, OpenCover,
    CloseCover, CloseLatch, Bolt, Open, Close, Pump, Hammer, Wait };
struct Snapshot {
    ManualReload::Owner owner;
    ManualReload::Phase phase=ManualReload::Phase::Ready;
    unsigned rounds=0,capacity=0,reserve=0;
    std::uint64_t loadReceipt=0;
    bool valid=false,visible=false,loose=false,shambler=false,bigun=false,flame=false;
    bool held=false,fresh=false,pending=false,open=false,closed=true;
    bool latch=false,cover=false,latchOpen=false,coverOpen=false;
    bool latchClosed=true,coverClosed=true,pump=false,pumpKnown=true,hammer=false;
};
class Sequence {
    ManualReload::Owner owner_;
    bool active_=false;
    std::uint64_t receipt_=0;
    Step step_=Step::None;
public:
    bool Active()const{return active_;}
    Step Current()const{return step_;}
    const ManualReload::Owner& Identity()const{return owner_;}
    void Update(bool enabled,const Snapshot& s){
        if(!enabled){*this={};return;}
        if(!s.valid)return;
        if(s.owner!=owner_){*this={};owner_=s.owner;receipt_=s.loadReceipt;}
        if(!s.visible)return;
        const bool needsAmmo=!s.rounds&&s.reserve;
        const bool openMechanism=s.loose?!s.closed:!s.latchClosed||!s.coverClosed;
        const bool reloading=s.held||s.pending||openMechanism
            ||(s.phase!=ManualReload::Phase::Ready&&s.phase!=ManualReload::Phase::Empty);
        if(!needsAmmo&&!reloading&&!s.pump&&!s.hammer){
            // A closed, usable gun has nothing for the helper to show.
            // While a loaded flamethrower waits for a fresh pressure sample,
            // keep its current step through that transition.
            if(!s.flame||s.pumpKnown){step_=Step::None;active_=false;}
            receipt_=s.loadReceipt;
            return;
        }
        active_=true;
        if(s.pending){if(step_==Step::None)step_=Step::Wait;return;}
        if(s.flame&&s.phase==ManualReload::Phase::Ready&&s.rounds&&!s.pumpKnown)return;
        if(s.loose){
            if(s.held)step_=Step::Insert;
            else if(s.hammer)step_=s.closed?Step::Hammer:Step::Close;
            else if(s.pump)step_=Step::Pump;
            else if(s.shambler)step_=needsAmmo?Step::Pouch:Step::None;
            else if(s.bigun&&s.closed&&s.rounds<s.capacity&&s.reserve)step_=Step::Open;
            else if(s.closed&&(s.rounds>=s.capacity||(!s.reserve&&s.rounds)))step_=Step::None;
            else if(!s.open)step_=Step::Open;
            else if(s.rounds>=s.capacity||!s.reserve)step_=Step::Close;
            else step_=Step::Pouch;
        }else if(s.flame&&s.phase==ManualReload::Phase::Ready&&s.rounds&&(s.pump||step_==Step::Pump)){
            step_=s.pump?Step::Pump:Step::None;
        }else{
            using ManualReload::Phase;
            const bool loaded=s.loadReceipt&&s.loadReceipt!=receipt_;
            if(s.phase==Phase::Held)step_=s.fresh?Step::Insert:Step::Drop;
            else if(s.phase==Phase::Empty)step_=Step::Pouch;
            else if(s.phase==Phase::NeedsCycle||loaded){
                if(s.cover&&!s.coverClosed)step_=Step::CloseCover;
                else if(s.latch&&!s.latchClosed)step_=Step::CloseLatch;
                else if(s.phase==Phase::NeedsCycle)step_=Step::Bolt;
                else {receipt_=s.loadReceipt;step_=needsAmmo?Step::Remove:Step::None;}
            }else if(s.phase==Phase::Ready){
                if(s.latch&&!s.latchOpen)step_=Step::OpenLatch;
                else if(s.cover&&!s.coverOpen)step_=Step::OpenCover;
                else step_=Step::Remove;
            }
            // Extracting/inserting/awaiting a receipt retain the previous cue.
        }
        if(step_==Step::None)active_=false;
    }
};

// Geometry uses the same first-eye chart as the reload interaction. Fixed
// storage is shared with the existing stereo equipment-line renderer.
struct Vertex {float point[3],color[3];};
struct Geometry {
    static constexpr unsigned Capacity=256;
    Vertex vertices[Capacity];unsigned count=0;
    void Line(const float a[3],const float b[3],const float color[3]){
        if(count+2>Capacity)return;
        for(unsigned i=0;i<3;++i)if(!std::isfinite(a[i])||!std::isfinite(b[i]))return;
        std::memcpy(vertices[count].point,a,12);std::memcpy(vertices[count++].color,color,12);
        std::memcpy(vertices[count].point,b,12);std::memcpy(vertices[count++].color,color,12);
    }
    void Box(const float parent[12],const float bounds[6],const float color[3]){
        using namespace NativeVisualReplay;
        if(!MountFinite(parent,12)||!MountFinite(bounds,6))return;
        float points[8][3];
        for(unsigned c=0;c<8;++c)for(unsigned r=0;r<3;++r){
            points[c][r]=parent[r*4+3];
            for(unsigned k=0;k<3;++k)points[c][r]+=parent[r*4+k]*bounds[k+((c&(1u<<k))?3:0)];
        }
        for(unsigned c=0;c<8;++c)for(unsigned k=0;k<3;++k)if(!(c&(1u<<k)))Line(points[c],points[c|(1u<<k)],color);
    }
    void Ring(const float parent[12],const float center[3],float radius,const float color[3]){
        float previous[3];
        for(unsigned i=0;i<=16;++i){float p[3];const float angle=i*6.28318530718f/16;
            const float local[3]={center[0]+radius*std::cos(angle),center[1]+radius*std::sin(angle),center[2]};
            for(unsigned r=0;r<3;++r){p[r]=parent[r*4+3];for(unsigned k=0;k<3;++k)p[r]+=parent[r*4+k]*local[k];}
            if(i)Line(previous,p,color);std::memcpy(previous,p,12);
        }
    }
};
}
