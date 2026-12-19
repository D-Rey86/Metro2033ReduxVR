#define NOMINMAX
#define METRO_SHARED_BODY_GRAB
#include <Windows.h>
#include <d3dcompiler.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabRenderer.h"
namespace VRPose {void Multiply4x4Affine3x4(const float* a,const float* b,float* out){
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)out[r*4+c]=a[r*4]*b[c]+a[r*4+1]*b[4+c]+a[r*4+2]*b[8+c]+(c==3?a[r*4+3]:0);
}}
using Microsoft::WRL::ComPtr;
static void verify(bool ok,unsigned line){if(!ok){printf("FAIL line %u\n",line);exit(1);}}
#define check(ok) verify((ok),__LINE__)
int main(){for(auto driver:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
    ComPtr<ID3D11Device> d;ComPtr<ID3D11DeviceContext> c;D3D_FEATURE_LEVEL level;
    check(SUCCEEDED(D3D11CreateDevice(nullptr,driver,nullptr,0,nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),&level,c.GetAddressOf())));
    ComPtr<ID3D11Device1> d1;ComPtr<ID3D11DeviceContext1> c1;check(SUCCEEDED(d.As(&d1))&&SUCCEEDED(c.As(&c1)));
    EquipmentGrabRenderer renderer;check(renderer.Init(d1.Get()));
    ComPtr<ID3D11Texture2D> textures[2],readback;ComPtr<ID3D11RenderTargetView> views[2];
    D3D11_TEXTURE2D_DESC desc={};desc.Width=desc.Height=128;desc.MipLevels=desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
    const float clear[4]={};for(unsigned e=0;e<2;++e){check(SUCCEEDED(d->CreateTexture2D(&desc,nullptr,textures[e].GetAddressOf())));check(SUCCEEDED(d->CreateRenderTargetView(textures[e].Get(),nullptr,views[e].GetAddressOf())));c->ClearRenderTargetView(views[e].Get(),clear);}
    desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;check(SUCCEEDED(d->CreateTexture2D(&desc,nullptr,readback.GetAddressOf())));
    float eyes[2][16]={{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},{1,0,0,.2f,0,1,0,0,0,0,1,0,0,0,0,1}};
    VRPose::EquipmentGrabBox box={{1,0,0,0,0,1,0,0,0,0,1,.5f},{-.3f,-.2f,-.1f},{.3f,.2f,.1f},2,true};
    D3D11_VIEWPORT viewport={0,0,128,128,0,1};ID3D11RenderTargetView* targets[2]={views[0].Get(),views[1].Get()};
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);c->OMSetRenderTargets(1,targets,nullptr);
    check(renderer.Draw(c1.Get(),targets,viewport,eyes,&box,1));
    D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);check(topology==D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
    ComPtr<ID3D11RenderTargetView> restored;c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);check(restored.Get()==targets[0]);
    float centre[2];for(unsigned e=0;e<2;++e){c->CopyResource(readback.Get(),textures[e].Get());D3D11_MAPPED_SUBRESOURCE m;check(SUCCEEDED(c->Map(readback.Get(),0,D3D11_MAP_READ,0,&m)));unsigned count=0,sum=0;
        for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const auto pixel=(unsigned char*)m.pData+y*m.RowPitch+x*4;if(pixel[0]||pixel[1]||pixel[2]){++count;sum+=x;}}
        c->Unmap(readback.Get(),0);check(count>100);centre[e]=float(sum)/count;
    }
    check(centre[1]-centre[0]>10&&centre[1]-centre[0]<15);printf("PASS %s stereo pixels and state restoration\n",driver==D3D_DRIVER_TYPE_HARDWARE?"hardware":"WARP");
    // Full calibration capacity: nine equipment types, five syringe slots and
    // two hand contacts. The knife (id5) is an item, not the old hand sentinel.
    VRPose::EquipmentGrabBox boxes[EquipmentGrab::MaxBoxes];
    for(unsigned i=0;i<EquipmentGrab::MaxBoxes;++i){boxes[i]=box;boxes[i].item=i<13?i%EquipmentGrab::Count:EquipmentGrab::HandBoxItem;}
    check(renderer.Draw(c1.Get(),targets,viewport,eyes,boxes,EquipmentGrab::MaxBoxes));
    check(!renderer.Draw(c1.Get(),targets,viewport,eyes,boxes,EquipmentGrab::MaxBoxes+1));
    c->IAGetPrimitiveTopology(&topology);check(topology==D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
    for(unsigned e=0;e<2;++e)c->ClearRenderTargetView(views[e].Get(),clear);
    VRPose::ThrowableHolder holders[4]={};holders[0].counter=true;holders[0].count=10;holders[0].item=true;
    holders[0].mount[2]=holders[0].mount[5]=holders[0].mount[8]=1.f;
    holders[0].mount[3]=0;holders[0].mount[7]=-.1f;holders[0].mount[11]=.5f;
    // Magnify the metre-sized glyphs for this offscreen pixel test only.
    for(unsigned e=0;e<2;++e){eyes[e][0]=eyes[e][5]=10.f;eyes[e][3]=e?.25f:0.f;}
    check(renderer.DrawCounts(c1.Get(),targets,viewport,eyes,holders));
    c->IAGetPrimitiveTopology(&topology);check(topology==D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
    restored.Reset();c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);check(restored.Get()==targets[0]);
    for(unsigned e=0;e<2;++e){c->CopyResource(readback.Get(),textures[e].Get());D3D11_MAPPED_SUBRESOURCE m;
        check(SUCCEEDED(c->Map(readback.Get(),0,D3D11_MAP_READ,0,&m)));unsigned bright=0,sum=0;
        for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const auto pixel=(unsigned char*)m.pData+y*m.RowPitch+x*4;
            if(pixel[0]>100){++bright;sum+=x;}}
        c->Unmap(readback.Get(),0);printf("Count eye %u bright pixels %u\n",e,bright);check(bright>30);centre[e]=float(sum)/bright;
    }
    printf("Count centres %.6f %.6f difference %.6f\n",centre[0],centre[1],centre[1]-centre[0]);
    check(std::abs(centre[1]-centre[0]-16.f)<.1f);
    for(auto& h:holders)h.counter=false;
    for(unsigned e=0;e<2;++e)c->ClearRenderTargetView(views[e].Get(),clear);
    check(renderer.DrawCounts(c1.Get(),targets,viewport,eyes,holders));
    c->CopyResource(readback.Get(),textures[0].Get());D3D11_MAPPED_SUBRESOURCE m;
    check(SUCCEEDED(c->Map(readback.Get(),0,D3D11_MAP_READ,0,&m)));bool empty=true;
    for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128*4;++x)empty=empty&&((unsigned char*)m.pData)[y*m.RowPitch+x]==0;
    c->Unmap(readback.Get(),0);check(empty);
    printf("PASS %s contextual count stereo pixels, hidden counts and state restoration\n",driver==D3D_DRIVER_TYPE_HARDWARE?"hardware":"WARP");
}}
