#define NOMINMAX
#define METRO_SHARED_BODY_GRAB
#define METRO_PHYSICAL_THROWABLES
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
static unsigned checks=0;
static void verify(bool ok,unsigned line){++checks;if(!ok){printf("FAIL line %u\n",line);exit(1);}}
#define check(ok) verify((ok),__LINE__)
int main(){
    ThrowableFuseCue::Sprite sprites[ThrowableFuseCue::Capacity];
    check(!ThrowableFuseCue::Build(0,true,1,sprites));check(!ThrowableFuseCue::Build(4,true,1,sprites));
    check(!ThrowableFuseCue::Build(1,false,1,sprites));check(!ThrowableFuseCue::Build(1,true,-1,sprites));
    for(auto driver:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
        ComPtr<ID3D11Device> d;ComPtr<ID3D11DeviceContext> c;D3D_FEATURE_LEVEL level;
        check(SUCCEEDED(D3D11CreateDevice(nullptr,driver,nullptr,0,nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),&level,c.GetAddressOf())));
        ComPtr<ID3D11Device1> d1;ComPtr<ID3D11DeviceContext1> c1;check(SUCCEEDED(d.As(&d1))&&SUCCEEDED(c.As(&c1)));
        EquipmentGrabRenderer renderer;check(renderer.Init(d1.Get())&&renderer.InitFuse(d1.Get()));
        ComPtr<ID3D11Texture2D> textures[2],readback;ComPtr<ID3D11RenderTargetView> views[2];
        D3D11_TEXTURE2D_DESC desc={};desc.Width=desc.Height=256;desc.MipLevels=desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
        for(unsigned e=0;e<2;++e){check(SUCCEEDED(d->CreateTexture2D(&desc,nullptr,textures[e].GetAddressOf())));check(SUCCEEDED(d->CreateRenderTargetView(textures[e].Get(),nullptr,views[e].GetAddressOf())));}
        desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        check(SUCCEEDED(d->CreateTexture2D(&desc,nullptr,readback.GetAddressOf())));
        const float clear[4]={.05f,.05f,.05f,.4f};
        // Keep the sticky mesh's authored X offset plus the full spark cloud
        // inside both targets; edge clipping would bias the centroid test.
        const float projection[2][16]={{4,0,0,0,0,4,0,0,0,0,1,0,0,0,0,1},{4,0,0,0,0,4,0,0,0,0,1,0,0,0,0,1}};
        float clip[2][16];memcpy(clip,projection,sizeof(clip));clip[1][3]=.2f;
        D3D11_VIEWPORT viewport={0,0,256,256,0,1};ID3D11RenderTargetView* targets[2]={views[0].Get(),views[1].Get()};
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);c->OMSetRenderTargets(1,targets,nullptr);
        for(unsigned item=0;item<4;++item)for(bool armed:{false,true}){
            for(unsigned e=0;e<2;++e)c->ClearRenderTargetView(views[e].Get(),clear);
            check(renderer.DrawFuse(c1.Get(),targets,viewport,clip,projection,item,armed,1.123));
            float centres[2]={};unsigned pixels[2]={};
            for(unsigned e=0;e<2;++e){c->CopyResource(readback.Get(),textures[e].Get());D3D11_MAPPED_SUBRESOURCE m;
                check(SUCCEEDED(c->Map(readback.Get(),0,D3D11_MAP_READ,0,&m)));unsigned sum=0;
                for(unsigned y=0;y<256;++y)for(unsigned x=0;x<256;++x){const auto p=(unsigned char*)m.pData+y*m.RowPitch+x*4;
                    check(p[3]==102);if(p[0]>20){++pixels[e];sum+=x;}}
                c->Unmap(readback.Get(),0);if(pixels[e])centres[e]=float(sum)/pixels[e];
            }
            if(armed&&item){check(pixels[0]>10&&pixels[1]>10);check(std::abs(centres[1]-centres[0]-25.6f)<1.f);}
            else check(!pixels[0]&&!pixels[1]);
            D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);check(topology==D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
            ComPtr<ID3D11RenderTargetView> restored;c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);check(restored.Get()==targets[0]);
        }
        printf("PASS %s prepared-only RGB, stereo parallax, alpha and context preservation\n",driver==D3D_DRIVER_TYPE_HARDWARE?"hardware":"WARP");
    }
    printf("PASS %u checks\n",checks);
}
