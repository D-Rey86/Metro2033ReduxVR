#include "../ThirdParty/3Dmigoto/DirectX11/WeaponCollisionGeometry.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
using namespace WeaponCollisionGeometry;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"geometry check %u failed\n",checks);std::exit(1);}}
static void Append(std::vector<unsigned char>& bytes,const void* value,std::size_t count){
    const auto* p=static_cast<const unsigned char*>(value);bytes.insert(bytes.end(),p,p+count);
}
static void Seal(std::vector<unsigned char>& bytes){const auto seal=Hash(bytes.data(),bytes.size());Append(bytes,&seal,8);}
static std::vector<unsigned char> Package(){
    std::vector<unsigned char> bytes;Append(bytes,"MWCOLL3\0",8);
    unsigned version=3,count=1;Append(bytes,&version,4);Append(bytes,&count,4);
    char name[NameBytes]="synthetic/two-bone";unsigned char sha[32]={};
    Append(bytes,name,sizeof(name));Append(bytes,sha,sizeof(sha));count=2;Append(bytes,&count,4);
    const Influence bones[]={{0,{-1,-2,-3},{2,3,4}},{3,{-4,-1,-2},{1,2,3}}};
    for(const auto& b:bones){Append(bytes,&b.bone,4);Append(bytes,&b.low,12);Append(bytes,&b.high,12);}
    count=2;Append(bytes,&count,4);const Pattern patterns[]={{{0,0,0,0},{255,0,0,0}},{{3,0,0,0},{255,0,0,0}}};
    Append(bytes,patterns,sizeof(patterns));count=0;Append(bytes,&count,4);
    Seal(bytes);return bytes;
}
static Catalogue catalogue; // Bounded large cache belongs outside a callback stack.
int main(){
    auto bytes=Package();Check(catalogue.Decode(bytes.data(),bytes.size()));Check(catalogue.Count()==1);
    const auto* asset=catalogue.Find("synthetic/two-bone");Check(asset&&asset->count==2);Check(!catalogue.Find("missing"));
    for(std::size_t n=0;n<bytes.size();++n){Check(!catalogue.Decode(bytes.data(),n));Check(catalogue.Count()==0);}
    for(std::size_t n=0;n<bytes.size();n+=7){auto corrupt=bytes;corrupt[n]^=1;Check(!catalogue.Decode(corrupt.data(),corrupt.size()));}
    auto duplicate=bytes;unsigned zero=0;std::memcpy(duplicate.data()+16+NameBytes+32+4+28,&zero,4);
    duplicate.resize(duplicate.size()-8);Seal(duplicate);Check(!catalogue.Decode(duplicate.data(),duplicate.size()));
    Check(catalogue.Decode(bytes.data(),bytes.size()));asset=catalogue.Find("synthetic/two-bone");
    float native[4*36]={};
    auto a=HandFingerPose::Identity(),b=HandFingerPose::Identity();b.m[0]=0;b.m[1]=-1;b.m[4]=1;b.m[5]=0;
    b.m[3]=3;b.m[7]=4;b.m[11]=-2;std::memcpy(native+12,a.m,48);std::memcpy(native+3*36+12,b.m,48);
    auto parent=HandFingerPose::Identity();parent.m[3]=12;parent.m[7]=-7;parent.m[11]=5;
    std::uint32_t visible[]={9,0,0,0};WorldContact::Vec low,high;
    Check(Bounds(*asset,native+12,4,36,visible,parent,low,high));
    // Independently transform/weight interior points, including influences in
    // different rotating bones. Every convex skinned point must be enclosed.
    for(unsigned i=0;i<=100;++i){const float t=i/100.f;
        const WorldContact::Vec p={-1+2*t,-1+t,-2+3*t};
        const auto x=WorldContact::Point(a,p),y=WorldContact::Point(b,p);
        const auto posed=WorldContact::Point(parent,WorldContact::Add(WorldContact::Mul(x,t),WorldContact::Mul(y,1-t)));
        Check(posed.x>=low.x&&posed.x<=high.x&&posed.y>=low.y&&posed.y<=high.y&&posed.z>=low.z&&posed.z<=high.z);
    }
    visible[0]=1;Check(Bounds(*asset,native+12,4,36,visible,parent,low,high));Check(low.x==11&&high.x==14);
    visible[0]=0;Check(!Bounds(*asset,native+12,4,36,visible,parent,low,high));
    Asset mixed=*asset;mixed.edgeCount=1;mixed.edges[0]={{1,0,0,0},{8,0,0,0}};
    visible[0]=8;Check(Bounds(mixed,native+12,4,36,visible,parent,low,high));
    Check(low.x<=parent.m[3]&&high.x>=parent.m[3]&&low.z<=parent.m[11]&&high.z>=parent.m[11]);
    mixed=*asset;mixed.patternCount=3;mixed.patterns[2]={{0,3,0,0},{254,1,0,0}};
    mixed.edgeCount=1;mixed.edges[0]={{1,0,0,0},{9,0,0,0}};visible[0]=1;
    Visibility cached;Check(Bounds(mixed,native+12,4,36,visible,parent,low,high,&cached));
    Check(!cached.origin&&std::fabs(cached.fraction-254.f/255)<1.e-7f);
    Check(low.x==11&&high.x==14); // Origin stays inside this synthetic X range.
    mixed=*asset;mixed.patternCount=0;mixed.edgeCount=0;visible[0]=9;
    Check(Bounds(mixed,native+12,4,36,visible,parent,low,high));
    visible[0]=1;Check(!Bounds(mixed,native+12,4,36,visible,parent,low,high));
    visible[0]=9;Check(!Bounds(*asset,native+12,3,36,visible,parent,low,high));
    Check(!Bounds(*asset,nullptr,4,36,visible,parent,low,high));
    std::puts("Weapon collision geometry checks passed");std::printf("%u checks\n",checks);
}
