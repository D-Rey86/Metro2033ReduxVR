#include "../ThirdParty/3Dmigoto/DirectX11/NextGenVisualRoutes.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"NextGen routes FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT hr){Check(SUCCEEDED(hr));}
struct Fixture {
    ComPtr<ID3D11Texture2D> colors[2][6],depth[2];
    ComPtr<ID3D11RenderTargetView> views[2][6];
    ComPtr<ID3D11DepthStencilView> writable[2],readonly[2];
    ComPtr<ID3D11ShaderResourceView> sampled[2];
    NextGenRouteEye eyes[2];
    bool array;
    Fixture(ID3D11Device* d,bool a):array(a){
        const DXGI_FORMAT formats[]={DXGI_FORMAT_R16G16B16A16_FLOAT,DXGI_FORMAT_R8G8B8A8_SNORM,
            DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,DXGI_FORMAT_R16G16B16A16_FLOAT,DXGI_FORMAT_R16G16_FLOAT,DXGI_FORMAT_A8_UNORM};
        for(unsigned e=0;e<2;++e){
            D3D11_TEXTURE2D_DESC t={};t.Width=16;t.Height=12;t.MipLevels=1;t.ArraySize=array?2:1;
            t.SampleDesc.Count=1;t.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
            for(unsigned i=0;i<6;++i){
                t.Format=formats[i];
                if(array&&e)colors[e][i]=colors[0][i];else HR(d->CreateTexture2D(&t,nullptr,colors[e][i].GetAddressOf()));
                D3D11_RENDER_TARGET_VIEW_DESC v={};v.Format=t.Format;
                v.ViewDimension=array?D3D11_RTV_DIMENSION_TEXTURE2DARRAY:D3D11_RTV_DIMENSION_TEXTURE2D;
                if(array){v.Texture2DArray.FirstArraySlice=e;v.Texture2DArray.ArraySize=1;}
                HR(d->CreateRenderTargetView(colors[e][i].Get(),&v,views[e][i].GetAddressOf()));
            }
            auto& c=eyes[e].common;
            for(unsigned i=0;i<3;++i)c.body[i]=views[e][i].Get();
            c.transparent=views[e][3].Get();c.normal=views[e][1].Get();
            eyes[e].motion=views[e][4].Get();eyes[e].alpha=views[e][5].Get();
            t.Format=DXGI_FORMAT_R24G8_TYPELESS;t.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
            if(array&&e)depth[e]=depth[0];else HR(d->CreateTexture2D(&t,nullptr,depth[e].GetAddressOf()));
            D3D11_DEPTH_STENCIL_VIEW_DESC dv={};dv.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
            dv.ViewDimension=array?D3D11_DSV_DIMENSION_TEXTURE2DARRAY:D3D11_DSV_DIMENSION_TEXTURE2D;
            if(array){dv.Texture2DArray.FirstArraySlice=e;dv.Texture2DArray.ArraySize=1;}
            HR(d->CreateDepthStencilView(depth[e].Get(),&dv,writable[e].GetAddressOf()));
            dv.Flags=D3D11_DSV_READ_ONLY_DEPTH|D3D11_DSV_READ_ONLY_STENCIL;
            HR(d->CreateDepthStencilView(depth[e].Get(),&dv,readonly[e].GetAddressOf()));
            D3D11_SHADER_RESOURCE_VIEW_DESC sv={};sv.Format=DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
            sv.ViewDimension=array?D3D11_SRV_DIMENSION_TEXTURE2DARRAY:D3D11_SRV_DIMENSION_TEXTURE2D;
            if(array){sv.Texture2DArray.FirstArraySlice=e;sv.Texture2DArray.ArraySize=1;sv.Texture2DArray.MipLevels=1;}
            else sv.Texture2D.MipLevels=1;
            HR(d->CreateShaderResourceView(depth[e].Get(),&sv,sampled[e].GetAddressOf()));
            c.bodyDepth=writable[e].Get();c.detailDepth=readonly[e].Get();c.sampledDepth=sampled[e].Get();
        }
    }
    void Pixel(ID3D11Device* d,ID3D11DeviceContext* c,unsigned e,unsigned i,bool white){
        D3D11_TEXTURE2D_DESC t={};colors[e][i]->GetDesc(&t);t.Usage=D3D11_USAGE_STAGING;
        t.BindFlags=0;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> staging;HR(d->CreateTexture2D(&t,nullptr,staging.GetAddressOf()));
        c->CopyResource(staging.Get(),colors[e][i].Get());D3D11_MAPPED_SUBRESOURCE m={};
        HR(c->Map(staging.Get(),array?e:0,D3D11_MAP_READ,0,&m));
        if(i==4)Check(*static_cast<const unsigned short*>(m.pData)==(white?0x3c00:0));
        else Check(*static_cast<const unsigned char*>(m.pData)==(white?255:0));
        c->Unmap(staging.Get(),array?e:0);
    }
};
int main(int argc,char** argv){
    const bool hardware=argc>1&&!std::strcmp(argv[1],"--hardware");
    ComPtr<ID3D11Device> d;ComPtr<ID3D11DeviceContext> c;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,0,
        nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),nullptr,c.GetAddressOf()));
    for(bool array:{false,true}){
        Fixture f(d.Get(),array);NextGenRoutes routes;Check(routes.Configure(d.Get(),42,f.eyes));
        for(unsigned e=0;e<2;++e){
            auto& x=f.eyes[e];ID3D11RenderTargetView* body[]={x.common.body[0],x.common.body[1],x.common.body[2],x.motion};
            ID3D11RenderTargetView* glass[]={x.common.transparent,x.alpha};auto* normal=x.common.normal;
            Check(routes.Match(42,e,4,body,x.common.bodyDepth)==Stage::Body);
            Check(routes.Match(42,e,2,glass,x.common.detailDepth)==Stage::Transparent);
            Check(routes.Match(42,e,1,&normal,x.common.detailDepth)==Stage::Normal);
            Check(routes.Match(42,e,3,body,x.common.bodyDepth)==Stage::None);
            Check(routes.Match(42,e,1,glass,x.common.detailDepth)==Stage::None);
            Check(routes.Match(42,e,2,glass,x.common.bodyDepth)==Stage::None);
            Check(routes.Match(43,e,4,body,x.common.bodyDepth)==Stage::None);
            body[3]=f.eyes[1-e].motion;Check(routes.Match(42,e,4,body,x.common.bodyDepth)==Stage::None);
            Check(routes.DepthInput(42,e)==f.sampled[e].Get());
        }
        const float black[4]={},white[4]={1,1,1,1};
        for(Stage phase:{Stage::Body,Stage::Transparent,Stage::Normal}){
            for(auto& eye:f.views)for(auto& v:eye)c->ClearRenderTargetView(v.Get(),black);
            auto& x=f.eyes[0];ID3D11RenderTargetView* outputs[4]={};UINT count=0;
            if(phase==Stage::Body){count=4;for(unsigned i=0;i<3;++i)outputs[i]=x.common.body[i];outputs[3]=x.motion;}
            else if(phase==Stage::Transparent){count=2;outputs[0]=x.common.transparent;outputs[1]=x.alpha;}
            else {count=1;outputs[0]=x.common.normal;}
            EyeBindings eyes[2];Check(routes.BindMatched(42,0,count,outputs,phase==Stage::Body?x.common.bodyDepth:x.common.detailDepth,eyes));
            for(unsigned e=0;e<2;++e){Check(eyes[e].outputCount==count&&eyes[e].phase==unsigned(phase));
                for(unsigned i=0;i<count;++i)c->ClearRenderTargetView(eyes[e].outputs[i],white);
                if(phase==Stage::Body)Check(eyes[e].outputs[3]==f.eyes[e].motion);
                if(phase==Stage::Transparent)Check(eyes[e].outputs[1]==f.eyes[e].alpha);
            }
            for(unsigned e=0;e<2;++e){f.Pixel(d.Get(),c.Get(),e,4,phase==Stage::Body);f.Pixel(d.Get(),c.Get(),e,5,phase==Stage::Transparent);}
        }
        for(unsigned reason=0;reason<5;++reason){
            NextGenRouteEye bad[2]={f.eyes[0],f.eyes[1]};
            if(reason==0)bad[0].motion=nullptr;
            if(reason==1)bad[0].alpha=f.eyes[1].alpha;
            if(reason==2)bad[0].motion=bad[0].common.body[0];
            if(reason==3)bad[0].common.detailDepth=bad[0].common.bodyDepth;
            if(reason==4)bad[0].common.sampledDepth=f.eyes[1].common.sampledDepth;
            Check(!routes.Configure(d.Get(),43,bad));Check(!routes.DepthInput(42,0));
            Check(routes.Configure(d.Get(),42,f.eyes));
        }
        routes.Reset();Check(!routes.DepthInput(42,0));
    }
    std::printf("NextGen routes: %u identity, invalidation and GPU motion/alpha slice checks passed (%s); live qualification separate\n",checks,hardware?"hardware":"WARP");
}
