#include "../ThirdParty/3Dmigoto/DirectX11/NextGenStoredInstanceHistory.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){printf("Stored history FAIL %u\n",checks);std::exit(1);}}
int main(){
    NextGenStoredInstanceHistory::History history;NextGenInstanceFormat::Payload out={};
    float a[12]={1,0,0,1,0,1,0,2,0,0,1,3};float b[12]={0,-1,0,4,1,0,0,5,0,0,1,6};
    Check(history.Prepare(10,1,2,3,a,out));Check(!memcmp(out.current,a,48)&&!memcmp(out.previous,a,48));
    Check(history.Commit(10,1,2,3,out));Check(!history.Commit(10,1,2,3,out));
    Check(history.Prepare(11,1,2,3,b,out));Check(!memcmp(out.current,b,48)&&!memcmp(out.previous,a,48));
    // A preparation that is never submitted cannot advance the next frame.
    Check(history.Prepare(12,1,2,3,b,out));Check(!memcmp(out.previous,b,48));
    Check(history.Prepare(11,1,2,3,b,out));Check(history.Commit(11,1,2,3,out));
    Check(history.Prepare(12,1,2,3,a,out));Check(!memcmp(out.previous,b,48));
    for(unsigned which=0;which<3;++which){
        Check(history.Prepare(12,which==0?2:1,which==1?3:2,which==2?4:3,a,out));
        Check(!memcmp(out.previous,a,48));}
    const auto saved=out;a[0]=std::numeric_limits<float>::quiet_NaN();
    Check(!history.Prepare(12,1,2,3,a,out));Check(!memcmp(&out,&saved,sizeof(out)));a[0]=1;
    Check(!history.Prepare(12,0,2,3,a,out));Check(!history.Prepare(12,1,0,3,a,out));
    history.Reset();Check(history.Prepare(12,1,2,3,a,out));Check(!memcmp(out.previous,a,48));
    float opacity=0;memcpy(&opacity,out.metadata+3,4);Check(opacity==1);
    // Every new arm/placement pose still belongs to the same stored mask.
    // Preserve the actual prior submission across sustained moving poses.
    float last[12]={};
    for(unsigned frame=100;frame<150;++frame){
        const float angle=float(frame-100)*.03f;float pose[12]={std::cos(angle),0,std::sin(angle),float(frame)/8,
            0,1,0,-float(frame)/16,-std::sin(angle),0,std::cos(angle),float(frame)/32};
        Check(history.Prepare(frame,1,2,3,pose,out));
        Check(!memcmp(out.previous,frame==100?pose:last,48));
        Check(history.Commit(frame,1,2,3,out));memcpy(last,pose,48);
    }
    printf("PASS %u stored-instance submission history and invalidation checks\n",checks);
}
