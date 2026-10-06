#pragma once
namespace ChargerContactTrace {
// Bounded measurement gate, not a gameplay policy. One hand receipt at most
// per press and only in the same frame as its input snapshot.
class Gate {
    unsigned count_=0,frame_=0;
    bool pending_=false;
public:
    unsigned Begin(unsigned frame) {
        if(count_>=8)return 0;
        frame_=frame;pending_=true;return ++count_;
    }
    bool Pending(unsigned frame) const {return pending_&&frame==frame_;}
    unsigned Take(unsigned frame) {
        if(!Pending(frame))return 0;
        pending_=false;return count_;
    }
};
}
