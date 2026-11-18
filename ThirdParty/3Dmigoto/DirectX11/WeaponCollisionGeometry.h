#pragma once
#include "WorldContact.h"
#include <cstring>
#include <cstdint>

// Private game-derived bounds prepared from the owner's native asset package.
// Decode/cache on asset acquisition only. Frame work transforms the existing
// bounded bone envelopes; it never visits vertices, allocates or reads the GPU.
namespace WeaponCollisionGeometry {
constexpr unsigned MaxAssets=256,MaxBones=128,NameBytes=160;
struct Influence {unsigned bone=0;WorldContact::Vec low,high;};
struct Pattern {std::uint8_t bones[4],weights[4];};
struct Edge {std::uint32_t a[4],b[4];};
struct Asset {
    char name[NameBytes]={};unsigned char sha[32]={};
    unsigned count=0;Influence influences[MaxBones];
    unsigned patternCount=0,edgeCount=0;Pattern patterns[512];Edge edges[256];
};
inline std::uint64_t Hash(const unsigned char* bytes,std::size_t count){
    std::uint64_t hash=14695981039346656037ull;
    for(std::size_t i=0;i<count;++i){hash^=bytes[i];hash*=1099511628211ull;}return hash;
}
class Catalogue {
    Asset assets_[MaxAssets];unsigned count_=0;
    static bool Read(const unsigned char*& at,const unsigned char* end,void* out,std::size_t bytes){
        if(bytes>std::size_t(end-at))return false;
        std::memcpy(out,at,bytes);at+=bytes;return true;
    }
public:
    bool Decode(const void* source,std::size_t size){
        count_=0;if(!source||size<24||size>4*1024*1024)return false;
        const auto* begin=static_cast<const unsigned char*>(source);const auto* at=begin;
        const auto* end=begin+size-8;std::uint64_t seal=0;std::memcpy(&seal,end,8);
        if(std::memcmp(begin,"MWCOLL3\0",8)||Hash(begin,size-8)!=seal)return false;
        at+=8;std::uint32_t version=0,count=0;
        if(!Read(at,end,&version,4)||version!=3||!Read(at,end,&count,4)||!count||count>MaxAssets)return false;
        for(unsigned i=0;i<count;++i){auto& asset=assets_[i];std::uint32_t bones=0;
            if(!Read(at,end,asset.name,NameBytes)||!std::memchr(asset.name,0,NameBytes)
                ||!asset.name[0]||!Read(at,end,asset.sha,32)||!Read(at,end,&bones,4)||!bones||bones>MaxBones)return false;
            for(unsigned previous=0;previous<i;++previous)
                if(!std::strcmp(asset.name,assets_[previous].name))return false;
            asset.count=bones;
            for(unsigned j=0;j<bones;++j){auto& b=asset.influences[j];
                if(!Read(at,end,&b.bone,4)||b.bone>=MaxBones||!Read(at,end,&b.low,12)||!Read(at,end,&b.high,12)
                    ||!WorldCollisionQuery::Finite(b.low)||!WorldCollisionQuery::Finite(b.high)
                    ||b.low.x>b.high.x||b.low.y>b.high.y||b.low.z>b.high.z
                    ||WorldContact::Length(b.low)>100||WorldContact::Length(b.high)>100)return false;
                for(unsigned previous=0;previous<j;++previous)
                    if(asset.influences[previous].bone==b.bone)return false;
            }
            std::uint32_t influences[4]={};for(unsigned j=0;j<bones;++j)
                influences[asset.influences[j].bone/32]|=1u<<(asset.influences[j].bone%32);
            if(!Read(at,end,&asset.patternCount,4)||asset.patternCount>512)return false;
            for(unsigned j=0;j<asset.patternCount;++j){auto& p=asset.patterns[j];
                if(!Read(at,end,&p,8))return false;unsigned sum=0;
                for(unsigned k=0;k<4;++k){sum+=p.weights[k];if(!p.weights[k])continue;
                    if(p.bones[k]>=MaxBones||!(influences[p.bones[k]/32]&(1u<<(p.bones[k]%32))))return false;
                    for(unsigned previous=0;previous<k;++previous)
                        if(p.weights[previous]&&p.bones[previous]==p.bones[k])return false;
                }if(sum!=255)return false;
            }
            if(!Read(at,end,&asset.edgeCount,4)||asset.edgeCount>256||(!asset.patternCount&&asset.edgeCount))return false;
            for(unsigned j=0;j<asset.edgeCount;++j){auto& edge=asset.edges[j];
                if(!Read(at,end,&edge,32))return false;bool a=false,b=false;
                for(unsigned k=0;k<4;++k){if((edge.a[k]|edge.b[k])&~influences[k])return false;
                    a=a||edge.a[k]!=0;b=b||edge.b[k]!=0;}
                if(!a||!b)return false;
            }
        }
        if(at!=end)return false;count_=count;return true;
    }
    const Asset* Find(const char* name)const{
        if(!name)return nullptr;
        for(unsigned i=0;i<count_;++i)if(!std::strcmp(assets_[i].name,name))return assets_+i;
        return nullptr;
    }
    unsigned Count()const{return count_;}
};
struct Visibility {
    const Asset* asset=nullptr;std::uint32_t words[4]={};
    float fraction=1;bool origin=false;
    void Update(const Asset& source,const std::uint32_t* visible){
        if(asset==&source&&!std::memcmp(words,visible,16))return;
        asset=&source;std::memcpy(words,visible,16);unsigned minimum=255;origin=false;
        for(unsigned i=0;i<source.patternCount;++i){const auto& p=source.patterns[i];unsigned sum=0;
            for(unsigned k=0;k<4;++k)if(visible[p.bones[k]/32]&(1u<<(p.bones[k]%32)))sum+=p.weights[k];
            if(sum)minimum=(std::min)(minimum,sum);
        }
        fraction=float(minimum)/255.f;
        for(unsigned i=0;i<source.edgeCount;++i){const auto& edge=source.edges[i];bool a=false,b=false;
            for(unsigned k=0;k<4;++k){a=a||(edge.a[k]&visible[k])!=0;b=b||(edge.b[k]&visible[k])!=0;}
            if(a!=b){origin=true;break;}
        }
    }
};
struct Corners {
    WorldContact::Vec points[MaxBones*8];
    unsigned count=0;
};
// The current native skin matrix is +48 in each 144-byte bone record. Direct
// C127 comparison proved byte identity with every compact palette matrix of
// all three Duplet parts. The caller supplies the checked pose publication,
// visibility words, and the actual parent/reference mapping for this model.
inline bool Bounds(const Asset& asset,const float* skin,unsigned boneCount,unsigned strideFloats,
    const std::uint32_t* visible,const WorldContact::Affine& parent,
    WorldContact::Vec& minimum,WorldContact::Vec& maximum,Visibility* cached=nullptr,Corners* corners=nullptr){
    using namespace WorldContact;
    if(!skin||!visible||!boneCount||boneCount>MaxBones||strideFloats<12||strideFloats>256
        ||!asset.count||asset.count>MaxBones||!HandFingerPose::Finite(parent))return false;
    if(corners)corners->count=0;
    bool any=false;Vec lo,hi;
    for(unsigned i=0;i<asset.count;++i){const auto& b=asset.influences[i];
        if(b.bone>=boneCount)return false;
        if(!(visible[b.bone/32]&(1u<<(b.bone%32)))){
            // Compact complete-visibility encoding for articulated hand bounds.
            if(!asset.patternCount)return false;
            continue;
        }
        Affine bone;std::memcpy(bone.m,skin+b.bone*strideFloats,48);
        if(!HandFingerPose::Finite(bone))return false;
        const Affine transform=Product(parent,bone);
        for(unsigned corner=0;corner<8;++corner){
            const Vec p=Point(transform,{corner&1?b.high.x:b.low.x,corner&2?b.high.y:b.low.y,corner&4?b.high.z:b.low.z});
            if(!WorldCollisionQuery::Finite(p))return false;
            if(corners)corners->points[corners->count++]=p;
            if(!any){lo=hi=p;any=true;}else{
                lo={(std::min)(lo.x,p.x),(std::min)(lo.y,p.y),(std::min)(lo.z,p.z)};
                hi={(std::max)(hi.x,p.x),(std::max)(hi.y,p.y),(std::max)(hi.z,p.z)};
            }
        }
    }
    if(!any)return false;
    Visibility local;auto& visibility=cached?*cached:local;visibility.Update(asset,visible);
    // Hidden influences contribute an exact zero in model space. Keep their
    // measured weight fraction instead of expanding every tiny hidden weight
    // into an unnecessary full-length envelope to the model origin.
    const auto origin=Position(parent);
    if(corners&&(visibility.fraction<1||visibility.origin))return false;
    if(visibility.fraction<1){
        const auto l=Add(origin,Mul(Sub(lo,origin),visibility.fraction));
        const auto h=Add(origin,Mul(Sub(hi,origin),visibility.fraction));
        lo={(std::min)(lo.x,l.x),(std::min)(lo.y,l.y),(std::min)(lo.z,l.z)};
        hi={(std::max)(hi.x,h.x),(std::max)(hi.y,h.y),(std::max)(hi.z,h.z)};
    }
    // Only an indexed edge between an entirely collapsed and visible vertex
    // requires the full origin. Entirely hidden triangle islands are omitted.
    if(visibility.origin){
        lo={(std::min)(lo.x,origin.x),(std::min)(lo.y,origin.y),(std::min)(lo.z,origin.z)};
        hi={(std::max)(hi.x,origin.x),(std::max)(hi.y,origin.y),(std::max)(hi.z,origin.z)};
    }
    minimum=lo;maximum=hi;return true;
}
}
