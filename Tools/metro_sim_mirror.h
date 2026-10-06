#pragma once
#include <vector>
// Explicit one-shot diagnostic readback. No game hook, focus change, new scene,
// or continuous capture. Mirrors the compositor's submitted image, not acceptance
// of physical headset optics/latency. Uses the runtime-selected GPU, not vendor APIs.
static int CaptureMirror(vr::IVRSystem* system, vr::EVREye eye, const char* output){
    using Microsoft::WRL::ComPtr;
    int32_t adapterIndex=-1;system->GetDXGIOutputInfo(&adapterIndex);
    ComPtr<IDXGIFactory1> factory;ComPtr<IDXGIAdapter> adapter;
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;
    if(adapterIndex<0||FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))||
        FAILED(factory->EnumAdapters(static_cast<UINT>(adapterIndex),&adapter))||
        FAILED(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,0,nullptr,0,
            D3D11_SDK_VERSION,&device,nullptr,&context)))return 1;
    ID3D11ShaderResourceView* view=nullptr;
    auto* compositor=vr::VRCompositor();
    const auto result=compositor->GetMirrorTextureD3D11(eye,device.Get(),reinterpret_cast<void**>(&view));
    if(result||!view){printf("Mirror acquisition error=%d\n",result);return 1;}
    struct Release{vr::IVRCompositor* c;ID3D11ShaderResourceView* v;~Release(){c->ReleaseMirrorTextureD3D11(v);}} release{compositor,view};
    // First acquisition may allocate an eye's mirror before it is populated.
    // Require a newly completed scene frame after acquisition, with a bounded
    // wait. This is diagnostic-only, never a render-loop wait in the game.
    vr::Compositor_FrameTiming timing{};timing.m_nSize=sizeof(timing);
    if(!compositor->GetFrameTiming(&timing))return 1;
    const auto initialFrame=timing.m_nFrameIndex;
    const auto deadline=GetTickCount64()+2000;
    bool advanced=false;
    while(GetTickCount64()<deadline){
        Sleep(5);timing.m_nSize=sizeof(timing);
        if(compositor->GetFrameTiming(&timing)&&timing.m_nFrameIndex!=initialFrame){advanced=true;break;}
    }
    if(!advanced){puts("No fresh compositor frame; capture refused");return 1;}
    printf("mirror frame %u -> %u\n",initialFrame,timing.m_nFrameIndex);
    ComPtr<ID3D11Resource> resource;view->GetResource(&resource);
    ComPtr<ID3D11Texture2D> texture;if(FAILED(resource.As(&texture)))return 1;
    D3D11_TEXTURE2D_DESC desc{};texture->GetDesc(&desc);
    const bool rgba=desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM||desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB||desc.Format==DXGI_FORMAT_R8G8B8A8_TYPELESS;
    const bool bgra=desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM||desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB||desc.Format==DXGI_FORMAT_B8G8R8A8_TYPELESS;
    printf("mirror eye=%d width=%u height=%u format=%u\n",eye,desc.Width,desc.Height,desc.Format);
    if((!rgba&&!bgra)||!desc.Width||!desc.Height||desc.Width>8192||desc.Height>8192||desc.SampleDesc.Count!=1||desc.ArraySize!=1||desc.MipLevels!=1)return 1;
    desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.MiscFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;if(FAILED(device->CreateTexture2D(&desc,nullptr,&staging)))return 1;
    context->CopyResource(staging.Get(),texture.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if(FAILED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped)))return 1;
    std::vector<unsigned char> pixels(static_cast<size_t>(desc.Width)*desc.Height*4);
    for(UINT y=0;y<desc.Height;++y){
        const auto* src=static_cast<const unsigned char*>(mapped.pData)+static_cast<size_t>(y)*mapped.RowPitch;
        auto* dst=pixels.data()+static_cast<size_t>(y)*desc.Width*4;
        for(UINT x=0;x<desc.Width;++x){dst[4*x]=src[4*x+(rgba?2:0)];dst[4*x+1]=src[4*x+1];dst[4*x+2]=src[4*x+(rgba?0:2)];dst[4*x+3]=255;}
    }
    context->Unmap(staging.Get(),0);
    BITMAPFILEHEADER header{};BITMAPINFOHEADER info{};
    header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(info);header.bfSize=header.bfOffBits+static_cast<DWORD>(pixels.size());
    info.biSize=sizeof(info);info.biWidth=static_cast<LONG>(desc.Width);info.biHeight=-static_cast<LONG>(desc.Height);info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
    HANDLE file=CreateFileA(output,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE){puts("Refused output path (must be new)");return 1;}
    DWORD written=0;
    const bool ok=WriteFile(file,&header,sizeof(header),&written,nullptr)&&written==sizeof(header)&&
        WriteFile(file,&info,sizeof(info),&written,nullptr)&&written==sizeof(info)&&
        WriteFile(file,pixels.data(),static_cast<DWORD>(pixels.size()),&written,nullptr)&&written==pixels.size();
    CloseHandle(file);return ok?0:1;
}
