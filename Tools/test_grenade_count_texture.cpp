// Hardware/WARP contract test and optional private exact-albedo preview export.
#define NOMINMAX
#include <d3d11_1.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "../ThirdParty/3Dmigoto/DirectX11/GrenadeCountTexture.h"
using Microsoft::WRL::ComPtr;
static void check(bool ok){if(!ok){puts("FAILED grenade albedo contract");exit(1);}}
int wmain(int argc,wchar_t** argv){
    check(argc==3);
    for(auto driver:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
        ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;D3D_FEATURE_LEVEL level;
        check(SUCCEEDED(D3D11CreateDevice(nullptr,driver,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&d,&level,&c)));
        ComPtr<ID3D11Device1>d1;ComPtr<ID3D11DeviceContext1>c1;check(SUCCEEDED(d.As(&d1))&&SUCCEEDED(c.As(&c1)));
        for(auto name:{L"grenade",L"sticky",L"incendiary"}){
            wchar_t root[MAX_PATH],path[MAX_PATH];swprintf_s(root,L"%s\\%s",argv[1],name);
            NativeVisualReplay::GrenadeCountTexture counter;check(SUCCEEDED(counter.Load(d1.Get(),root)));
            ComPtr<ID3D11Resource> resource;counter.View()->GetResource(&resource);
            ComPtr<ID3D11Texture2D> texture,readback;check(SUCCEEDED(resource.As(&texture)));
            D3D11_TEXTURE2D_DESC desc;texture->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            check(SUCCEEDED(d->CreateTexture2D(&desc,nullptr,&readback)));
            std::vector<unsigned char> base(desc.Width*desc.Height*4),actual(base.size());
            swprintf_s(path,L"%s\\count-albedo.rgba",root);FILE* f=nullptr;check(!_wfopen_s(&f,path,L"rb")&&f);
            check(fread(base.data(),1,base.size(),f)==base.size());fclose(f);
            for(unsigned trial=0;trial<4;++trial){const bool visible=trial!=3;const unsigned count=trial==1?4294967295u:trial==2?0u:2u;
                c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
                counter.Update(c1.Get(),count,visible);counter.Update(c1.Get(),count,visible);
                D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);check(topology==D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
                c->CopyResource(readback.Get(),texture.Get());D3D11_MAPPED_SUBRESOURCE mapped;
                check(SUCCEEDED(c->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped)));
                for(unsigned y=0;y<desc.Height;++y)memcpy(actual.data()+y*desc.Width*4,(unsigned char*)mapped.pData+y*mapped.RowPitch,desc.Width*4);
                c->Unmap(readback.Get(),0);unsigned changed=0;
                for(unsigned i=0;i<base.size();i+=4){check(actual[i+3]==base[i+3]);if(memcmp(&base[i],&actual[i],3))++changed;}
                check(visible?changed>300:actual==base);
                if(driver==D3D_DRIVER_TYPE_HARDWARE&&trial==0){swprintf_s(path,L"%s\\%s-count.rgba",argv[2],name);
                    check(!_wfopen_s(&f,path,L"wb")&&f);check(fwrite(actual.data(),1,actual.size(),f)==actual.size());fclose(f);}
                // Compare every lower GPU mip with a fresh complete CPU rebuild.
                auto previous=actual;unsigned size=desc.Width;
                for(unsigned mip=1;mip<desc.MipLevels;++mip){unsigned next=size/2;std::vector<unsigned char> expected(next*next*4);
                    for(unsigned y=0;y<next;++y)for(unsigned x=0;x<next;++x)for(unsigned channel=0;channel<4;++channel){
                        const unsigned p=(y*2*size+x*2)*4+channel;
                        expected[(y*next+x)*4+channel]=(unsigned(previous[p])+previous[p+4]+previous[p+size*4]+previous[p+size*4+4]+2)/4;
                    }
                    check(SUCCEEDED(c->Map(readback.Get(),mip,D3D11_MAP_READ,0,&mapped)));
                    for(unsigned y=0;y<next;++y)check(!memcmp(expected.data()+y*next*4,(unsigned char*)mapped.pData+y*mapped.RowPitch,next*4));
                    c->Unmap(readback.Get(),mip);previous=std::move(expected);size=next;
                }
            }
            printf("PASS %s %ls count/zero/full-range/hide/alpha/all-mips/context\n",driver==D3D_DRIVER_TYPE_HARDWARE?"hardware":"WARP",name);
        }
    }
}
