#include "../ThirdParty/3Dmigoto/DirectX11/HandArmRigRuntime.h"
#include <fstream>
#include <filesystem>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace HandArmRigData;
static unsigned checks=0;
static void Require(bool condition){++checks;if(!condition){std::fprintf(stderr,"Failed check %u\n",checks);std::exit(1);}}
static void Checksum(std::vector<unsigned char>& bytes){
    const uint64_t value=Fingerprint(bytes.data(),bytes.size()-8);
    std::memcpy(bytes.data()+bytes.size()-8,&value,8);
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::ifstream file(argv[1],std::ios::binary);
    if(!file)return 2;
    std::vector<unsigned char> source((std::istreambuf_iterator<char>(file)),{});
    Require(source.size()==ByteWidth);
    unsigned char mesh[32],skeleton[32];
    std::memcpy(mesh,source.data()+40,32);std::memcpy(skeleton,source.data()+72,32);
    Rig good={};Require(Decode(source.data(),source.size(),mesh,skeleton,good));Require(Valid(good));
    auto reject=[&](const void* data,size_t size,const unsigned char* m,const unsigned char* s){
        Rig unchanged=good;Require(!Decode(data,size,m,s,unchanged));Require(!std::memcmp(&unchanged,&good,sizeof(good)));
    };
    reject(nullptr,source.size(),mesh,skeleton);
    reject(source.data(),source.size(),nullptr,skeleton);
    reject(source.data(),source.size(),mesh,nullptr);
    for(size_t size=0;size<source.size();++size)reject(source.data(),size,mesh,skeleton);
    auto corrupt=source;corrupt.push_back(0);reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    for(size_t byte=0;byte<source.size();++byte)for(unsigned bit=0;bit<8;++bit){
        corrupt=source;corrupt[byte]^=1u<<bit;reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    }
    // Valid checksum cannot bypass identity, version, layout or anatomical validation.
    for(unsigned offset:{0u,4u,8u,12u,16u,20u,24u,32u,40u,72u}){
        corrupt=source;corrupt[offset]^=1;Checksum(corrupt);reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    }
    for(unsigned i=0;i<FloatCount;++i){
        corrupt=source;const float nan=std::numeric_limits<float>::quiet_NaN();
        std::memcpy(corrupt.data()+104+i*4,&nan,4);Checksum(corrupt);reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    }
    for(unsigned frame=0;frame<26;++frame){
        corrupt=source;const float zero=0;
        std::memcpy(corrupt.data()+104+frame*48,&zero,4);Checksum(corrupt);reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    }
    corrupt=source;const float shifted=100;
    std::memcpy(corrupt.data()+104+8*48+12,&shifted,4);Checksum(corrupt);reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    for(unsigned length=0;length<4;++length){
        corrupt=source;const float negative=-1;
        std::memcpy(corrupt.data()+104+26*48+length*4,&negative,4);Checksum(corrupt);reject(corrupt.data(),corrupt.size(),mesh,skeleton);
    }
    const auto path=std::filesystem::path(argv[1]).wstring();Runtime loaded;
    Require(loaded.Initialize(path.c_str(),mesh,skeleton));Require(loaded.Get()!=nullptr);
    const auto* stable=loaded.Get();
    // Cached calls never reopen a path or revalidate file bytes, even if the
    // caller no longer supplies a usable path. Explicit invalidation owns retry.
    for(unsigned i=0;i<1000;++i){Require(loaded.Initialize(nullptr,nullptr,nullptr));Require(loaded.Get()==stable);}
    loaded.Reset();Require(loaded.Get()==nullptr);
    Require(!loaded.Initialize(nullptr,mesh,skeleton));
    Require(!loaded.Initialize(path.c_str(),mesh,skeleton));Require(loaded.Get()==nullptr);
    loaded.Reset();Require(loaded.Initialize(path.c_str(),mesh,skeleton));Require(loaded.Get()!=nullptr);
    std::printf("ARM1 exported-asset decode and malformed-input checks passed: %u\n",checks);
}
