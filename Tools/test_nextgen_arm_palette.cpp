#include "../ThirdParty/3Dmigoto/DirectX11/NextGenArmPalette.h"
#include <cassert>
#include <cstdio>
#include <limits>
static const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
template<unsigned Bones> static void Contact(){
    for(unsigned n=0;n<40;++n){
        const float a=float(n)*.13f,c=std::cos(a),s=std::sin(a);
        const float parent[12]={c,0,s,.3f,0,1,0,-.2f,-s,0,c,.1f};
        const float contact[12]={1,0,0,-.31f,0,c,-s,.09f,0,s,c,.36f};
        const float reference[12]={0,0,1,.75f,0,1,0,-.88f,-1,0,0,-.31f};
        float before[964]={};for(unsigned i=0;i<80;++i)std::memcpy(before+4+i*12,identity,48);
        for(unsigned i=0;i<4;++i)before[i]=float(i+7);
        for(unsigned i=0;i<Bones;++i){before[4+i*12+3]=float(i)*.01f;before[4+i*12+7]=float(i)*-.02f;}
        float palette[964],constrained[12],wrist[12];std::memcpy(palette,before,sizeof(palette));
        NativeVisualReplay::MountMultiply(contact,parent,constrained);
        assert(NextGenArmPalette::Contact(palette,parent,constrained,reference,Bones,wrist));
        // Independent world-coordinate oracle, with noncommuting rotations.
        // Both the rendered palm/digits and IK wrist must receive contact.
        for(unsigned bone=0;bone<Bones;++bone)for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col){
            double world[3]={},expected=col==3?contact[r*4+3]:0,actual=col==3?parent[r*4+3]:0;
            for(unsigned j=0;j<3;++j){world[j]=col==3?parent[j*4+3]:0;
                for(unsigned k=0;k<3;++k)world[j]+=double(parent[j*4+k])*before[4+bone*12+k*4+col];
                expected+=double(contact[r*4+j])*world[j];
                actual+=double(parent[r*4+j])*palette[4+bone*12+j*4+col];}
            assert(std::fabs(actual-expected)<.000002);
        }
        float nativeWrist[12];NativeVisualReplay::MountMultiply(parent,reference,nativeWrist);
        for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col){double expected=col==3?contact[r*4+3]:0;
            for(unsigned k=0;k<3;++k)expected+=double(contact[r*4+k])*nativeWrist[k*4+col];
            assert(std::fabs(wrist[r*4+col]-expected)<.000002);}
        assert(!std::memcmp(palette,before,16));
        assert(!std::memcmp(palette+4+Bones*12,before+4+Bones*12,(960-Bones*12)*4));
        float invalid[964],saved[964],untouched[12];std::memcpy(invalid,before,sizeof(invalid));
        invalid[4+(Bones-1)*12]=std::numeric_limits<float>::quiet_NaN();std::memcpy(saved,invalid,sizeof(saved));
        std::memcpy(wrist,identity,48);std::memcpy(untouched,wrist,48);
        assert(!NextGenArmPalette::Contact(invalid,parent,constrained,reference,Bones,wrist));
        assert(!std::memcmp(invalid,saved,sizeof(saved))&&!std::memcmp(wrist,untouched,48));
    }
}
template<unsigned Rows,unsigned Bones> static void Combined(){
    float native[964]={};for(unsigned i=0;i<Rows/3;++i)std::memcpy(native+4+i*12,identity,48);
    for(unsigned i=4+Rows*4;i<964;++i)native[i]=float(i);
    for(unsigned n=0;n<40;++n){
        const float a=float(n)*.13f,c=std::cos(a),s=std::sin(a);
        const float parent[12]={c,0,s,.3f,0,1,0,-.2f,-s,0,c,.1f};
        const float target[12]={1,0,0,-.4f,0,c,-s,.15f,0,s,c,.2f};
        float palette[964];std::memcpy(palette,native,sizeof(palette));
        assert(NextGenArmPalette::Left(palette,parent,target,Bones));
        for(unsigned bone=0;bone<Bones;++bone)for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col){
            double actual=col==3?parent[r*4+3]:0.;
            for(unsigned k=0;k<3;++k)actual+=double(parent[r*4+k])*palette[4+bone*12+k*4+col];
            assert(std::fabs(actual-target[r*4+col])<.000001);
        }
        assert(!std::memcmp(palette,native,16));
        assert(!std::memcmp(palette+4+Bones*12,native+4+Bones*12,(960-Bones*12)*4));
        NextGenArmPalette::History<Rows> history;float prior[Rows*4]={};
        history.Store(native+4,palette+4,identity,8,2,3,4);
        assert(history.Previous(native+4,identity,9,2,3,4,prior));
        assert(!std::memcmp(prior,palette+4,sizeof(prior)));
        assert(!history.Previous(native+4,identity,9,2,3,5,prior));
        history.Store(native+4,native+4,identity,9,2,3,4);
        assert(history.Previous(native+4,identity,10,2,3,4,prior));
        assert(!std::memcmp(prior,native+4,sizeof(prior)));
    }
    float saved[964];std::memcpy(saved,native,sizeof(saved));
    assert(!NextGenArmPalette::Left(native,identity,identity,22));
    assert(!std::memcmp(saved,native,sizeof(saved)));
    native[4+(Bones-1)*12]=std::numeric_limits<float>::quiet_NaN();std::memcpy(saved,native,sizeof(saved));
    assert(!NextGenArmPalette::Left(native,identity,identity,Bones));
    assert(!std::memcmp(saved,native,sizeof(saved)));
}
int main(){
    Contact<18>();Contact<20>();Contact<21>();Contact<23>();
    Combined<138,23>();Combined<120,20>();Combined<126,21>();
    float native[964]={};for(unsigned i=0;i<36;++i)std::memcpy(native+4+i*12,identity,48);
    for(unsigned i=436;i<964;++i)native[i]=float(i);
    float moved[964];std::memcpy(moved,native,sizeof(native));
    float left[12];std::memcpy(left,identity,48);left[3]=.2f;left[7]=-.13f;left[11]=.37f;
    assert(NextGenArmPalette::Left(moved,identity,left));
    for(unsigned i=0;i<18;++i)assert(!std::memcmp(moved+4+i*12,left,48));
    assert(!std::memcmp(moved,native,16));assert(!std::memcmp(moved+220,native+220,(964-220)*4));
    for(unsigned n=0;n<40;++n){
        const float a=float(n)*.13f,c=std::cos(a),s=std::sin(a);
        const float parent[12]={c,0,s,.3f,0,1,0,-.2f,-s,0,c,.1f};
        const float target[12]={1,0,0,-.4f,0,c,-s,.15f,0,s,c,.2f};
        float palette[964];std::memcpy(palette,native,sizeof(palette));
        assert(NextGenArmPalette::Left(palette,parent,target));
        for(unsigned bone=0;bone<18;++bone)for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col){
            double actual=col==3?parent[r*4+3]:0.;
            for(unsigned k=0;k<3;++k)actual+=double(parent[r*4+k])*palette[4+bone*12+k*4+col];
            assert(std::fabs(actual-target[r*4+col])<.000001);
        }
        assert(!std::memcmp(palette+220,native+220,(964-220)*4));
    }
    float invalid[964];std::memcpy(invalid,native,sizeof(native));invalid[4+17*12]=std::numeric_limits<float>::quiet_NaN();
    float saved[964];std::memcpy(saved,invalid,sizeof(saved));assert(!NextGenArmPalette::Left(invalid,identity,left));assert(!std::memcmp(saved,invalid,sizeof(saved)));
    NextGenArmPalette::History<108> history;float previous[432]={};
    assert(!history.Previous(native+4,identity,2,3,4,5,previous));
    history.Store(native+4,moved+4,identity,1,3,4,5);
    assert(history.Previous(native+4,identity,2,3,4,5,previous));assert(!std::memcmp(previous,moved+4,sizeof(previous)));
    assert(!history.Previous(native+4,identity,3,3,4,5,previous));
    assert(!history.Previous(native+4,identity,2,6,4,5,previous));
    assert(!history.Previous(native+4,identity,2,3,6,5,previous));
    assert(!history.Previous(native+4,identity,2,3,4,6,previous));
    assert(!history.Previous(native+4,left,2,3,4,5,previous));
    // A tracking-loss frame renders native current but must still consume the
    // preceding modified palette. Its following frame consumes native current.
    assert(history.Previous(native+4,identity,2,3,4,5,previous));
    assert(!std::memcmp(previous,moved+4,sizeof(previous)));
    history.Store(native+4,native+4,identity,2,3,4,5);
    assert(history.Previous(native+4,identity,3,3,4,5,previous));
    assert(!std::memcmp(previous,native+4,sizeof(previous)));
    native[16]+=.001f;assert(!history.Previous(native+4,identity,3,3,4,5,previous));native[16]-=.001f;
    history.Reset();assert(!history.Previous(native+4,identity,2,3,4,5,previous));
    // Fallback's native current is retained as the next actual submission.
    NextGenArmPalette::History<24> sleeves;sleeves.Store(native+4,native+4,identity,2,3,4,5);
    assert(sleeves.Previous(native+4,identity,3,3,4,5,previous));assert(!std::memcmp(previous,native+4,24*16));
    std::puts("NextGen arm palettes: atomic left-only transport and exact scoped native history pass");
}
