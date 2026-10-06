#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualBoundary.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <cstdint>
using NativeVisualReplay::Boundary;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
static void Stage(Boundary&b,unsigned frame,unsigned stage){
    b.Draw(frame,1,stage,true);Check(!b.Blocked());
    Check(b.Exit(frame,1,stage,stage,true)==0);
    Check(b.Exit(frame,1,stage,0,true)==stage);b.Complete(stage,true);
}
int main(int argc,char**argv){
    Boundary b;for(unsigned stage=1;stage<=3;++stage)Stage(b,1,stage);
    b.Draw(1,1,1,true);Check(b.Blocked());Stage(b,2,1);
    b.Draw(2,1,3,true);Check(b.Blocked()); // missing transparent
    b.Draw(3,1,1,true);Check(b.Exit(3,2,1,0,true)==0&&b.Blocked());
    b.Draw(4,1,1,false);b.Draw(4,1,1,true);Check(b.Blocked());
    b.Draw(5,1,1,true);Check(b.Exit(5,1,1,0,false)==0&&b.Blocked());
    b.Draw(6,1,1,true);Check(b.Exit(6,1,1,0,true)==1);b.Complete(1,false);Check(b.Blocked());
    Check(b.Exit(7,1,1,0,true)==0&&b.Blocked()); // no draw in this stage
    b.Draw(8,0,1,true);Check(b.Blocked());
    Boundary premature;premature.Draw(1,1,1,true);premature.Complete(1,true);Check(premature.Blocked());
    // Actual captured draw timelines. Expected three ordered boundaries/frame.
    if(argc>1){
        std::ifstream f(argv[1],std::ios::binary);Check(bool(f));
        for(unsigned frame=10;frame<12;++frame){
            uint32_t count=0;f.read(reinterpret_cast<char*>(&count),4);Check(bool(f)&&count>0&&count<=8192);
            unsigned old=0,emitted=0;Boundary real;
            for(unsigned i=0;i<=count;++i){
                uint32_t stage=0;if(i<count){f.read(reinterpret_cast<char*>(&stage),4);Check(bool(f)&&stage<=3);}
                if(stage!=old){const unsigned flush=real.Exit(frame,1,old,stage,true);
                    if(flush){Check(flush==++emitted);real.Complete(flush,true);}}
                if(i<count)real.Draw(frame,1,stage,true);
                old=stage;
            }
            Check(emitted==3&&!real.Blocked());
        }
        Check(f.peek()==std::char_traits<char>::eof());
    }
    std::printf("PASS: %u phase-boundary ordering checks; no game rendering\n",checks);
}
