// Executes Metro's captured native VS, not a substitute inspection shader.
// Stream output checks every approved asset vertex and both reparented eyes.
#define NOMINMAX
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualPass.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerGeometry.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT hr){if(FAILED(hr))std::fprintf(stderr,"HRESULT %08lX\n",(unsigned long)hr);Check(SUCCEEDED(hr));}
static std::vector<unsigned char> Read(const std::string& path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);Check(bool(f));
    const auto size=f.tellg();Check(size>0&&size<64*1024*1024);
    std::vector<unsigned char> bytes(static_cast<size_t>(size));f.seekg(0);
    f.read(reinterpret_cast<char*>(bytes.data()),size);Check(bool(f));return bytes;
}
static ComPtr<ID3D11Buffer> Buffer(ID3D11Device1*d,UINT flags,const void* data,UINT size){
    D3D11_BUFFER_DESC desc={};desc.ByteWidth=size;desc.BindFlags=flags;desc.Usage=D3D11_USAGE_DEFAULT;
    D3D11_SUBRESOURCE_DATA init={};init.pSysMem=data;ComPtr<ID3D11Buffer>b;
    HR(d->CreateBuffer(&desc,data?&init:nullptr,b.GetAddressOf()));return b;
}
int main(int argc,char**argv){
    Check(argc>=2);const bool hardware=argc>2&&!std::strcmp(argv[2],"--hardware");
    std::vector<unsigned char> mountParents;
    if(argc>3){mountParents=Read(argv[3]);Check(mountParents.size()==6*12*sizeof(float));}
    std::vector<unsigned char> projectionFixtures;
    if(argc>4){projectionFixtures=Read(argv[4]);Check(projectionFixtures.size()==4*28*sizeof(float));}
    const unsigned mountPoseEnd=3+static_cast<unsigned>(mountParents.size()/(12*sizeof(float)));
    const unsigned poses=mountPoseEnd+static_cast<unsigned>(projectionFixtures.size()/(28*sizeof(float)));
    ComPtr<ID3D11Device>base;ComPtr<ID3D11DeviceContext>bc;D3D_FEATURE_LEVEL level;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,
        nullptr,0,nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),&level,bc.GetAddressOf()));
    ComPtr<ID3D11Device1>d;ComPtr<ID3D11DeviceContext1>c;HR(base.As(&d));HR(bc.As(&c));
    const char* names[]={"body","detail-99","detail-180-a","detail-84","detail-180-b","detail-180-c"};
    const UINT originalCounts[]={4590,35,46,30,64,46};
    const UINT indexCounts[]={15147,99,180,84,180,180};
    D3D11_INPUT_ELEMENT_DESC layoutDesc[]={
        {"POSITION",0,DXGI_FORMAT_R16G16B16A16_SINT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,8,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TANGENT",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"BINORMAL",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"BONES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"WEIGHTS",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R16G16_SINT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"xform",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"xform",1,DXGI_FORMAT_R32G32B32A32_FLOAT,1,16,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"xform",2,DXGI_FORMAT_R32G32B32A32_FLOAT,1,32,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"xform",3,DXGI_FORMAT_R32G32B32A32_FLOAT,1,48,D3D11_INPUT_PER_INSTANCE_DATA,1}};
    for(unsigned pass=0;pass<6;++pass){
        const std::string dir=std::string(argv[1])+"/"+names[pass]+"/";
        auto vertices=Read(dir+"vertices.bin"),indices=Read(dir+"indices.bin");
        auto expected=Read(dir+"expected.bin"),instance=Read(dir+"instance.bin");
        auto shader=Read(dir+"vertex-shader.bin"),camera=Read(dir+"cb1.bin");
        const UINT count=static_cast<UINT>(vertices.size()/32);
        Check(vertices.size()%32==0&&count==originalCounts[pass]+(pass==0?603:0));
        Check(indices.size()==indexCounts[pass]*4&&expected.size()==count*32&&instance.size()==64);
        const UINT* ix=reinterpret_cast<const UINT*>(indices.data());
        for(UINT i=0;i<indexCounts[pass];++i)Check(ix[i]<count);
        Check(camera.size()>=160);
        // Identity projection exposes exact native view positions through SV_Position.
        float* cam=reinterpret_cast<float*>(camera.data());
        for(unsigned i=0;i<16;++i)cam[24+i]=(i%5==0)?1.f:0.f;
        ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11GeometryShader>so;
        ComPtr<ID3D11InputLayout>layout;
        HR(d->CreateVertexShader(shader.data(),shader.size(),nullptr,vs.GetAddressOf()));
        HR(d->CreateInputLayout(layoutDesc,11,shader.data(),shader.size(),layout.GetAddressOf()));
        D3D11_SO_DECLARATION_ENTRY entries[]={
            {0,"SV_Position",0,0,4,0},{0,"TEXCOORD",0,0,2,0},{0,"TEXCOORD",2,0,3,0}};
        const UINT floats=pass==0?9:6,stride=floats*4;
        HR(d->CreateGeometryShaderWithStreamOutput(shader.data(),shader.size(),entries,pass==0?3:2,
            &stride,1,D3D11_SO_NO_RASTERIZED_STREAM,nullptr,so.GetAddressOf()));
        auto vb=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,vertices.data(),static_cast<UINT>(vertices.size()));
        auto ivb=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,instance.data(),64);
        auto cb1=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,camera.data(),static_cast<UINT>(camera.size()));
        auto surface=Read(dir+"cb5.bin"),bones=Read(dir+"cb8.bin");
        auto cb5=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,surface.data(),static_cast<UINT>(surface.size()));
        auto cb8=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,bones.data(),static_cast<UINT>(bones.size()));
        auto out=Buffer(d.Get(),D3D11_BIND_STREAM_OUTPUT,nullptr,count*stride);
        D3D11_BUFFER_DESC rd={};rd.ByteWidth=count*stride;rd.Usage=D3D11_USAGE_STAGING;rd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Buffer>readback;HR(d->CreateBuffer(&rd,nullptr,readback.GetAddressOf()));
        c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
        ID3D11Buffer* buffers[]={vb.Get(),ivb.Get()};UINT strides[]={32,64},offsets[]={0,0};
        c->IASetVertexBuffers(0,2,buffers,strides,offsets);c->VSSetShader(vs.Get(),nullptr,0);
        c->GSSetShader(so.Get(),nullptr,0);c->PSSetShader(nullptr,nullptr,0);
        ID3D11Buffer*b=cb1.Get();c->VSSetConstantBuffers(1,1,&b);
        b=cb5.Get();c->VSSetConstantBuffers(5,1,&b);b=cb8.Get();c->VSSetConstantBuffers(8,1,&b);
        float maxOriginal=0,maxRepair=0;
        for(unsigned pose=0;pose<poses;++pose){
            // Native pose, then an asymmetric rigid reparent for each eye.
            float parent[12]={1,0,0,0,0,1,0,0,0,0,1,0};
            if(pose){parent[0]=0;parent[2]=1;parent[8]=-1;parent[10]=0;
                parent[3]=pose==1?-.032f:.032f;parent[7]=-.27f;parent[11]=.41f;}
            if(pose>=3&&pose<mountPoseEnd)std::memcpy(parent,mountParents.data()+(pose-3)*sizeof(parent),sizeof(parent));
            float projection[16];for(unsigned i=0;i<16;++i)projection[i]=(i%5==0)?1.f:0.f;
            if(pose>=mountPoseEnd){
                const auto* fixture=projectionFixtures.data()+(pose-mountPoseEnd)*28*sizeof(float);
                std::memcpy(parent,fixture,sizeof(parent));
                std::memcpy(projection,fixture+sizeof(parent),sizeof(projection));
            }
            std::memcpy(cam+24,projection,sizeof(projection));
            c->UpdateSubresource(cb1.Get(),0,nullptr,camera.data(),0,0);
            float transformed[16];ReparentInstance(parent,reinterpret_cast<const float*>(instance.data()),transformed);
            Check(!std::memcmp(transformed+12,instance.data()+12*sizeof(float),4*sizeof(float)));
            c->UpdateSubresource(ivb.Get(),0,nullptr,transformed,0,0);
            b=out.Get();UINT zero=0;c->SOSetTargets(1,&b,&zero);c->DrawInstanced(count,1,0,0);
            c->SOSetTargets(0,nullptr,nullptr);c->CopyResource(readback.Get(),out.Get());
            D3D11_MAPPED_SUBRESOURCE mapped={};HR(c->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped));
            const float* actual=static_cast<const float*>(mapped.pData);
            const float* reference=reinterpret_cast<const float*>(expected.data());
            for(UINT v=0;v<count;++v){
                const float* e=reference+v*8;const float* a=actual+v*floats;
                float error2=0;
                float viewPosition[4]={0,0,0,1};
                for(unsigned axis=0;axis<3;++axis){viewPosition[axis]=parent[axis*4+3];
                    for(unsigned j=0;j<3;++j)viewPosition[axis]+=parent[axis*4+j]*e[j];}
                float clip[4]={};
                for(unsigned axis=0;axis<4;++axis)for(unsigned j=0;j<4;++j)
                    clip[axis]+=projection[axis*4+j]*viewPosition[j];
                for(unsigned axis=0;axis<3;++axis){
                    const float delta=a[axis]-clip[axis];error2+=delta*delta;Check(std::isfinite(a[axis]));
                }
                const float error=std::sqrt(error2);const bool repair=v>=originalCounts[pass];
                Check(error<(repair?.00032f:.000002f));
                if(repair)maxRepair=std::max(maxRepair,error);else maxOriginal=std::max(maxOriginal,error);
                Check(std::fabs(a[3]-clip[3])<(pose<mountPoseEnd?1e-6f:(repair?.00032f:.000002f)));
                Check(std::fabs(a[4]-e[6])<.00025f&&std::fabs(a[5]-e[7])<.00025f);
                if(pass==0){
                    const float length=std::sqrt(a[6]*a[6]+a[7]*a[7]+a[8]*a[8]);Check(length>0);
                    for(unsigned axis=0;axis<3;++axis){
                        float normal=0;for(unsigned j=0;j<3;++j)normal+=parent[axis*4+j]*e[3+j];
                        Check(std::fabs(a[6+axis]/length-normal)<.008f);
                    }
                }
            }
            c->Unmap(readback.Get(),0);
        }
        if(pass==0){
            ChargerGeometry repaired;
            Check(!repaired.Initialize(d.Get(),c.Get(),vertices.data(),vertices.size()-1,indices.data(),indices.size()));
            Check(repaired.Initialize(d.Get(),c.Get(),vertices.data(),vertices.size(),indices.data(),indices.size()));
            Check(!repaired.Draw(nullptr,0));
            Check(!repaired.Draw(c.Get(),0)); // point list must not be replaced
            auto originalIB=Buffer(d.Get(),D3D11_BIND_INDEX_BUFFER,indices.data(),static_cast<UINT>(indices.size()));
            c->IASetIndexBuffer(originalIB.Get(),DXGI_FORMAT_R16_UINT,8);
            UINT originalStride=32,originalOffset=32;b=vb.Get();
            c->IASetVertexBuffers(0,1,&b,&originalStride,&originalOffset);
            c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            c->GSSetShader(nullptr,nullptr,0);
            Check(repaired.Draw(c.Get(),0));
            ComPtr<ID3D11Buffer> restoredVB,restoredIB,restoredInstance,restoredPalette;
            UINT checkStride=0,checkOffset=0;DXGI_FORMAT checkFormat;
            c->IAGetVertexBuffers(0,1,restoredVB.GetAddressOf(),&checkStride,&checkOffset);
            Check(restoredVB.Get()==vb.Get()&&checkStride==32&&checkOffset==32);
            c->IAGetIndexBuffer(restoredIB.GetAddressOf(),&checkFormat,&checkOffset);
            Check(restoredIB.Get()==originalIB.Get()&&checkFormat==DXGI_FORMAT_R16_UINT&&checkOffset==8);
            c->IAGetVertexBuffers(1,1,restoredInstance.GetAddressOf(),&checkStride,&checkOffset);
            Check(restoredInstance.Get()==ivb.Get()&&checkStride==64&&checkOffset==0);
            c->VSGetConstantBuffers(8,1,restoredPalette.GetAddressOf());Check(restoredPalette.Get()==cb8.Get());
        }
        c->ClearState();
        std::printf("%s: %u vertices; max coordinate error original %.9f, repair %.9f; %u poses passed\n",
            names[pass],count,maxOriginal,maxRepair,poses);
    }
    std::printf("%u checks passed (%s), native vertex shaders; NOT material/phase/headset acceptance\n",checks,hardware?"hardware":"WARP");
}
