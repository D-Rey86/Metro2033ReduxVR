#include "../ThirdParty/3Dmigoto/DirectX11/BodyThrowableDisplay.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static unsigned checks=0;
static void check(bool valid){++checks;if(!valid){std::printf("FAIL %u\n",checks);std::exit(1);}}
int main(){
    using namespace BodyThrowableDisplay;
    Stock stock;
    auto view=Evaluate(stock,All,true);
    check(view.holders==All&&view.items==0&&view.counters==0);
    stock.known=All;stock.counts[Knife]=5;stock.counts[Grenade]=2;
    for(unsigned hover=0;hover<=All;++hover){
        view=Evaluate(stock,hover,true);
        check(view.holders==All&&view.items==3&&view.counters==hover);
        const auto paused=Evaluate(stock,hover,false);
        check(paused.holders==0&&paused.items==0&&paused.counters==0);
    }
    stock.counts[Knife]=0;
    view=Evaluate(stock,1,true);check(view.holders==All&&view.items==2&&view.counters==1);
    stock.known&=~2u;view=Evaluate(stock,All,true);check(view.items==0&&view.counters==(All&~2u));
    stock.known=~0u;view=Evaluate(stock,~0u,true);check(view.holders==All&&view.items==2&&view.counters==All);
    char label[11];check(CountText(0,label)==1&&std::strcmp(label,"0")==0);
    check(CountText(5,label)==1&&std::strcmp(label,"5")==0);
    check(CountText(10,label)==2&&std::strcmp(label,"10")==0);
    check(CountText(4294967295u,label)==10&&std::strcmp(label,"4294967295")==0);
    check(CountText(3,nullptr)==0);
    std::printf("PASS %u body throwable representative/count visibility checks\n",checks);
}
