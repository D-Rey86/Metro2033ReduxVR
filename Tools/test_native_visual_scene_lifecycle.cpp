#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualSceneLifecycle.h"
#include <cstdio>
#include <cstdlib>
using NativeVisualReplay::SceneLifecycle;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
int main(){
    SceneLifecycle s;
    auto u=s.Observe(0,0,false);Check(u.invalidate&&!u.collect&&!u.replay);
    u=s.Observe(1,0,true);Check(!u.invalidate&&!u.collect&&!u.replay);
    u=s.Observe(2,50,true);Check(u.invalidate&&!u.collect&&!u.replay&&u.worldChanged);
    Check(!s.BeginConfigure(2,50));
    u=s.Observe(3,50,true);Check(!u.invalidate&&u.collect&&!u.replay);
    Check(!s.BeginConfigure(3,49));
    auto first=s.BeginConfigure(3,50);Check(first!=0);Check(!s.BeginConfigure(3,50));
    Check(s.Complete(first,true));
    Check(!s.Complete(first,false)); // duplicate completion cannot revoke readiness
    for(unsigned f=3;f<1003;++f){u=s.Observe(f,50,true);Check(!u.invalidate&&!u.collect&&u.replay);}
    // Native draw/grab visibility does not end a scene epoch; caller gates replay.
    // A VR overlay gates visibility, while the native world remains alive.
    for(unsigned f=1003;f<1013;++f){const bool vrMenu=true,worldKnown=true;
        u=s.Observe(f,50,worldKnown);Check(!u.invalidate&&u.replay);Check(!(worldKnown&&!vrMenu));}
    // Native world/gameplay loss DOES invalidate, even if targets stay identical.
    u=s.Observe(1003,50,false);Check(u.invalidate&&!u.collect&&!u.replay&&u.worldChanged);
    Check(!s.Complete(first,true));
    u=s.Observe(1003,50,true);Check(u.invalidate&&!u.collect&&!u.replay);
    u=s.Observe(1004,50,true);Check(u.collect&&!u.replay);
    auto second=s.BeginConfigure(1004,50);Check(second&&second!=first);
    Check(!s.Complete(first,true));Check(!s.Complete(second,false));
    Check(!s.Complete(second,true)); // failed epoch cannot later publish success
    for(unsigned f=1004;f<2004;++f){u=s.Observe(f,50,true);Check(!u.invalidate&&!u.collect&&!u.replay);}
    // New registry permits one new attempt. A mid-frame reset cannot replay.
    u=s.Observe(2004,51,true);Check(u.invalidate&&!u.collect&&!u.replay&&!u.worldChanged);
    u=s.Observe(2005,51,true);Check(u.collect);
    auto third=s.BeginConfigure(2005,51);Check(s.Complete(third,true));
    u=s.Observe(2005,52,true);Check(u.invalidate&&!u.collect&&!u.replay);
    Check(!s.Complete(third,true));Check(!s.BeginConfigure(2005,52));
    u=s.Observe(2006,52,true);Check(u.collect);
    auto fourth=s.BeginConfigure(2006,52);Check(s.Complete(fourth,true));
    u=s.Observe(2007,0,true);Check(u.invalidate&&!u.collect&&!u.replay);
    Check(!s.Complete(fourth,true));
    // Frame zero/wrap is valid: policy uses equality, no ordered subtraction.
    SceneLifecycle wrap;
    Check(wrap.Observe(~0u,1,true).invalidate);
    Check(wrap.Observe(0,1,true).collect);
    Check(wrap.Complete(wrap.BeginConfigure(0,1),true));
    Check(wrap.Observe(1,1,true).replay);
    std::printf("PASS: %u scene lifecycle checks; no runtime rendering\n",checks);
}
