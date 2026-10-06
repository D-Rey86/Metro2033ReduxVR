#pragma once
// CPU-only ordering gate. Stage numbers are the independently qualified Routes
// result (0 none, 1 body, 2 transparent, 3 normal), NEVER an RTV-count heuristic.
// A returned stage is permission to attempt replay, not proof it succeeded.
// Caller must flush existing stereo work and validate both eyes/live resources.
namespace NativeVisualReplay {
class Boundary {
    unsigned frame_=0,expected_=1,drawStage_=0,pending_=0;
    unsigned long long generation_=0;
    bool started_=false,blocked_=true;
    bool Enter(unsigned frame,unsigned long long generation,bool eligible){
        if(!started_||frame!=frame_){
            started_=true;frame_=frame;generation_=generation;
            expected_=1;drawStage_=0;pending_=0;blocked_=!eligible||!generation;
        }
        if(generation!=generation_||!eligible||!generation)blocked_=true;
        return !blocked_;
    }
public:
    // eligible means all assets ready AND known holstered AND gameplay/no menu.
    // Losing eligibility blocks this entire frame, even if it becomes true later.
    void Draw(unsigned frame,unsigned long long generation,unsigned stage,bool eligible){
        if(!Enter(frame,generation,eligible)||stage==0)return;
        if(stage>3||stage!=expected_||pending_){blocked_=true;return;}
        drawStage_=stage;
    }
    unsigned Exit(unsigned frame,unsigned long long generation,unsigned oldStage,
                  unsigned newStage,bool eligible){
        if(!Enter(frame,generation,eligible)||oldStage==newStage||oldStage==0)return 0;
        if(oldStage>3||newStage>3||oldStage!=expected_||drawStage_!=oldStage||pending_){blocked_=true;return 0;}
        drawStage_=0;
        pending_=oldStage;
        // Do not consume the stage until caller confirms BOTH-eye replay.
        return oldStage;
    }
    void Complete(unsigned stage,bool success){
        if(blocked_||!success||stage!=expected_||stage!=pending_||stage==0||stage>3){blocked_=true;return;}
        pending_=0;
        ++expected_;
    }
    bool Blocked()const{return blocked_;}
};
}
