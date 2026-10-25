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
    // Independently place native and rendered cameras in world space. Include
    // pitch/roll, asymmetric 3-axis eye offsets and large absolute positions.
    // Their known central-camera displacement must survive every orientation.
    const float eye[3]={-.032f,.003f,-.004f};
    for(unsigned n=0;n<30;++n){
        const float a=float(n)*.07f,c=std::cos(a),s=std::sin(a);
        const float pitch[12]={1,0,0,0,0,c,-s,0,0,s,c,0};
        const float yaw[12]={c,0,s,0,0,1,0,0,-s,0,c,0};
        const float roll[12]={c,-s,0,0,s,c,0,0,0,0,1,0};
        float rotation[12],world[12];NativeVisualReplay::MountMultiply(yaw,pitch,rotation);
        NativeVisualReplay::MountMultiply(rotation,roll,world);
        const float displacement[3]={.2f*std::sin(a),-.15f*std::cos(a),.12f};
        float native[12];std::memcpy(native,pitch,48);
        native[3]=415.75f;native[7]=2.26f;native[11]=-178.4f;
        for(unsigned row=0;row<3;++row){
            world[row*4+3]=native[row*4+3]+displacement[row];
            for(unsigned k=0;k<3;++k)world[row*4+3]+=world[row*4+k]*eye[k];
        }
        float renderedView[12],correction[12],actual[3];
        assert(NativeVisualReplay::MountInverse(world,renderedView));
        NativeVisualReplay::MountMultiply(renderedView,native,correction);
        assert(NextGenWeaponAim::RenderedTranslation(renderedView,correction,eye,actual));
        for(unsigned row=0;row<3;++row)assert(std::fabs(actual[row]-displacement[row])<.00015f);
    }
    float delta[3];assert(!NextGenWeaponAim::RenderedTranslation(bad,identity,eye,delta));
    assert(!NextGenWeaponAim::RenderedTranslation(identity,identity,nullptr,delta));
    assert(!NextGenWeaponAim::RenderedTranslation(identity,identity,eye,nullptr));
    // Independent desired/blocked world frames. The same local muzzle point
    // must land in the blocked frame, including noncommuting rotations and
    // world positions large enough to expose accidental camera subtraction.
    for(unsigned n=0;n<40;++n){
        const float angle=float(n)*.11f,c=std::cos(angle),s=std::sin(angle);
        const float desired[12]={c,-s,0,214.5f,s,c,0,-12.25f,0,0,1,-150.75f};
        const float blocked[12]={1,0,0,214.3f,0,c,-s,-12.1f,0,s,c,-150.4f};
        float inverse[12],contact[12];assert(NativeVisualReplay::MountInverse(desired,inverse));
        NativeVisualReplay::MountMultiply(blocked,inverse,contact);
        const double local[3]={.08+double(n)*.002,-.12,.6};
        float origin[4]={},actual[4],alias[4];double expected[3]={};
        const unsigned fourth=0x7fc01234u;std::memcpy(origin+3,&fourth,4);
        for(unsigned row=0;row<3;++row){double world=desired[row*4+3];expected[row]=blocked[row*4+3];
            for(unsigned k=0;k<3;++k){world+=desired[row*4+k]*local[k];expected[row]+=blocked[row*4+k]*local[k];}
            origin[row]=float(world);
        }
        assert(NextGenWeaponAim::ContactOrigin(origin,contact,actual));
        for(unsigned row=0;row<3;++row)assert(std::fabs(actual[row]-expected[row])<.00012);
        assert(!std::memcmp(actual+3,&fourth,4));std::memcpy(alias,origin,sizeof(alias));
        assert(NextGenWeaponAim::ContactOrigin(alias,contact,alias));assert(!std::memcmp(alias,actual,sizeof(alias)));
        const float sentinel[4]={11,22,33,44};std::memcpy(actual,sentinel,sizeof(actual));
        assert(!NextGenWeaponAim::ContactOrigin(origin,shear,actual));assert(!std::memcmp(actual,sentinel,sizeof(actual)));
        assert(!NextGenWeaponAim::ContactOrigin(nullptr,contact,actual));
        assert(!NextGenWeaponAim::ContactOrigin(origin,contact,nullptr));
    }
    puts("NextGen weapon aim and matching world-contact checks passed");
}
