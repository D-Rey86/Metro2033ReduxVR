#include "../ThirdParty/3Dmigoto/DirectX11/NextGenWeaponAim.h"
#include <cassert>
#include <limits>
#include <cstdio>
static void close(float a,float b){assert(std::fabs(a-b)<2.e-6f);}
int main(){
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    float f[3],r[3];assert(NextGenWeaponAim::Basis(identity,identity,f,r));
    close(f[0],0);close(f[1],0);close(f[2],1);close(r[0],1);close(r[1],0);close(r[2],0);
    // Measured native body yaw: view rows right/up/forward. Translation is
    // deliberately large, while the expected shot basis remains directional.
    const float view[12]={.26442015f,0,.96440756f,-214.39787f,0,1,0,-2.97557f,-.96440756f,0,.26442015f,581.20117f};
    assert(NextGenWeaponAim::Basis(identity,view,f,r));
    close(f[0],view[8]);close(f[1],0);close(f[2],view[10]);
    close(r[0],view[0]);close(r[1],0);close(r[2],view[2]);
    // Independently compose a world controller and a moving head. Removing
    // that head from the controller and adding its view basis must cancel it.
    for(unsigned n=0;n<30;++n){
        const float a=float(n)*.07f,c=std::cos(a),s=std::sin(a);
        const float head[12]={c,0,s,.2f,0,1,0,-.1f,-s,0,c,.3f};
        const float aim[12]={1,0,0,.4f,0,.8f,.6f,-.2f,0,-.6f,.8f,-.5f};
        float inv[12],relative[12];assert(NativeVisualReplay::MountInverse(head,inv));
        NativeVisualReplay::MountMultiply(inv,aim,relative);
        // Change the absolute head pose into the game's +Z-forward chart.
        float worldView[12]={c,0,s,21,0,1,0,-10,-s,0,c,30};
        assert(NextGenWeaponAim::Basis(relative,worldView,f,r));
        close(f[0],0);close(f[1],-.6f);close(f[2],.8f);
        close(r[0],1);close(r[1],0);close(r[2],0);
    }
    float bad[12];std::memcpy(bad,identity,48);bad[0]=2;
    assert(!NextGenWeaponAim::Basis(bad,identity,f,r));
    bad[0]=std::numeric_limits<float>::quiet_NaN();
    assert(!NextGenWeaponAim::Basis(identity,bad,f,r));
    assert(!NextGenWeaponAim::Basis(identity,identity,nullptr,r));
    // The render path includes runtime world scale. It must change neither
    // ray length nor heading, and must agree with the named aim chart.
    const float scales[]={.5f,1.f,2.f};
    for(float scale:scales) {
        float mounted[12]={scale,0,0,.4f,0,.8f*scale,-.6f*scale,-.2f,0,.6f*scale,.8f*scale,.5f};
        assert(NextGenWeaponAim::RenderedBasis(mounted,view,f,r));
        close(f[0],.8f*view[8]);close(f[1],-.6f);close(f[2],.8f*view[10]);
        close(r[0],view[0]);close(r[1],0);close(r[2],view[2]);
    }
    float shear[12]={1,0,1,0,0,1,0,0,0,0,1,0};
    assert(!NextGenWeaponAim::RenderedBasis(shear,identity,f,r));
    float zero[12]={};assert(!NextGenWeaponAim::RenderedBasis(zero,identity,f,r));
    puts("NextGen weapon aim basis checks passed");
}
