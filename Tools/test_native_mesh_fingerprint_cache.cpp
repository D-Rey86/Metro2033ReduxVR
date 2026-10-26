#define NOMINMAX
#include <d3d11_1.h>
#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>
using std::min;using std::max;
struct Buffer final:ID3D11Buffer {
    std::vector<unsigned char> bytes;
    explicit Buffer(unsigned size):bytes(size){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**)override{return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return 1;}
    ULONG STDMETHODCALLTYPE Release()override{return 1;}
    void STDMETHODCALLTYPE GetDevice(ID3D11Device** p)override{*p=nullptr;}
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID,UINT*,void*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID,UINT,const void*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID,const IUnknown*)override{return E_NOTIMPL;}
    void STDMETHODCALLTYPE GetType(D3D11_RESOURCE_DIMENSION*p)override{*p=D3D11_RESOURCE_DIMENSION_BUFFER;}
    void STDMETHODCALLTYPE SetEvictionPriority(UINT)override{}
    UINT STDMETHODCALLTYPE GetEvictionPriority()override{return 0;}
    void STDMETHODCALLTYPE GetDesc(D3D11_BUFFER_DESC*p)override{*p={};p->ByteWidth=UINT(bytes.size());}
};
static ID3D11Buffer* sIAIndexBuffer=nullptr,*sIAVertexBuffers[32]={};
static UINT sIAStrides[32]={32},sIAOffsets[32]={},sIAIndexOffset=0;
static DXGI_FORMAT sIAIndexFormat=DXGI_FORMAT_R16_UINT;
namespace StereoTwin {static unsigned long long gViewGeneration=1;}
static unsigned reads=0;static ID3D11Buffer* denied=nullptr;
static unsigned char* ReadBufferRange(ID3D11DeviceContext1*,ID3D11Buffer* source,UINT start,UINT count){
    ++reads;if(source==denied)return nullptr;
    auto& bytes=static_cast<Buffer*>(source)->bytes;
    if(start>bytes.size()||count>bytes.size()-start)return nullptr;
    auto* out=static_cast<unsigned char*>(std::malloc(count));std::memcpy(out,bytes.data()+start,count);return out;
}
#include "../ThirdParty/3Dmigoto/DirectX11/NativeArmMesh.inl"
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u reads=%u\n",checks,reads);std::exit(1);}}
static unsigned long long Hash(const Buffer& ib,const Buffer& vb){
    unsigned long long h=14695981039346656037ull;
    for(const auto* bytes:{&ib.bytes,&vb.bytes})for(unsigned char b:*bytes){h^=b;h*=1099511628211ull;}return h;
}
int main(){
    Buffer indices(12),vertices(128),other(128);
    const unsigned short faces[6]={0,1,2,0,2,3};std::memcpy(indices.bytes.data(),faces,12);
    for(unsigned i=0;i<128;++i)vertices.bytes[i]=static_cast<unsigned char>(i);other.bytes=vertices.bytes;
    sIAIndexBuffer=&indices;sIAVertexBuffers[0]=&vertices;
    auto* first=reinterpret_cast<ID3D11DeviceContext1*>(uintptr_t(1));
    auto* second=reinterpret_cast<ID3D11DeviceContext1*>(uintptr_t(2));
    const auto good=Hash(indices,vertices),bad=good^1ull;
    Check(MatchesIKHandFamilyGeometry(first,0,0,6,good)&&reads==2);
    Check(!MatchesIKHandFamilyGeometry(first,0,0,6,bad));
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    Check(reads==2); // Comparing another allowed hash cannot read the GPU again.
#else
    Check(reads==4);
#endif
    const auto before=reads;Check(MatchesIKHandFamilyGeometry(first,0,0,6,good)&&reads==before);
    ++StereoTwin::gViewGeneration;Check(MatchesIKHandFamilyGeometry(first,0,0,6,good)&&reads==before+2);
    Check(MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==before+4);
    sIAVertexBuffers[0]=&other;Check(MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==before+6);
    ++StereoTwin::gViewGeneration;reads=0;
    Check(!MatchesIKHandFamilyGeometry(second,0,0,6,bad)&&reads==2);
    Check(MatchesIKHandFamilyGeometry(second,0,0,6,good));
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    Check(reads==2); // A failed comparison still retains the exact measured hash.
#else
    Check(reads==4);
#endif
    ++StereoTwin::gViewGeneration;reads=0;denied=&indices;
    Check(!MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==1);
    Check(!MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==1);
    Check(!MatchesIKHandFamilyGeometry(second,0,0,6,bad));
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    Check(reads==1); // Invalid acquisition is cached separately from any hash.
#else
    Check(reads==2);
#endif
    denied=nullptr;++StereoTwin::gViewGeneration;reads=0;sIAIndexOffset=2;
    Check(!MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==0);
    sIAIndexOffset=0;Check(!MatchesIKHandFamilyGeometry(second,0,-1,6,good)&&reads==1);
    sIAIndexFormat=DXGI_FORMAT_R32_UINT;Check(!MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==1);
    sIAIndexFormat=DXGI_FORMAT_R16_UINT;sIAStrides[0]=16;
    Check(!MatchesIKHandFamilyGeometry(second,0,0,6,good)&&reads==1);
    sIAStrides[0]=32;Check(!MatchesIKHandFamilyGeometry(nullptr,0,0,6,good)&&reads==1);
    std::printf("Native mesh fingerprint cache: %u checks passed\n",checks);
}
