#include "../ThirdParty/3Dmigoto/DirectX11/PneumaticPumpGeometry.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static unsigned checks=0;
static void check(bool value){++checks;if(!value){std::fprintf(stderr,"check %u failed\n",checks);std::exit(1);}}
int main(){
    using namespace PneumaticPump;using namespace NativeVisualReplay;
    // Closed/open rigid transforms preserve distances and the measured pivot.
    for(unsigned i=0;i<=100;++i){float m[12],inverse[12],identity[12];Lever(MaximumAngle*i/100,m);
        check(MountInverse(m,inverse));MountMultiply(m,inverse,identity);
        for(unsigned r=0;r<3;++r){
            check(fabsf(m[r*4]*Hinge()[0]+m[r*4+1]*Hinge()[1]+m[r*4+2]*Hinge()[2]+m[r*4+3]-Hinge()[r])<1e-6f);
            for(unsigned c=0;c<4;++c)check(fabsf(identity[r*4+c]-(r==c?1.f:0.f))<1e-5f);
        }
    }
    // The fat grip is selectable; the thin shaft and detached space are not.
    float box[12]={1,0,0,0,0,1,0,-.0848f,0,0,1,.6685f};
    check(Touches(box,{.005f,.005f,.005f}));box[11]=.55f;check(!Touches(box,{.005f,.005f,.005f}));
    box[11]=.6685f;box[3]=.2f;check(!Touches(box,{.005f,.005f,.005f}));
    for(unsigned i=0;i<=90;++i){
        float lever[12],handle[12],inverse[12],contact[12],relative[12];Lever(MaximumAngle*i/90,lever);
        MountMultiply(lever,ClosedHandle(),handle);check(MountInverse(handle,inverse));
        const float center[12]={1,0,0,0,0,1,0,-.0848f,0,0,1,.6685f};
        MountMultiply(handle,center,contact);MountMultiply(inverse,contact,relative);
        check(Touches(relative,{.005f,.005f,.005f}));
        contact[3]+=.3f;MountMultiply(inverse,contact,relative);check(!Touches(relative,{.005f,.005f,.005f}));
    }
    Stroke s;check(!s.Update(true,true,false,0));check(!s.held);
    check(!s.Update(true,true,true,0));check(!s.held); // Held before contact cannot acquire.
    s.Update(false,true,true,0);check(!s.Update(true,true,true,.2f));check(s.held);
    check(!s.Update(true,true,true,.2f+MaximumAngle*.5f));check(!s.Update(true,true,true,.2f));
    check(!s.Update(true,true,true,.2f+MaximumAngle));check(!s.Update(true,true,true,.2f+MaximumAngle));
    check(s.Update(true,true,true,.2f));check(!s.Update(true,true,true,.2f)); // Exactly one complete cycle.
    s.Update(true,true,true,.2f+MaximumAngle);s.Update(false,true,true,.2f);check(!s.held&&!s.opened);
    check(!s.Update(true,true,true,.2f));check(!s.Update(true,false,true,.2f+MaximumAngle));
    check(!s.held);check(!s.Update(true,true,true,.2f));check(!s.held); // Invalidation requires a fresh press.
    s.Update(false,true,true,0);s.Update(true,true,true,0);
    check(!s.Update(true,true,true,std::numeric_limits<float>::quiet_NaN()));check(!s.held);
    std::printf("PASS %u pneumatic geometry/interaction checks\n",checks);
}
