#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadBolt.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include <cstdio>
#include <cstdlib>
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"AKSU check %u failed\n",checks);std::exit(1);}}
int main(){
    using namespace ManualReloadVisual;
    using namespace NativeVisualReplay;
    const auto family=Family::AKSU;
    const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};
    float delta[12],bolt[12];std::memcpy(delta,identity,48);std::memcpy(bolt,identity,48);
    delta[3]=.15f;delta[7]=-.08f;bolt[11]=-.07f;
    // The real AKSU body has five compact bones. A Kalash six-bone mapping
    // would move the fixed root incorrectly or miss the charging handle.
    float palette[64]={};palette[0]=17;palette[1]=23;palette[2]=31;palette[3]=47;
    for(unsigned i=0;i<5;++i)std::memcpy(palette+4+i*12,identity,48);
    check(!Part(13494,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,Family::Kalash));
    check(!Part(19221,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,family));
    check(!Patch(13494,palette,63,delta,false,bolt,family));
    check(Patch(13494,palette,64,delta,false,bolt,family));
    check(palette[0]==17&&palette[1]==23&&palette[2]==31&&palette[3]==47);
    for(unsigned i=0;i<5;++i){
        const float* expected=i<2?identity:i<4?delta:bolt;
        for(unsigned k=0;k<12;++k)check(palette[4+i*12+k]==expected[k]);
    }
    check(Patch(13494,palette,64,identity,true,nullptr,family));
    for(unsigned i=2;i<4;++i)for(unsigned k=0;k<12;++k)check(palette[4+i*12+k]==0);
    // A hidden cartridge must stay zero while its neighbours move.
    float rounds[544]={};for(unsigned i=1;i<45;++i)std::memcpy(rounds+4+i*12,identity,48);
    check(Patch(7560,rounds,544,delta,false,nullptr,family));
    for(unsigned k=0;k<12;++k)check(rounds[4+k]==0);
    for(unsigned i=1;i<45;++i)for(unsigned k=0;k<12;++k)check(rounds[4+i*12+k]==delta[k]);
    const float* datum=ManualReloadBolt::HandleDatum(false,false,true);
    check(datum[3]==.0406494140625f&&datum[7]==.016845703125f&&datum[11]==.00457763671875f);
    check(ManualReloadBolt::HandleDatum()[11]==.00494384765625f);
    ReloadMagazineAppearance::FreshPoses fresh;
    ReloadMagazineAppearance::Snapshot appearance;appearance.aksu=true;appearance.mask=7;
    for(unsigned count=0;count<=30;++count){
        fresh.bones[count][45][3]=float(count+1);
        check(ReloadMagazineAppearance::ApplyFresh(fresh,count,appearance));
        check(appearance.aksu&&appearance.palette[0][31]==float(count+1));
    }
    check(!ReloadMagazineAppearance::ApplyFresh(fresh,31,appearance));
    std::printf("PASS %u AKSU compact-body preservation, hidden rounds and shared follower checks\n",checks);
}
