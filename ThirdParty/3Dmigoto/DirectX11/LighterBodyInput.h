#pragma once
namespace LighterVisual {
// Completed and requested native primary records both explicitly empty.
// This is a known stowed lighter, not an unreadable/missing equipment item.
inline bool EmptyPrimaryStowed(unsigned kind,unsigned state,unsigned pendingKind,unsigned pendingState){
    return kind==0xffff&&state==0xff&&pendingKind==0xffff&&pendingState==0xff;
}
struct Input {
    bool previous=false,owns=false;
    bool Update(bool grip,bool allowed,bool out,bool journal,bool touching,bool body) {
        const bool pressed=grip&&!previous;previous=grip;
        if(!grip||!allowed)owns=false;
        if(allowed&&pressed&&!journal&&((out&&body)||(!out&&touching)))owns=true;
        return allowed&&pressed&&owns;
    }
};
}
