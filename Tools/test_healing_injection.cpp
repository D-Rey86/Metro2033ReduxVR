#include "../ThirdParty/3Dmigoto/DirectX11/HealingInjection.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
static unsigned checks=0,bits=0,selected=255,heals=0,events=0,order=0;
static int player,medkit;
static void check(bool v){++checks;if(!v){std::printf("FAIL %u\n",checks);std::exit(1);}}
static void Heal(void* p,float duration,float strength){check(p==&player&&duration==3&&strength==10);check(order==0&&selected<5);order=1;++heals;}
static void Consume(void* m){check(m==&medkit&&order==1);order=2;++events;bits&=~(1u<<selected);selected=255;}
int main(){
    const HealingInjection::Calls calls={Heal,Consume};
    for(unsigned initial=1;initial<32;++initial){
        bits=initial;selected=255;order=0;heals=events=0;
        const unsigned used=HealingInjection::Apply(&player,&medkit,bits,selected,3,10,true,calls);
        check(used&&heals==1&&events==1&&order==2&&selected==255);
        check(HealingInjection::Consumed(initial,bits,used));
        check(!HealingInjection::Consumed(initial,initial,used));
        check(!HealingInjection::Consumed(initial,bits|32,used));
    }
    bits=31;heals=events=order=0;
    for(unsigned invalid : {0u,32u,63u})check(!HealingInjection::Apply(&player,&medkit,invalid,selected,3,10,true,calls));
    check(!HealingInjection::Apply(&player,&medkit,bits,selected,3,10,false,calls));
    selected=2;check(!HealingInjection::Apply(&player,&medkit,bits,selected,3,10,true,calls));selected=255;
    check(!HealingInjection::Apply(nullptr,&medkit,bits,selected,3,10,true,calls));
    check(!HealingInjection::Apply(&player,&medkit,bits,selected,0,10,true,calls));
    check(!HealingInjection::Apply(&player,&medkit,bits,selected,3,std::numeric_limits<float>::quiet_NaN(),true,calls));
    check(heals==0&&events==0&&selected==255&&bits==31);
    selected=5;
    check(!HealingInjection::Apply(&player,&medkit,bits,selected,3,10,true,calls,true));
    bits=6;selected=0;
    const unsigned replaced=HealingInjection::Apply(&player,&medkit,bits,selected,3,10,true,calls,true);
    check(HealingInjection::Consumed(6,bits,replaced)&&heals==1&&events==1&&selected==255);
    check(!HealingInjection::Consumed(31,28,3));
    std::printf("PASS %u native injection sequencing/stock/refusal checks\n",checks);
}
