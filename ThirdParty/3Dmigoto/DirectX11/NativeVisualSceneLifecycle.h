#pragma once

namespace NativeVisualReplay {
// CPU-only scene-binding lifetime. Assets belong to the device, not this epoch.
// Observe at every replay/observation boundary: generation can change mid-frame.
// Caller MUST release scene references and reset its phase gate on invalidation.
// No allocation, polling, resource lookup or logging in this policy.
class SceneLifecycle {
    unsigned long long generation_=0,epoch_=0;
    unsigned changedFrame_=0;
    bool observed_=false,active_=false,attempted_=false,pending_=false,ready_=false;
public:
    struct Update { bool invalidate=false,collect=false,replay=false,worldChanged=false; };
    Update Observe(unsigned frame,unsigned long long generation,bool active) {
        active=active&&generation!=0;
        const bool worldChanged=active!=active_;
        const bool changed=!observed_||generation!=generation_||worldChanged;
        if(changed){
            observed_=true;generation_=generation;active_=active;
            changedFrame_=frame;++epoch_;attempted_=pending_=ready_=false;
        }
        // Even a same-frame loss/recovery cannot reuse partially completed phases.
        const bool stable=active_&&frame!=changedFrame_;
        return {changed,stable&&!attempted_,stable&&ready_,worldChanged};
    }
    // One complete configuration attempt per epoch; incomplete scene observations
    // do not call this. Failure stays closed until actual invalidation/re-entry.
    unsigned long long BeginConfigure(unsigned frame,unsigned long long generation) {
        if(!observed_||!active_||frame==changedFrame_||generation!=generation_||attempted_)return 0;
        attempted_=pending_=true;return epoch_;
    }
    bool Complete(unsigned long long token,bool success) {
        if(!token||token!=epoch_||!active_||!pending_)return false;
        pending_=false;ready_=success;return ready_;
    }
};
}
