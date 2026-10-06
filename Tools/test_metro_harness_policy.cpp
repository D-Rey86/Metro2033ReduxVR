#include "../ThirdParty/3Dmigoto/DirectX11/MetroHarnessPolicy.h"
#include <cstdio>
#define CHECK(x) do { ++checks;if(!(x)){std::printf("FAIL line %d\n",__LINE__);return 1;} } while(0)
int main(){
    using namespace MetroHarness;unsigned checks=0;
    ChargerCommand c;
    CHECK(!c.Begin(0,true,100,true,42));
    CHECK(c.Begin(1,true,100,true,42));
    CHECK(c.Tick(100,true,42,true,false));
    CHECK(!c.Tick(200,true,42,true,false));
    CHECK(c.State()==Result::Pending);
    CHECK(!c.Begin(2,false,200,true,42));
    CHECK(!c.Tick(300,true,42,true,true));
    CHECK(!c.Tick(700,true,42,true,true));
    CHECK(c.State()==Result::Pending);
    CHECK(!c.Tick(800,true,42,true,true));CHECK(c.State()==Result::Passed);
    CHECK(!c.Begin(1,false,900,true,42));
    CHECK(c.Begin(2,false,900,true,42));CHECK(c.Tick(900,true,42,true,true));
    CHECK(!c.Tick(1000,true,43,true,false));CHECK(c.State()==Result::LostSafety);
    CHECK(c.Begin(3,true,2000,true,42));CHECK(!c.Tick(7000,true,42,true,false));
    CHECK(c.State()==Result::Timeout);
    CHECK(c.Begin(4,true,8000,false,42));CHECK(c.State()==Result::Refused);
    CHECK(!c.Tick(8001,true,42,true,false));
    CHECK(c.Begin(5,true,9000,true,42));c.Cancel();
    CHECK(c.State()==Result::Cancelled);CHECK(!c.Tick(9001,true,42,true,false));
    CHECK(c.Begin(6,false,10000,true,42));CHECK(!c.Tick(10000,true,42,true,false));
    CHECK(!c.Tick(10500,true,42,true,false));CHECK(c.State()==Result::Passed);CHECK(!c.Issued());
    for(unsigned kind=0;kind<3;++kind){ChargerCommand x;CHECK(x.Begin(1,true,1,true,42));
        CHECK(!x.Tick(2,kind!=0,kind==1?0:42,kind!=2,false));CHECK(x.State()==Result::LostSafety);}
    ChargerCommand bounce;CHECK(bounce.Begin(1,true,1,true,42));
    CHECK(!bounce.Tick(1,true,42,true,true));CHECK(bounce.Tick(300,true,42,true,false));
    CHECK(!bounce.Tick(400,true,42,true,true));CHECK(!bounce.Tick(700,true,42,true,true));
    CHECK(bounce.State()==Result::Pending);CHECK(!bounce.Tick(900,true,42,true,true));
    CHECK(bounce.State()==Result::Passed);
    std::printf("PASS: %u harness safety/transition checks (offline).\n",checks);
}
