#include "../ThirdParty/3Dmigoto/ThirdPartyLibs/DirectXTK-lib/include/DDSTextureLoader.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeFilterCachedAsset.h"
#include <cstdlib>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){printf("FAIL cached asset check %u\n",checks);std::exit(1);}}
static void hr(HRESULT value){if(FAILED(value))printf("HRESULT %08X\n",unsigned(value));check(SUCCEEDED(value));}
int wmain(int argc,wchar_t**argv){
    if(argc!=7){printf("Usage: test hardware|warp geometry shaders recipes materials incomplete-recipes\n");return 2;}
    const bool hardware=wcscmp(argv[1],L"hardware")==0;
    check(hardware||wcscmp(argv[1],L"warp")==0);
    ComPtr<ID3D11Device>base;ComPtr<ID3D11DeviceContext>original;
    hr(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,
        0,nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),nullptr,original.GetAddressOf()));
    ComPtr<ID3D11Device1>d;ComPtr<ID3D11DeviceContext1>c;hr(base.As(&d));hr(original.As(&c));
    D3D11_BUFFER_DESC bd={};bd.ByteWidth=4096;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3D11Buffer>sentinel;hr(d->CreateBuffer(&bd,nullptr,sentinel.GetAddressOf()));
    ID3D11Buffer*b=sentinel.Get();UINT first=16,count=16;
    for(UINT i=0;i<14;++i){c->VSSetConstantBuffers1(i,1,&b,&first,&count);c->PSSetConstantBuffers1(i,1,&b,&first,&count);}
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
    c->OMSetDepthStencilState(nullptr,123);const float factor[]={.2f,.4f,.6f,.8f};
    c->OMSetBlendState(nullptr,factor,0xabcdef01);
    auto unchanged=[&](){
        for(UINT i=0;i<14;++i){
            ComPtr<ID3D11Buffer>v,p;UINT vf=0,vc=0,pf=0,pc=0;
            c->VSGetConstantBuffers1(i,1,v.GetAddressOf(),&vf,&vc);
            c->PSGetConstantBuffers1(i,1,p.GetAddressOf(),&pf,&pc);
            check(v.Get()==b&&p.Get()==b&&vf==first&&pf==first&&vc==count&&pc==count);
        }
        D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);
        check(topology==D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
        ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;
        c->VSGetShader(vs.GetAddressOf(),nullptr,nullptr);c->PSGetShader(ps.GetAddressOf(),nullptr,nullptr);
        check(!vs&&!ps);
        ComPtr<ID3D11DepthStencilState>depth;UINT ref=0;c->OMGetDepthStencilState(depth.GetAddressOf(),&ref);
        check(!depth&&ref==123);
        ComPtr<ID3D11BlendState>blend;UINT mask=0;float got[4];c->OMGetBlendState(blend.GetAddressOf(),got,&mask);
        check(!blend&&mask==0xabcdef01&&!memcmp(got,factor,sizeof(got)));
        for(UINT i=0;i<16;++i){ComPtr<ID3D11ShaderResourceView>v;c->PSGetShaderResources(i,1,v.GetAddressOf());check(!v);}
    };
    unchanged();std::unique_ptr<CachedFilter>asset;
    hr(CachedFilter::Load(d.Get(),c.Get(),argv[2],argv[3],argv[4],argv[5],asset));
    check(bool(asset));for(unsigned i=0;i<2;++i)check(asset->ForReplay(i)!=nullptr);
    check(!asset->ForReplay(2));unchanged();
    if(asset->Timer().View()){
        asset->Timer().Update(c.Get(),927);unchanged();
        ComPtr<ID3D11Resource>resource;asset->Timer().View()->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D>texture;hr(resource.As(&texture));
        D3D11_TEXTURE2D_DESC desc={};texture->GetDesc(&desc);
        check(desc.MipLevels==11&&desc.Width==1024&&desc.Height==1024);
        desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.BindFlags=0;
        ComPtr<ID3D11Texture2D>readback;hr(d->CreateTexture2D(&desc,nullptr,readback.GetAddressOf()));
        c->CopyResource(readback.Get(),texture.Get());
        std::vector<unsigned char> previous;
        for(unsigned mip=0;mip<11;++mip){const unsigned size=1024u>>mip;
            D3D11_MAPPED_SUBRESOURCE mapped={};hr(c->Map(readback.Get(),mip,D3D11_MAP_READ,0,&mapped));
            std::vector<unsigned char> pixels(size*size*4);
            for(unsigned y=0;y<size;++y)memcpy(pixels.data()+y*size*4,
                (unsigned char*)mapped.pData+y*mapped.RowPitch,size*4);
            c->Unmap(readback.Get(),mip);
            if(!mip){auto expected=pixels;FilterTime::Paint(expected.data(),927);check(expected==pixels);}
            else {bool equal=true;
                for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x)for(unsigned k=0;k<4;++k){
                    unsigned p=(y*2*size*2+x*2)*4+k;
                    const auto expected=(unsigned(previous[p])+previous[p+4]+previous[p+size*8]+previous[p+size*8+4]+2)/4;
                    equal&=pixels[(y*size+x)*4+k]==expected;
                }check(equal);
            }previous=std::move(pixels);
        }
        asset->Timer().Update(c.Get(),0);asset->Timer().Update(c.Get(),-1);unchanged();
    }
    const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned i=0;i<2;++i){
        const auto*g=asset->ForReplay(i)->NativeGeometry(c.Get());check(g!=nullptr);
        g->Submit(c.Get(),identity,[&](UINT countIndices,UINT start,INT baseVertex){
            check(countIndices==(i==0?120u:1308u)&&start==0&&baseVertex==0);
        });
        unchanged();
    }
    auto*prior=asset.get();
    check(FAILED(CachedFilter::Load(nullptr,c.Get(),argv[2],argv[3],argv[4],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    // Missing opaque recipe must leave the existing asset and context intact.
    check(FAILED(CachedFilter::Load(d.Get(),c.Get(),argv[2],argv[3],argv[6],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    ComPtr<ID3D11DeviceContext1>deferred;hr(d->CreateDeferredContext1(0,deferred.GetAddressOf()));
    check(FAILED(CachedFilter::Load(d.Get(),deferred.Get(),argv[2],argv[3],argv[4],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    // Missing live scene inputs must not make a cold-created part drawable.
    for(unsigned i=0;i<2;++i){EyeBindings eyes[2];check(!asset->ForReplay(i)->CanReplayStereo(c.Get(),eyes));}
    asset.reset();unchanged();c->ClearState();c->Flush();
    printf("PASS %u filter asset checks (%s); no game/visual acceptance\n",checks,hardware?"hardware":"WARP");
}
