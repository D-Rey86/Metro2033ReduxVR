#include "../ThirdParty/3Dmigoto/DirectX11/NextGenAnalogWatch.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <array>
#include <initializer_list>
static void Rotate(float angle,float x,float y,float z,float out[12]) {
    const float c=std::cos(angle),s=std::sin(angle);
    const float a[12]={c,0,s,x,0,1,0,y,-s,0,c,z};std::memcpy(out,a,sizeof(a));
}
int main(){
    for(unsigned sample=0;sample<80;++sample){
        float casing[12],clock[12],child[12],target[12],out[12];
        Rotate(float(sample)*.07f,.32f,-.18f,.26f,casing);
        Rotate(float(sample)*.19f,0,0,0,clock);
        NativeVisualReplay::MountMultiply(casing,clock,child);
        Rotate(float(sample)*-.13f,-.23f,.41f,-.62f,target);
        assert(NextGenAnalogWatch::SharedPivot(casing,child));
        assert(NextGenAnalogWatch::Mount(casing,child,target,out));
        // Independent world-space point oracle: the entire native assembly
        // receives the same rigid correction, including off-origin clock tips.
        for(const auto& v:{std::array<double,3>{-.000366,.0105,-.000183},
            std::array<double,3>{.002,.0105,.02},std::array<double,3>{-.02,.011,-.006}}){
            double local[3]={};for(unsigned row=0;row<3;++row)
                for(unsigned col=0;col<3;++col)local[row]+=double(clock[row*4+col])*v[col];
            for(unsigned row=0;row<3;++row){
                double expected=target[row*4+3],actual=out[row*4+3];
                for(unsigned col=0;col<3;++col){expected+=double(target[row*4+col])*local[col];actual+=double(out[row*4+col])*v[col];}
                assert(std::fabs(actual-expected)<.000001);
            }
        }
        child[3]+=.001f;assert(!NextGenAnalogWatch::SharedPivot(casing,child));
        float saved[12];std::memcpy(saved,out,sizeof(saved));
        child[0]=std::numeric_limits<float>::quiet_NaN();
        assert(!NextGenAnalogWatch::Mount(casing,child,target,out));
        assert(!std::memcmp(saved,out,sizeof(saved)));
        assert(!NextGenAnalogWatch::Mount(nullptr,clock,target,out));
    }
    unsigned count=0;const auto* parts=NextGenAnalogWatch::Parts(count);assert(count==12);
    for(unsigned i=0;i<count;++i){assert(parts[i].geometry&&parts[i].vs&&parts[i].ps);
        for(unsigned j=0;j<i;++j)assert(parts[i].geometry!=parts[j].geometry);}
    std::puts("NextGen analog watch: common rigid correction preserves native clock angles and off-origin geometry");
}
