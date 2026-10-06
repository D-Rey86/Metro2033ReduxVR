#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualRoutes.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT hr){if(FAILED(hr))std::fprintf(stderr,"HRESULT %08lX\n",(unsigned long)hr);Check(SUCCEEDED(hr));}
struct Fixture {
    ComPtr<ID3D11Texture2D> color[2][4],depth[2];
    ComPtr<ID3D11RenderTargetView> rtv[2][4];
    ComPtr<ID3D11DepthStencilView> writable[2],readonly[2];
    ComPtr<ID3D11ShaderResourceView> srv[2];
    RouteEye input[2];
    bool array;
    Fixture(ID3D11Device* d,bool useArray):array(useArray){
        const DXGI_FORMAT formats[]={DXGI_FORMAT_R16G16B16A16_FLOAT,DXGI_FORMAT_R8G8B8A8_SNORM,
            DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,DXGI_FORMAT_R16G16B16A16_FLOAT};
        for(unsigned e=0;e<2;++e){
            D3D11_TEXTURE2D_DESC desc={};desc.Width=8;desc.Height=8;desc.MipLevels=1;
            desc.ArraySize=array?2:1;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;
            for(unsigned i=0;i<4;++i){
                desc.Format=formats[i];desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
                if(array&&e)color[e][i]=color[0][i];else HR(d->CreateTexture2D(&desc,nullptr,color[e][i].GetAddressOf()));
                D3D11_RENDER_TARGET_VIEW_DESC view={};view.Format=desc.Format;
                view.ViewDimension=array?D3D11_RTV_DIMENSION_TEXTURE2DARRAY:D3D11_RTV_DIMENSION_TEXTURE2D;
                if(array){view.Texture2DArray.FirstArraySlice=e;view.Texture2DArray.ArraySize=1;}
                HR(d->CreateRenderTargetView(color[e][i].Get(),&view,rtv[e][i].GetAddressOf()));
                if(i<3)input[e].body[i]=rtv[e][i].Get();
            }
            desc.Format=DXGI_FORMAT_R24G8_TYPELESS;desc.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
            if(array&&e)depth[e]=depth[0];else HR(d->CreateTexture2D(&desc,nullptr,depth[e].GetAddressOf()));
            D3D11_DEPTH_STENCIL_VIEW_DESC dv={};dv.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
            dv.ViewDimension=array?D3D11_DSV_DIMENSION_TEXTURE2DARRAY:D3D11_DSV_DIMENSION_TEXTURE2D;
            if(array){dv.Texture2DArray.FirstArraySlice=e;dv.Texture2DArray.ArraySize=1;}
            HR(d->CreateDepthStencilView(depth[e].Get(),&dv,writable[e].GetAddressOf()));
            dv.Flags=D3D11_DSV_READ_ONLY_DEPTH;HR(d->CreateDepthStencilView(depth[e].Get(),&dv,readonly[e].GetAddressOf()));
            D3D11_SHADER_RESOURCE_VIEW_DESC sv={};sv.Format=DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
            sv.ViewDimension=array?D3D11_SRV_DIMENSION_TEXTURE2DARRAY:D3D11_SRV_DIMENSION_TEXTURE2D;
            if(array){sv.Texture2DArray.FirstArraySlice=e;sv.Texture2DArray.ArraySize=1;sv.Texture2DArray.MipLevels=1;}
            else sv.Texture2D.MipLevels=1;
            HR(d->CreateShaderResourceView(depth[e].Get(),&sv,srv[e].GetAddressOf()));
            input[e].transparent=rtv[e][3].Get();input[e].normal=rtv[e][1].Get();
            input[e].bodyDepth=writable[e].Get();input[e].detailDepth=readonly[e].Get();input[e].sampledDepth=srv[e].Get();
        }
    }
    void Pixel(ID3D11Device* d,ID3D11DeviceContext* c,unsigned eye,unsigned target,bool white){
        D3D11_TEXTURE2D_DESC desc={};color[eye][target]->GetDesc(&desc);
        desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> stage;HR(d->CreateTexture2D(&desc,nullptr,stage.GetAddressOf()));
        c->CopyResource(stage.Get(),color[eye][target].Get());D3D11_MAPPED_SUBRESOURCE mapped={};
        const UINT subresource=array?eye:0;HR(c->Map(stage.Get(),subresource,D3D11_MAP_READ,0,&mapped));
        if(target==0||target==3)Check(*static_cast<const unsigned short*>(mapped.pData)==(white?0x3c00:0));
        else Check(*static_cast<const unsigned char*>(mapped.pData)==(white?(target==1?127:255):0));
        c->Unmap(stage.Get(),subresource);
    }
};
int main(int argc,char**argv){
    const bool hardware=argc>1&&!std::strcmp(argv[1],"--hardware");
    ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;D3D_FEATURE_LEVEL level;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,0,
        nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),&level,c.GetAddressOf()));
    for(bool array:{false,true}){
        Fixture f(d.Get(),array);Routes routes;
        Check(routes.Configure(d.Get(),100,f.input));
        for(unsigned eye=0;eye<2;++eye){
            Check(routes.Match(100,eye,3,f.input[eye].body,f.input[eye].bodyDepth)==Stage::Body);
            auto* color=f.input[eye].transparent;auto* normal=f.input[eye].normal;
            Check(routes.Match(100,eye,1,&color,f.input[eye].detailDepth)==Stage::Transparent);
            Check(routes.Match(100,eye,1,&normal,f.input[eye].detailDepth)==Stage::Normal);
            Check(routes.Match(101,eye,3,f.input[eye].body,f.input[eye].bodyDepth)==Stage::None);
            Check(routes.Match(100,eye,1,&normal,f.input[eye].bodyDepth)==Stage::None);
            // Captured holstered pre-transparent fullscreen pass shares the
            // color RTV but binds no DSV. It must not match the native glow.
            Check(routes.Match(100,eye,1,&color,nullptr)==Stage::None);
            Check(routes.DepthInput(100,eye)==f.srv[eye].Get());Check(!routes.DepthInput(101,eye));
        }
        // Real GPU clears check that normal-only routing cannot damage color,
        // and that both eye slices receive only their selected phase outputs.
        const float black[]={0,0,0,0},white[]={1,1,1,1};
        for(Stage phase:{Stage::Body,Stage::Transparent,Stage::Normal}){
            for(unsigned e=0;e<2;++e)for(unsigned i=0;i<4;++i)c->ClearRenderTargetView(f.rtv[e][i].Get(),black);
            EyeBindings eyes[2];ID3D11RenderTargetView* current[3]={};UINT count=phase==Stage::Body?3:1;
            if(phase==Stage::Body)for(unsigned i=0;i<3;++i)current[i]=f.input[0].body[i];
            else current[0]=phase==Stage::Normal?f.input[0].normal:f.input[0].transparent;
            auto* depth=phase==Stage::Body?f.input[0].bodyDepth:f.input[0].detailDepth;
            Check(routes.BindMatched(100,0,count,current,depth,eyes));
            for(auto& eye:eyes){Check(eye.phase==static_cast<unsigned>(phase));
                for(UINT i=0;i<eye.outputCount;++i)c->ClearRenderTargetView(eye.outputs[i],white);}
            for(unsigned e=0;e<2;++e)for(unsigned i=0;i<4;++i)
                f.Pixel(d.Get(),c.Get(),e,i,phase==Stage::Body?i<3:phase==Stage::Normal?i==1:i==3);
        }
        // Negative acquisition must invalidate old routes instead of retaining
        // a stale resource configuration after resolution/device changes.
        RouteEye bad[2]={f.input[0],f.input[1]};bad[0].normal=bad[0].transparent;
        Check(!routes.Configure(d.Get(),101,bad));
        Check(routes.Match(100,0,3,f.input[0].body,f.input[0].bodyDepth)==Stage::None);
        bad[0]=f.input[0];bad[1]=f.input[0];Check(!routes.Configure(d.Get(),101,bad));
        bad[1]=f.input[1];bad[0].detailDepth=bad[0].bodyDepth;Check(!routes.Configure(d.Get(),101,bad));
        bad[0]=f.input[0];bad[0].sampledDepth=f.input[1].sampledDepth;Check(!routes.Configure(d.Get(),101,bad));
        bad[0]=f.input[0];bad[0].transparent=f.input[1].body[0];Check(!routes.Configure(d.Get(),101,bad));
        bad[0]=f.input[0];bad[1].transparent=f.input[0].body[0];Check(!routes.Configure(d.Get(),101,bad));
        Check(!routes.Configure(d.Get(),0,f.input));Check(routes.Configure(d.Get(),102,f.input));
        EyeBindings untouched[2];untouched[0].phase=999;
        Check(!routes.BindMatched(101,0,3,f.input[0].body,f.input[0].bodyDepth,untouched));Check(untouched[0].phase==999);
        routes.Reset();Check(!routes.DepthInput(102,0));
    }
    std::printf("PASS: %u native route/slice/GPU-target checks (%s); not live Metro validation\n",checks,hardware?"hardware":"WARP");
}
