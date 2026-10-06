#include "../ThirdParty/3Dmigoto/DirectX11/PlayerLaserOwner.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NpcLaserHistory.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static void Check(bool value){if(!value)std::abort();}
int main(int argc,char** argv){
    Check(argc==2);FILE* file=nullptr;Check(!fopen_s(&file,argv[1],"rb")&&file);
    struct Record{uint32_t h[16];float d[144];} rec;
    PlayerLaserOwner::History owned;NpcLaserHistory npc;
    unsigned beams=0,matches=0,farMatches=0,afterRaise=0;
    while(fread(&rec,sizeof(rec),1,file)==1){
        if(rec.h[0]!=2)continue;
        Check(rec.h[4]==1);
        owned.Observe(rec.h[1],1,rec.d+128);
        const bool player=owned.Matches(rec.h[1],rec.d+24);
        ++beams;matches+=player;farMatches+=player&&rec.d[99]>2.25f;
        const float point[3]={rec.d[27],rec.d[31],rec.d[35]};
        const bool negative=!player&&npc.Observe(rec.h[1],point,rec.d[99]);
        if(rec.h[1]>9442){Check(player&&!negative);++afterRaise;}
    }
    fclose(file);Check(beams==358&&matches==356&&farMatches==3&&afterRaise>0);
    float world[16]={1,0,0,0,0,1,0,0,0,0,1,0,1,2,3,1};
    float beam[12]={1,0,0,1,0,1,0,2,0,0,10,3};
    PlayerLaserOwner::History controls;controls.Observe(50,42,world);
    Check(controls.Matches(50,beam)&&controls.Matches(52,beam)&&!controls.Matches(53,beam));
    beam[3]+=.001f;Check(!controls.Matches(50,beam));beam[3]=1;
    beam[0]=-1;Check(!controls.Matches(50,beam));beam[0]=1;
    beam[2]=std::numeric_limits<float>::quiet_NaN();Check(!controls.Matches(50,beam));beam[2]=0;
    controls.Observe(51,43,nullptr);Check(!controls.Matches(51,beam));
    controls.Observe(60,43,world);controls.Observe(1,43,nullptr);Check(!controls.Matches(1,beam));
    // NPC motion toward the player still refreshes negative world ownership.
    NpcLaserHistory negative;float other[3]={5,2,3};
    Check(negative.Observe(70,other,9));other[0]-=.1f;
    Check(negative.Observe(71,other,.25f));other[0]-=.1f;
    Check(negative.Observe(72,other,.25f));
    controls.Observe(72,43,world);beam[3]=other[0];
    Check(!controls.Matches(72,beam));
    std::printf("PASS: %u captured beams, %u exact owner matches, %u far animation matches; NPC/lifetime controls pass\n",beams,matches,farMatches);
}
