#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualPass.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualAssembly.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualBindingObservation.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualLightingObservation.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentDepthRange.h"
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <fstream>
#include <iterator>
#include <vector>
using namespace NativeVisualReplay;
static unsigned checks;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT h){if(FAILED(h))std::fprintf(stderr,"HRESULT %08lX\n",(unsigned long)h);Check(SUCCEEDED(h));}
static ComPtr<ID3DBlob> Shader(const char* text,const char* profile){
    ComPtr<ID3DBlob> code,errors;
    HRESULT hr=D3DCompile(text,std::strlen(text),nullptr,nullptr,nullptr,"main",profile,
        D3DCOMPILE_ENABLE_STRICTNESS,0,code.GetAddressOf(),errors.GetAddressOf());
    if(FAILED(hr)&&errors)std::fprintf(stderr,"%s",(char*)errors->GetBufferPointer());
    HR(hr);return code;
}
static ComPtr<ID3D11Buffer> Buffer(ID3D11Device1* d,UINT bind,const void* bytes,UINT size){
    D3D11_BUFFER_DESC desc={};desc.ByteWidth=size;desc.BindFlags=bind;desc.Usage=D3D11_USAGE_DEFAULT;
    D3D11_SUBRESOURCE_DATA data={};data.pSysMem=bytes;ComPtr<ID3D11Buffer>b;
    HR(d->CreateBuffer(&desc,&data,b.GetAddressOf()));return b;
}
static ComPtr<ID3D11Texture2D> Texture(ID3D11Device1*d,UINT bind,const float* pixel=nullptr){
    D3D11_TEXTURE2D_DESC desc={};desc.Width=pixel?1:8;desc.Height=pixel?1:8;
    desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;
    desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=bind;
    D3D11_SUBRESOURCE_DATA data={};data.pSysMem=pixel;data.SysMemPitch=16;
    ComPtr<ID3D11Texture2D>t;HR(d->CreateTexture2D(&desc,pixel?&data:nullptr,t.GetAddressOf()));return t;
}
static void Pixel(ID3D11Device1*d,ID3D11DeviceContext1*c,ID3D11Texture2D*t,const float expected[4],unsigned mask=15,float tolerance=.00001f){
    D3D11_TEXTURE2D_DESC desc={};t->GetDesc(&desc);desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;
    desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ComPtr<ID3D11Texture2D>staging;
    HR(d->CreateTexture2D(&desc,nullptr,staging.GetAddressOf()));c->CopyResource(staging.Get(),t);
    D3D11_MAPPED_SUBRESOURCE m={};HR(c->Map(staging.Get(),0,D3D11_MAP_READ,0,&m));
    const float* p=(const float*)((const char*)m.pData+4*m.RowPitch)+4*4;
    for(unsigned i=0;i<4;++i)if(mask&(1u<<i)){
        if(std::fabs(p[i]-expected[i])>=tolerance)
            std::fprintf(stderr,"Pixel channel %u: actual %.9g expected %.9g\n",i,p[i],expected[i]);
        Check(std::fabs(p[i]-expected[i])<tolerance);
    }
    c->Unmap(staging.Get(),0);
}
int main(int argc,char**argv){
    {
    EquipmentDepth::Range range;float lo=0,hi=0;
    Check(!range.Get(1,1,lo,hi));range.Observe(1,1,0,.04f);
    Check(range.Get(1,1,lo,hi)&&lo==0&&hi==.04f);
    Check(!range.Get(2,1,lo,hi));Check(!range.Get(1,2,lo,hi));
    range.Observe(1,1,0,.04f);Check(range.Get(1,1,lo,hi));
    range.Observe(1,1,0,.03f);Check(!range.Get(1,1,lo,hi));
    range.Observe(1,1,0,.04f);Check(!range.Get(1,1,lo,hi));
    range.Observe(2,1,0,1);Check(!range.Get(2,1,lo,hi));
    range.Observe(3,1,.01f,.05f);Check(range.Get(3,1,lo,hi));
    }
    const float native[16]={1,0,0,2,0,1,0,3,0,0,1,4,.00097656f,.00097656f,.00097656f,.437476f};
    const float parent[12]={1,0,0,10,0,1,0,20,0,0,1,30};float reparented[16];
    ReparentInstance(parent,native,reparented);
    for(unsigned i=0;i<16;++i) {
        float expected=native[i];
        if(i==3)expected+=10;if(i==7)expected+=20;if(i==11)expected+=30;
        Check(reparented[i]==expected);
    }
    bool hardware=false;const char* nativeDepthShader=nullptr;const char* foregroundShader=nullptr;
    for(int arg=1;arg<argc;++arg) {
        if(!std::strcmp(argv[arg],"--hardware"))hardware=true;
        else if(!std::strcmp(argv[arg],"--native-depth-shader") && arg+1<argc)nativeDepthShader=argv[++arg];
        else if(!std::strcmp(argv[arg],"--foreground-shader") && arg+1<argc)foregroundShader=argv[++arg];
        else {std::fprintf(stderr,"Unknown/incomplete argument: %s\n",argv[arg]);return 2;}
    }
    ComPtr<ID3D11Device>base;ComPtr<ID3D11DeviceContext>bc;D3D_FEATURE_LEVEL level;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,
        nullptr,0,nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),&level,bc.GetAddressOf()));
    ComPtr<ID3D11Device1>d;ComPtr<ID3D11DeviceContext1>c;HR(base.As(&d));HR(bc.As(&c));
    auto vsCode=Shader("cbuffer Pose:register(b8){float4 shift;} float4 main(float2 p:POSITION,float4 row:INSTANCE):SV_Position{return float4(p.x+row.w+shift.x,p.y,0.5,1);}","vs_5_0");
    const char* pixel="Texture2D tex:register(t0);SamplerState smp:register(s0);cbuffer C:register(b0){float4 color;} struct O{float4 a:SV_Target0;float4 b:SV_Target1;float4 c:SV_Target2;};O main(){O o;o.a=tex.Sample(smp,float2(.5,.5))*color;o.b=o.a;o.c=o.a;return o;}";
    auto psCode=Shader(pixel,"ps_5_0");
    ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;
    HR(d->CreateVertexShader(vsCode->GetBufferPointer(),vsCode->GetBufferSize(),nullptr,vs.GetAddressOf()));
    HR(d->CreatePixelShader(psCode->GetBufferPointer(),psCode->GetBufferSize(),nullptr,ps.GetAddressOf()));
    D3D11_INPUT_ELEMENT_DESC elements[]={
        {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"INSTANCE",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1}};
    ComPtr<ID3D11InputLayout>layout;HR(d->CreateInputLayout(elements,2,vsCode->GetBufferPointer(),vsCode->GetBufferSize(),layout.GetAddressOf()));
    const float positions[]={-1,-1,-1,3,3,-1};const unsigned indices[]={0,1,2};
    const float white[]={1,1,1,1},black[]={0,0,0,0};
    float instance[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    auto vb=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,positions,sizeof(positions));
    auto ib=Buffer(d.Get(),D3D11_BIND_INDEX_BUFFER,indices,sizeof(indices));
    auto cb=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,white,sizeof(white));
    auto ivb=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,instance,sizeof(instance));
    auto material=Texture(d.Get(),D3D11_BIND_SHADER_RESOURCE,white);
    ComPtr<ID3D11ShaderResourceView>srv;HR(d->CreateShaderResourceView(material.Get(),nullptr,srv.GetAddressOf()));
    D3D11_SAMPLER_DESC sd={};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
    ComPtr<ID3D11SamplerState>smp;HR(d->CreateSamplerState(&sd,smp.GetAddressOf()));
    D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    ComPtr<ID3D11RasterizerState>rs;HR(d->CreateRasterizerState(&rd,rs.GetAddressOf()));
    c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11Buffer* vbs[]={vb.Get(),ivb.Get()};UINT strides[]={8,64},offsets[]={0,0};
    c->IASetVertexBuffers(0,2,vbs,strides,offsets);c->IASetIndexBuffer(ib.Get(),DXGI_FORMAT_R32_UINT,0);
    c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);c->RSSetState(rs.Get());
    ID3D11Buffer*b=cb.Get();c->PSSetConstantBuffers(0,1,&b);
    ID3D11ShaderResourceView*s=srv.Get();c->PSSetShaderResources(0,1,&s);
    ID3D11SamplerState*sampler=smp.Get();c->PSSetSamplers(0,1,&sampler);
    PassSpec bodySpec;bodySpec.phase=100;bodySpec.outputCount=3;bodySpec.indexCount=3;
    const float noShift[4]={};auto nativePose=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,noShift,sizeof(noShift));
    b=nativePose.Get();c->VSSetConstantBuffers(8,1,&b);
    bodySpec.vsConstants=1u<<8;
    bodySpec.psConstants=1;bodySpec.materialTextures=1;bodySpec.samplers=1;
    bodySpec.livePSConstants=1;
    D3D11_DEPTH_STENCIL_DESC bodyDepthDesc={};bodyDepthDesc.DepthEnable=TRUE;
    bodyDepthDesc.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;bodyDepthDesc.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
    ComPtr<ID3D11DepthStencilState>bodyDepthState;HR(d->CreateDepthStencilState(&bodyDepthDesc,bodyDepthState.GetAddressOf()));
    c->OMSetDepthStencilState(bodyDepthState.Get(),0);
    Pass body;HR(body.Capture(d.Get(),c.Get(),bodySpec));
    PassSpec detailSpec=bodySpec;detailSpec.phase=200;detailSpec.outputCount=1;
    Pass detail;HR(detail.Capture(d.Get(),c.Get(),detailSpec));
    Pass assemblyPasses[6];Pass* assemblyPointers[6];
    for(unsigned i=0;i<6;++i){
        PassSpec spec=bodySpec;spec.phase=i==0?1:i==5?3:2;spec.outputCount=i==0?3:1;
        HR(assemblyPasses[i].Capture(d.Get(),c.Get(),spec));assemblyPointers[i]=&assemblyPasses[i];
    }
    Assembly assembly;Check(assembly.Configure(c.Get(),1,assemblyPointers));
    Pass* duplicate[6];for(unsigned i=0;i<6;++i)duplicate[i]=assemblyPointers[i];duplicate[4]=duplicate[1];
    Assembly invalidAssembly;Check(!invalidAssembly.Configure(c.Get(),1,duplicate));
    // Approved geometry + canonical pose must bypass unrelated bound inputs,
    // without ever binding or writing over those inputs in the caller state.
    auto assetVB=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,positions,sizeof(positions));
    auto assetIB=Buffer(d.Get(),D3D11_BIND_INDEX_BUFFER,indices,sizeof(indices));
    const float assetColor[]={.6f,.8f,.2f,1};
    auto assetCB=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,assetColor,sizeof(assetColor));
    CaptureOverrides overrides;overrides.vertices=assetVB.Get();overrides.indices=assetIB.Get();
    overrides.stride=8;overrides.indexFormat=DXGI_FORMAT_R32_UINT;overrides.psConstants[0]=assetCB.Get();
    PassSpec repairedSpec=detailSpec;repairedSpec.livePSConstants=0;
    CaptureOverrides incomplete=overrides;incomplete.indices=nullptr;
    Pass invalidGeometry;Check(FAILED(invalidGeometry.Capture(d.Get(),c.Get(),repairedSpec,&incomplete)));
    PassSpec ringOffset=repairedSpec;ringOffset.baseVertex=1;
    Pass invalidOffset;Check(FAILED(invalidOffset.Capture(d.Get(),c.Get(),ringOffset,&overrides)));
    CaptureOverrides wrongSlot=overrides;wrongSlot.psConstants[1]=assetCB.Get();
    Pass invalidSlot;Check(FAILED(invalidSlot.Capture(d.Get(),c.Get(),repairedSpec,&wrongSlot)));
    // Overwrite every original input after acquisition. Snapshots must still draw.
    float offscreen[6]={10,10,10,10,10,10};unsigned empty[3]={0,0,0};
    c->UpdateSubresource(vb.Get(),0,nullptr,offscreen,0,0);c->UpdateSubresource(ib.Get(),0,nullptr,empty,0,0);
    c->UpdateSubresource(cb.Get(),0,nullptr,black,0,0);c->UpdateSubresource(material.Get(),0,nullptr,black,16,0);
    c->UpdateSubresource(material.Get(),0,nullptr,white,16,0);
    auto twoMaterialCode=Shader("Texture2D a:register(t0);Texture2D b:register(t1);SamplerState smp:register(s0);cbuffer C:register(b0){float4 color;}float4 main():SV_Target{return a.Sample(smp,float2(.5,.5))*b.Sample(smp,float2(.5,.5))*color;}","ps_5_0");
    ComPtr<ID3D11PixelShader>twoMaterialPS;
    HR(d->CreatePixelShader(twoMaterialCode->GetBufferPointer(),twoMaterialCode->GetBufferSize(),nullptr,twoMaterialPS.GetAddressOf()));
    repairedSpec.materialTextures=3;
    c->PSSetShader(twoMaterialPS.Get(),nullptr,0);c->PSSetShaderResources(1,1,&s);
    Pass repaired;HR(repaired.Capture(d.Get(),c.Get(),repairedSpec,&overrides));
    c->PSSetShader(ps.Get(),nullptr,0);
    ComPtr<ID3D11Buffer>sameVB,sameIB;UINT sameStride=0,sameOffset=0,ibOffset=0;DXGI_FORMAT sameFormat;
    c->IAGetVertexBuffers(0,1,sameVB.GetAddressOf(),&sameStride,&sameOffset);
    c->IAGetIndexBuffer(sameIB.GetAddressOf(),&sameFormat,&ibOffset);
    Check(sameVB.Get()==vb.Get()&&sameIB.Get()==ib.Get()&&sameStride==8&&sameOffset==0);
    c->UpdateSubresource(assetVB.Get(),0,nullptr,offscreen,0,0);
    c->UpdateSubresource(assetIB.Get(),0,nullptr,empty,0,0);
    c->UpdateSubresource(assetCB.Get(),0,nullptr,black,0,0);
    c->UpdateSubresource(material.Get(),0,nullptr,black,16,0);
    auto originalTarget=Texture(d.Get(),D3D11_BIND_RENDER_TARGET);
    ComPtr<ID3D11RenderTargetView>originalView;HR(d->CreateRenderTargetView(originalTarget.Get(),nullptr,originalView.GetAddressOf()));
    ID3D11RenderTargetView* original=originalView.Get();c->OMSetRenderTargets(1,&original,nullptr);
    D3D11_VIEWPORT originalViewport={1,1,6,6,0,1};c->RSSetViewports(1,&originalViewport);
    ComPtr<ID3D11Texture2D>targets[2][3];ComPtr<ID3D11RenderTargetView>views[2][3];
    EyeBindings eyes[2];const float colors[2][4]={{.2f,.4f,.6f,1},{.7f,.3f,.1f,1}};
    for(unsigned eye=0;eye<2;++eye){
        eyes[eye].phase=100;eyes[eye].outputCount=3;eyes[eye].instance=instance;
        eyes[eye].viewport={0,0,8,8,0,1};eyes[eye].scissor={0,0,8,8};
        eyes[eye].psConstants[0].bytes=colors[eye];eyes[eye].psConstants[0].size=16;
        for(unsigned t=0;t<3;++t){targets[eye][t]=Texture(d.Get(),D3D11_BIND_RENDER_TARGET);
            HR(d->CreateRenderTargetView(targets[eye][t].Get(),nullptr,views[eye][t].GetAddressOf()));
            eyes[eye].outputs[t]=views[eye][t].Get();c->ClearRenderTargetView(views[eye][t].Get(),black);}
    }
    Check(body.ReplayStereo(c.Get(),eyes));
    for(unsigned eye=0;eye<2;++eye)for(unsigned t=0;t<3;++t)Pixel(d.Get(),c.Get(),targets[eye][t].Get(),colors[eye]);
    const EyeBindings savedSecondEye=eyes[1];
    eyes[1]={};
    for(auto& eye:views)for(auto& view:eye)c->ClearRenderTargetView(view.Get(),black);
    Check(!body.ReplayStereo(c.Get(),eyes));
    for(auto& target:targets[0])Pixel(d.Get(),c.Get(),target.Get(),black);
    Check(!body.ReplayEyes(c.Get(),eyes,0));
    Check(!body.ReplayEyes(c.Get(),eyes,3));
    Check(body.ReplayEyes(c.Get(),eyes,1));
    for(auto& target:targets[0])Pixel(d.Get(),c.Get(),target.Get(),colors[0]);
    for(auto& target:targets[1])Pixel(d.Get(),c.Get(),target.Get(),black);
    eyes[1]=savedSecondEye;
    ComPtr<ID3D11RenderTargetView>restored;c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);Check(restored.Get()==original);
    D3D11_VIEWPORT restoredViewport={};UINT count=1;c->RSGetViewports(&count,&restoredViewport);
    Check(std::memcmp(&restoredViewport,&originalViewport,sizeof(originalViewport))==0);
    ComPtr<ID3D11Buffer>restoredCB;c->PSGetConstantBuffers(0,1,restoredCB.GetAddressOf());Check(restoredCB.Get()==cb.Get());
    Check(!detail.ReplayStereo(c.Get(),eyes)); // wrong stage, despite valid resources
    // Native-material geometry route does not depend on replay-only live input
    // validation. Preserve native bindings and resource bytes after each eye.
    const Geometry* geometry=body.NativeGeometry(c.Get());Check(geometry!=nullptr);
    Check(body.NativeGeometry(nullptr)==nullptr);
    Pass emptyPass;Check(emptyPass.NativeGeometry(c.Get())==nullptr);
    c->UpdateSubresource(material.Get(),0,nullptr,white,16,0);
    for(unsigned eye=0;eye<2;++eye){
        c->OMSetRenderTargets(3,eyes[eye].outputs,nullptr);
        c->RSSetViewports(1,&eyes[eye].viewport);
        c->UpdateSubresource(cb.Get(),0,nullptr,colors[eye],0,0);
        geometry->Submit(c.Get(),instance,[&](UINT n,UINT start,INT base){
            Check(n==3&&start==0&&base==0);c->DrawIndexedInstanced(n,1,start,base,0);
        });
        for(unsigned t=0;t<3;++t)Pixel(d.Get(),c.Get(),targets[eye][t].Get(),colors[eye]);
        ComPtr<ID3D11Buffer> gotVB,gotIB,gotInstance,gotPose;UINT st=0,off=0;DXGI_FORMAT fmt;
        c->IAGetVertexBuffers(0,1,gotVB.GetAddressOf(),&st,&off);
        Check(gotVB.Get()==vb.Get()&&st==8&&off==0);
        c->IAGetVertexBuffers(1,1,gotInstance.GetAddressOf(),&st,&off);
        Check(gotInstance.Get()==ivb.Get()&&st==64&&off==0);
        c->IAGetIndexBuffer(gotIB.GetAddressOf(),&fmt,&off);
        Check(gotIB.Get()==ib.Get()&&fmt==DXGI_FORMAT_R32_UINT&&off==0);
        c->VSGetConstantBuffers(8,1,gotPose.GetAddressOf());Check(gotPose.Get()==nativePose.Get());
        ComPtr<ID3D11PixelShader> gotPS;c->PSGetShader(gotPS.GetAddressOf(),nullptr,nullptr);Check(gotPS.Get()==ps.Get());
    }
    c->OMSetRenderTargets(1,&original,nullptr);c->RSSetViewports(1,&originalViewport);
    c->UpdateSubresource(cb.Get(),0,nullptr,white,0,0);
    c->UpdateSubresource(material.Get(),0,nullptr,black,16,0);
    // Current native constants can be consumed read-only without a staging
    // readback, CPU snapshot or GPU copy. Freshness is explicitly per eye/frame.
    auto liveColor=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,colors[0],16);
    LiveConstant live;
    Check(!live.Set(d.Get(),vb.Get(),0,4096,77,1));
    Check(!live.Set(d.Get(),liveColor.Get(),1,4096,77,1));
    Check(!live.Set(d.Get(),liveColor.Get(),0,0,77,1));
    Check(live.Set(d.Get(),liveColor.Get(),0,4096,77,1));
    for(auto& eye:eyes){eye.frame=77;eye.generation=1;eye.psConstants[0].bytes=nullptr;eye.psConstants[0].gpu=&live;}
    Check(body.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e)for(unsigned t=0;t<3;++t)Pixel(d.Get(),c.Get(),targets[e][t].Get(),colors[0]);
    c->UpdateSubresource(liveColor.Get(),0,nullptr,colors[1],0,0);
    Check(body.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e)for(unsigned t=0;t<3;++t)Pixel(d.Get(),c.Get(),targets[e][t].Get(),colors[1]);
    // GPU first eye -> CPU second must restore the private input between eyes.
    eyes[1].psConstants[0].gpu=nullptr;eyes[1].psConstants[0].bytes=colors[0];
    Check(body.ReplayStereo(c.Get(),eyes));
    Pixel(d.Get(),c.Get(),targets[0][0].Get(),colors[1]);Pixel(d.Get(),c.Get(),targets[1][0].Get(),colors[0]);
    eyes[0].frame=78;Check(!body.ReplayStereo(c.Get(),eyes));eyes[0].frame=77;
    eyes[0].generation=2;Check(!body.ReplayStereo(c.Get(),eyes));eyes[0].generation=1;
    eyes[0].psConstants[0].bytes=colors[0];Check(!body.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e){eyes[e].psConstants[0].gpu=nullptr;eyes[e].psConstants[0].bytes=colors[e];}
    Check(body.ReplayStereo(c.Get(),eyes)); // no retained borrowed input
    restoredCB.Reset();c->PSGetConstantBuffers(0,1,restoredCB.GetAddressOf());Check(restoredCB.Get()==cb.Get());
    EyeBindings assemblyEyes[6][2];
    for(unsigned i=0;i<6;++i)for(unsigned e=0;e<2;++e){
        assemblyEyes[i][e]=eyes[e];assemblyEyes[i][e].phase=i==0?1:i==5?3:2;
        assemblyEyes[i][e].outputCount=i==0?3:1;
    }
    for(unsigned e=0;e<2;++e)c->ClearRenderTargetView(views[e][0].Get(),black);
    assemblyEyes[4][1].psConstants[0].bytes=nullptr; // LAST transparent pass invalid
    auto batch=assembly.Replay(2,77,1,assemblyEyes);Check(!batch.complete&&batch.draws==0);
    for(unsigned e=0;e<2;++e)Pixel(d.Get(),c.Get(),targets[e][0].Get(),black);
    assemblyEyes[4][1].psConstants[0].bytes=colors[1];
    D3D11_QUERY_DESC queryDesc={D3D11_QUERY_PIPELINE_STATISTICS,0};ComPtr<ID3D11Query>query;
    HR(d->CreateQuery(&queryDesc,query.GetAddressOf()));c->Begin(query.Get());
    Check(assembly.Preflight(2,77,1,assemblyEyes)); // verified to add zero vertices below
    batch=assembly.Replay(2,77,1,assemblyEyes);c->End(query.Get());Check(batch.complete&&batch.draws==8);
    D3D11_QUERY_DATA_PIPELINE_STATISTICS stats={};HRESULT queryResult=S_FALSE;
    for(unsigned n=0;n<2000&&queryResult==S_FALSE;++n){
        queryResult=c->GetData(query.Get(),&stats,sizeof(stats),0);if(queryResult==S_FALSE)Sleep(1);
    }
    HR(queryResult);Check(stats.IAVertices==24);
    for(unsigned e=0;e<2;++e)Pixel(d.Get(),c.Get(),targets[e][0].Get(),colors[e]);
    Check(!assembly.Replay(2,78,1,assemblyEyes).complete);Check(!assembly.Replay(2,77,2,assemblyEyes).complete);
    Check(assembly.Replay(1,77,1,assemblyEyes).draws==2);Check(assembly.Replay(3,77,1,assemblyEyes).draws==2);
    assembly.Reset();Check(!assembly.Replay(2,77,1,assemblyEyes).complete);
    const float shifted[4]={4,0,0,0};
    Check(!body.UploadSharedVSConstant(c.Get(),14,shifted,sizeof(shifted)));
    Check(!body.UploadSharedVSConstant(c.Get(),8,shifted,12));
    Check(!body.UploadSharedVSConstant(c.Get(),8,nullptr,sizeof(shifted)));
    Check(!body.UploadSharedVSConstant(nullptr,8,shifted,sizeof(shifted)));
    Check(!body.UploadSharedVSConstant(c.Get(),7,shifted,sizeof(shifted)));
    Check(body.UploadSharedVSConstant(c.Get(),8,shifted,sizeof(shifted)));
    for(unsigned e=0;e<2;++e)for(unsigned t=0;t<3;++t)c->ClearRenderTargetView(views[e][t].Get(),black);
    Check(body.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e)for(unsigned t=0;t<3;++t)Pixel(d.Get(),c.Get(),targets[e][t].Get(),black);
    // An independent clone captured from the SAME native buffer remains unchanged.
    for(auto& eye:eyes){eye.phase=200;eye.outputCount=1;}
    Check(detail.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e)Pixel(d.Get(),c.Get(),targets[e][0].Get(),colors[e]);
    for(auto& eye:eyes){eye.phase=100;eye.outputCount=3;}
    Check(body.UploadSharedVSConstant(c.Get(),8,noShift,sizeof(noShift)));
    eyes[1].psConstants[0].size=12;Check(!body.ReplayStereo(c.Get(),eyes)); // both eyes validated atomically
    eyes[1].psConstants[0].size=16;
    eyes[1].psConstants[0].bytes=nullptr;Check(!body.ReplayStereo(c.Get(),eyes));
    eyes[1].psConstants[0].bytes=colors[1];
    for(auto& eye:eyes){eye.phase=200;eye.outputCount=1;}
    Check(detail.ReplayStereo(c.Get(),eyes));
    for(unsigned eye=0;eye<2;++eye)Pixel(d.Get(),c.Get(),targets[eye][0].Get(),colors[eye]);
    for(auto& eye:eyes){eye.psConstants[0].bytes=nullptr;eye.psConstants[0].size=0;}
    Check(repaired.ReplayStereo(c.Get(),eyes));
    for(unsigned eye=0;eye<2;++eye)Pixel(d.Get(),c.Get(),targets[eye][0].Get(),assetColor);
    // Streamed replacement: a larger texture must replace only its material
    // slot, with geometry/pose and both-eye output remaining intact.
    {
        MaterialInput inputs[16];inputs[0].view=inputs[1].view=srv.Get();
        Check(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)==S_FALSE);
        auto streamed=Texture(d.Get(),D3D11_BIND_SHADER_RESOURCE);
        const float tint[]={.5f,.25f,.75f,1};float texels[8*8*4];
        for(unsigned i=0;i<8*8*4;++i)texels[i]=tint[i%4];
        c->UpdateSubresource(streamed.Get(),0,nullptr,texels,8*16,0);
        ComPtr<ID3D11ShaderResourceView>streamSRV;
        HR(d->CreateShaderResourceView(streamed.Get(),nullptr,streamSRV.GetAddressOf()));
        inputs[0].view=streamSRV.Get();
        Check(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)==S_OK);
        auto verify=[&](const float* materialColor){
            float expected[4];for(unsigned i=0;i<4;++i)expected[i]=assetColor[i]*materialColor[i];
            Check(repaired.ReplayStereo(c.Get(),eyes));
            for(unsigned eye=0;eye<2;++eye)Pixel(d.Get(),c.Get(),targets[eye][0].Get(),expected);
        };
        verify(tint);
        // A valid first replacement followed by an invalid second must not
        // publish a partial texture set. RT/depth/UAV inputs are not assets.
        auto badTexture=Texture(d.Get(),D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE);
        ComPtr<ID3D11ShaderResourceView>badSRV;
        HR(d->CreateShaderResourceView(badTexture.Get(),nullptr,badSRV.GetAddressOf()));
        inputs[0].view=srv.Get();inputs[1].view=badSRV.Get();
        Check(FAILED(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)));verify(tint);
        inputs[0].view=streamSRV.Get();inputs[1].view=srv.Get();
        inputs[5].view=srv.Get();Check(FAILED(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)));inputs[5].view=nullptr;
        inputs[1].view=nullptr;Check(FAILED(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)));inputs[1].view=srv.Get();
        // In-place writes require a caller revision; pointer equality does not
        // falsely claim that a changed source has been copied automatically.
        float zeros[8*8*4]={};c->UpdateSubresource(streamed.Get(),0,nullptr,zeros,8*16,0);
        Check(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)==S_FALSE);verify(tint);
        inputs[0].revision=1;Check(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)==S_OK);verify(black);
        inputs[0].revision=0;Check(FAILED(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)));verify(black);
        c->UpdateSubresource(streamed.Get(),0,nullptr,texels,8*16,0);inputs[0].revision=2;
        const float secondTint[]={.4f,.6f,.8f,1};
        auto second=Texture(d.Get(),D3D11_BIND_SHADER_RESOURCE,secondTint);
        ComPtr<ID3D11ShaderResourceView>secondSRV;HR(d->CreateShaderResourceView(second.Get(),nullptr,secondSRV.GetAddressOf()));
        inputs[1].view=secondSRV.Get();Check(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)==S_OK);
        float combined[4];for(unsigned i=0;i<4;++i)combined[i]=tint[i]*secondTint[i];verify(combined);
        // No new source capture on an unchanged pair; private snapshots survive
        // overwriting both original resources after the completed publication.
        c->UpdateSubresource(streamed.Get(),0,nullptr,zeros,8*16,0);
        c->UpdateSubresource(second.Get(),0,nullptr,black,16,0);
        Check(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)==S_FALSE);verify(combined);
        ComPtr<ID3D11Device>otherBase;ComPtr<ID3D11DeviceContext>otherContext;
        HR(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
            otherBase.GetAddressOf(),nullptr,otherContext.GetAddressOf()));
        ComPtr<ID3D11Device1>otherDevice;ComPtr<ID3D11DeviceContext1>otherImmediate;
        HR(otherBase.As(&otherDevice));HR(otherContext.As(&otherImmediate));
        auto foreignTexture=Texture(otherDevice.Get(),D3D11_BIND_SHADER_RESOURCE,white);
        ComPtr<ID3D11ShaderResourceView>foreignSRV;
        HR(otherDevice->CreateShaderResourceView(foreignTexture.Get(),nullptr,foreignSRV.GetAddressOf()));
        inputs[0].view=foreignSRV.Get();Check(FAILED(repaired.RefreshMaterials(d.Get(),c.Get(),inputs)));verify(combined);
        inputs[0].view=streamSRV.Get();
        Check(FAILED(repaired.RefreshMaterials(d.Get(),otherImmediate.Get(),inputs)));
        Check(FAILED(repaired.RefreshMaterials(otherDevice.Get(),otherImmediate.Get(),inputs)));
        ComPtr<ID3D11DeviceContext1>deferred;HR(d->CreateDeferredContext1(0,deferred.GetAddressOf()));
        Check(FAILED(repaired.RefreshMaterials(d.Get(),deferred.Get(),inputs)));verify(combined);
        ComPtr<ID3D11ShaderResourceView>callerSRV;c->PSGetShaderResources(0,1,callerSRV.GetAddressOf());Check(callerSRV.Get()==srv.Get());
        restored.Reset();c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);Check(restored.Get()==original);
        c->IAGetVertexBuffers(0,1,sameVB.ReleaseAndGetAddressOf(),&sameStride,&sameOffset);Check(sameVB.Get()==vb.Get());
    }
    // Measure the existing single-slice stereo contract without shader edits:
    // a Texture2D declaration samples a one-slice Texture2DArray view. Distinct
    // depth values prove which physical slice was sampled in each eye.
    {
        auto depthCode=Shader("Texture2D<float> depth:register(t0);SamplerState smp:register(s0);float4 main():SV_Target{return depth.SampleLevel(smp,float2(.5,.5),0).rrrr;}","ps_5_0");
        ComPtr<ID3D11PixelShader>depthPS;
        HR(d->CreatePixelShader(depthCode->GetBufferPointer(),depthCode->GetBufferSize(),nullptr,depthPS.GetAddressOf()));
        c->PSSetShader(depthPS.Get(),nullptr,0);
        D3D11_DEPTH_STENCIL_DESC noDepth={};ComPtr<ID3D11DepthStencilState>noDepthState;
        HR(d->CreateDepthStencilState(&noDepth,noDepthState.GetAddressOf()));
        c->OMSetDepthStencilState(noDepthState.Get(),0);
        c->UpdateSubresource(assetVB.Get(),0,nullptr,positions,0,0);
        c->UpdateSubresource(assetIB.Get(),0,nullptr,indices,0,0);
        CaptureOverrides mesh=overrides;mesh.psConstants[0]=nullptr;
        PassSpec depthSpec;depthSpec.phase=300;depthSpec.outputCount=1;
        depthSpec.indexCount=3;depthSpec.liveTextures=1;depthSpec.samplers=1;
        Pass depthPass;HR(depthPass.Capture(d.Get(),c.Get(),depthSpec,&mesh));
        // Exercise the captured, unmodified 84-index charger PS as well. Its
        // alpha expression is baseAlpha * saturate(2*(1/(a*depth+b)-viewZ))
        // with fade factors set to one here. A controlled normal cancels the
        // first highlight offset, making RGB = 2*(ambient + direct light).
        // This verifies shader math/uploads, not live input provenance.
        Pass nativeDepthPass;
        if(nativeDepthShader) {
        std::ifstream shaderFile(nativeDepthShader,std::ios::binary);
        Check(bool(shaderFile));std::vector<char>nativeCode((std::istreambuf_iterator<char>(shaderFile)),std::istreambuf_iterator<char>());
        ComPtr<ID3D11PixelShader>nativePS;
        HR(d->CreatePixelShader(nativeCode.data(),nativeCode.size(),nullptr,nativePS.GetAddressOf()));
        auto fixtureCode=Shader("struct O{float4 p:SV_Position;float4 a:TEXCOORD0;float4 b:TEXCOORD1;float4 c:TEXCOORD2;};O main(float2 p:POSITION,float4 row:INSTANCE){O o;o.p=float4(p.x+row.w,p.y,.5,1);o.a=float4(.5,.5,1,0);o.b=float4(0,0,1,1);o.c=float4(-.1,-.1,-.98994949366,0);return o;}","vs_5_0");
        ComPtr<ID3D11VertexShader>fixtureVS;
        HR(d->CreateVertexShader(fixtureCode->GetBufferPointer(),fixtureCode->GetBufferSize(),nullptr,fixtureVS.GetAddressOf()));
        c->VSSetShader(fixtureVS.Get(),nullptr,0);c->PSSetShader(nativePS.Get(),nullptr,0);
        const float screen[8]={.125f,.125f,0,0,1,0,0,0};
        float misc[20]={};misc[16]=misc[17]=misc[18]=.2f;
        const float light[8]={0,0,0,1,1,1,1,0};
        auto screenCB=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,screen,sizeof(screen));
        auto miscCB=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,misc,sizeof(misc));
        auto lightCB=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,light,sizeof(light));
        CaptureOverrides nativeMesh=mesh;nativeMesh.psConstants[2]=screenCB.Get();
        nativeMesh.psConstants[3]=miscCB.Get();nativeMesh.psConstants[12]=lightCB.Get();
        c->UpdateSubresource(material.Get(),0,nullptr,white,16,0);
        ID3D11ShaderResourceView* nativeMaterials[]={srv.Get(),srv.Get()};
        c->PSSetShaderResources(0,2,nativeMaterials);
        for(UINT slot:{2u,6u,7u})c->PSSetSamplers(slot,1,&sampler);
        PassSpec nativeSpec=depthSpec;nativeSpec.psConstants=(1u<<2)|(1u<<3)|(1u<<12);
        nativeSpec.livePSConstants=(1u<<2)|(1u<<3)|(1u<<12);
        nativeSpec.materialTextures=3;nativeSpec.liveTextures=4;nativeSpec.samplers=(1u<<2)|(1u<<6)|(1u<<7);
        HR(nativeDepthPass.Capture(d.Get(),c.Get(),nativeSpec,&nativeMesh));
        if(foregroundShader){std::ifstream f(foregroundShader,std::ios::binary);Check(bool(f));
            std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
            HR(nativeDepthPass.ConfigureForegroundDepth(bytes.data(),bytes.size()));}
        }
        for(bool array:{false,true}) {
            ComPtr<ID3D11Texture2D>depthTextures[2];
            ComPtr<ID3D11DepthStencilView>depthViews[2],readViews[2];
            ComPtr<ID3D11ShaderResourceView>depthSRVs[2];
            const float values[2]={.25f,.75f};EyeBindings depthEyes[2];
            for(unsigned e=0;e<2;++e) {
                D3D11_TEXTURE2D_DESC td={};td.Width=td.Height=8;td.MipLevels=1;
                td.ArraySize=array?2:1;td.Format=DXGI_FORMAT_R24G8_TYPELESS;td.SampleDesc.Count=1;
                td.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
                if(array && e)depthTextures[e]=depthTextures[0];
                else HR(d->CreateTexture2D(&td,nullptr,depthTextures[e].GetAddressOf()));
                D3D11_DEPTH_STENCIL_VIEW_DESC dv={};dv.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
                dv.ViewDimension=array?D3D11_DSV_DIMENSION_TEXTURE2DARRAY:D3D11_DSV_DIMENSION_TEXTURE2D;
                if(array){dv.Texture2DArray.FirstArraySlice=e;dv.Texture2DArray.ArraySize=1;}
                HR(d->CreateDepthStencilView(depthTextures[e].Get(),&dv,depthViews[e].GetAddressOf()));
                dv.Flags=D3D11_DSV_READ_ONLY_DEPTH;
                HR(d->CreateDepthStencilView(depthTextures[e].Get(),&dv,readViews[e].GetAddressOf()));
                D3D11_SHADER_RESOURCE_VIEW_DESC sv={};sv.Format=DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
                sv.ViewDimension=array?D3D11_SRV_DIMENSION_TEXTURE2DARRAY:D3D11_SRV_DIMENSION_TEXTURE2D;
                if(array){sv.Texture2DArray.FirstArraySlice=e;sv.Texture2DArray.ArraySize=1;sv.Texture2DArray.MipLevels=1;}
                else sv.Texture2D.MipLevels=1;
                HR(d->CreateShaderResourceView(depthTextures[e].Get(),&sv,depthSRVs[e].GetAddressOf()));
                c->ClearDepthStencilView(depthViews[e].Get(),D3D11_CLEAR_DEPTH,values[e],0);
                c->ClearRenderTargetView(views[e][0].Get(),black);
                depthEyes[e].phase=300;depthEyes[e].outputCount=1;depthEyes[e].outputs[0]=views[e][0].Get();
                depthEyes[e].depth=readViews[e].Get();depthEyes[e].instance=instance;
                depthEyes[e].viewport={0,0,8,8,0,1};depthEyes[e].scissor={0,0,8,8};
                depthEyes[e].liveTextures[0]=depthSRVs[e].Get();
            }
            Check(depthPass.ReplayStereo(c.Get(),depthEyes));
            for(unsigned e=0;e<2;++e){const float expected[]={values[e],values[e],values[e],values[e]};
                Pixel(d.Get(),c.Get(),targets[e][0].Get(),expected);}
            // Actual hardware depth comparisons: charger in front of a hand,
            // hand in front of charger, and world behind both. The first mode
            // reproduces the old mismatch; remaining modes share hand depth.
            for(unsigned mode=0;mode<4;++mode){
                EyeBindings overlap[2];
                for(unsigned e=0;e<2;++e){
                    overlap[e].phase=100;overlap[e].outputCount=3;overlap[e].instance=instance;
                    overlap[e].viewport={0,0,8,8,0,mode==0?1.f:.04f};overlap[e].scissor={0,0,8,8};
                    overlap[e].depth=depthViews[e].Get();overlap[e].psConstants[0]={colors[e],16};
                    for(unsigned t=0;t<3;++t){overlap[e].outputs[t]=views[e][t].Get();
                        c->ClearRenderTargetView(views[e][t].Get(),black);}
                    c->ClearDepthStencilView(depthViews[e].Get(),D3D11_CLEAR_DEPTH,
                        mode==2?.01f:mode==3?.7f:.03f,0);
                }
                Check(body.ReplayStereo(c.Get(),overlap));
                for(unsigned e=0;e<2;++e)Pixel(d.Get(),c.Get(),targets[e][0].Get(),
                    mode==1||mode==3?colors[e]:black);
            }
            for(unsigned e=0;e<2;++e)c->ClearDepthStencilView(depthViews[e].Get(),D3D11_CLEAR_DEPTH,values[e],0);
            if(nativeDepthShader) {
            const float originalScreen[8]={.125f,.125f,0,0,1,0,0,0};
            for(unsigned e=0;e<2;++e){depthEyes[e].liveTextures[0]=nullptr;
                depthEyes[e].psConstants[2]={originalScreen,sizeof(originalScreen)};
                depthEyes[e].liveTextures[2]=depthSRVs[e].Get();c->ClearRenderTargetView(views[e][0].Get(),black);}
            // Actual measured ambient rows, not a runtime hardcoded policy.
            const float ambientRows[2][4]={{12/255.f,15/255.f,18/255.f,.5f},
                {20/255.f,27/255.f,33/255.f,1}};
            for(unsigned test=0;test<4;++test) {
                float liveMisc[2][20]={},liveLight[2][8]={};
                for(unsigned e=0;e<2;++e) {
                    const unsigned ambientIndex=(e+(test==1?1:0))%2;
                    for(unsigned i=0;i<4;++i)liveMisc[e][16+i]=ambientRows[ambientIndex][i];
                    if(test==2)liveMisc[e][19]=7; // shader does not consume ambient.w
                    liveLight[e][3]=.25f;
                    if(test==3)for(unsigned i=0;i<3;++i)liveLight[e][4+i]=.1f*(i+1)*(e+1);
                    depthEyes[e].psConstants[3]={liveMisc[e],sizeof(liveMisc[e])};
                    depthEyes[e].psConstants[12]={liveLight[e],sizeof(liveLight[e])};
                }
                Check(nativeDepthPass.ReplayStereo(c.Get(),depthEyes));
                for(unsigned e=0;e<2;++e) {
                    float expected[4];
                    for(unsigned i=0;i<3;++i)expected[i]=2*(liveMisc[e][16+i]+.75f*.98994949366f*liveLight[e][4+i]);
                    expected[3]=std::fmin(1.0f,2.0f*(1.0f/values[e]-1.0f));
                    Pixel(d.Get(),c.Get(),targets[e][0].Get(),expected);
                }
                depthEyes[1].psConstants[12].bytes=nullptr;
                Check(!nativeDepthPass.ReplayStereo(c.Get(),depthEyes));
            }
            // Captured Metro cb2 depth rows: near=.1, far=65. Reproduce
            // why changing only the equipment viewport is unsafe: the native
            // PS interprets compressed foreground depth as a surface at .104m,
            // and removes an effect whose fixture viewZ is 1m.
            const float measuredScreen[8]={.125f,.125f,0,0,-9.98461533f,10,65,0};
            float correctedScreen[8];std::memcpy(correctedScreen,measuredScreen,sizeof(correctedScreen));
            correctedScreen[4]/=.04f;
            const float distance=1.25f;
            const float worldDepth=(1/distance-measuredScreen[5])/measuredScreen[4];
            const float compressed=worldDepth*.04f;
            float fixtureMisc[20]={};fixtureMisc[16]=fixtureMisc[17]=fixtureMisc[18]=.2f;
            const float fixtureLight[8]={0,0,0,1,0,0,0,0};
            for(unsigned mode=0;mode<4;++mode){
                // Last mode shows the mixed-domain problem: coefficient-only
                // correction fails at a WORLD pixel beyond the foreground.
                for(unsigned e=0;e<2;++e){
                    c->ClearDepthStencilView(depthViews[e].Get(),D3D11_CLEAR_DEPTH,
                        mode==0||mode==3?worldDepth:compressed,0);
                    c->ClearRenderTargetView(views[e][0].Get(),black);
                    depthEyes[e].viewport.MaxDepth=mode==0?1.f:.04f;
                    depthEyes[e].psConstants[2]={mode>=2?correctedScreen:measuredScreen,sizeof(measuredScreen)};
                    depthEyes[e].psConstants[3]={fixtureMisc,sizeof(fixtureMisc)};
                    depthEyes[e].psConstants[12]={fixtureLight,sizeof(fixtureLight)};
                }
                Check(nativeDepthPass.ReplayStereo(c.Get(),depthEyes));
                const float expected[4]={.4f,.4f,.4f,mode==0||mode==2?.5f:0.f};
                for(unsigned e=0;e<2;++e)Pixel(d.Get(),c.Get(),targets[e][0].Get(),expected);
            }
            if(foregroundShader){
                ID3D11Buffer* sentinel=nativePose.Get();c->PSSetConstantBuffers(13,1,&sentinel);
                ComPtr<ID3D11PixelShader>sentinelPS;c->PSGetShader(sentinelPS.GetAddressOf(),nullptr,nullptr);
                D3D11_VIEWPORT sentinelVP={};UINT sentinelCount=1;c->RSGetViewports(&sentinelCount,&sentinelVP);
                // Foreground, world, non-zero viewport minimum, both eye
                // orderings, then native/unpatched replay after the variant.
                for(unsigned mode=0;mode<5;++mode){
                    for(unsigned e=0;e<2;++e){
                        const bool world=((mode+e)%2)==1;
                        const float lo=mode==2?.01f:0.f,hi=mode==2?.06f:.04f;
                        c->ClearDepthStencilView(depthViews[e].Get(),D3D11_CLEAR_DEPTH,
                            mode==4||world?worldDepth:lo+(hi-lo)*worldDepth,0);
                        depthEyes[e].viewport.MinDepth=lo;depthEyes[e].viewport.MaxDepth=hi;
                        depthEyes[e].remapForegroundDepth=mode!=4;
                        depthEyes[e].psConstants[2]={measuredScreen,sizeof(measuredScreen)};
                    }
                    Check(nativeDepthPass.ReplayStereo(c.Get(),depthEyes));
                    ComPtr<ID3D11Buffer>returnedCB;c->PSGetConstantBuffers(13,1,returnedCB.GetAddressOf());
                    ComPtr<ID3D11PixelShader>returnedPS;c->PSGetShader(returnedPS.GetAddressOf(),nullptr,nullptr);
                    D3D11_VIEWPORT returnedVP={};UINT returnedCount=1;c->RSGetViewports(&returnedCount,&returnedVP);
                    Check(returnedCB.Get()==sentinel);Check(returnedPS.Get()==sentinelPS.Get());
                    Check(returnedCount==sentinelCount&&!std::memcmp(&returnedVP,&sentinelVP,sizeof(returnedVP)));
                    for(unsigned e=0;e<2;++e){const float expected[4]={.4f,.4f,.4f,
                        mode!=4&&((mode+e)%2)==1?1.f:.5f};
                        // R24 quantization amplified by 1/.04: the alpha
                        // derivative at 1.25m bounds one LSB below 4.7e-5.
                        Pixel(d.Get(),c.Get(),targets[e][0].Get(),expected,15,.00005f);}
                }
                depthEyes[0].remapForegroundDepth=true;
                depthEyes[0].viewport.MaxDepth=depthEyes[0].viewport.MinDepth;
                Check(!nativeDepthPass.ReplayStereo(c.Get(),depthEyes));
            }
            }
        }
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);c->OMSetDepthStencilState(nullptr,0);
    }
    NativeVisualObservation::Recorder observer;
    observer.SetPath(L"Builds/native-visual-replay-tests/observation-fixture.jsonl");
    for(int slot=0;slot<6;++slot){Check(observer.Needs(slot));observer.Native(c.Get(),slot,10);Check(!observer.Needs(slot));}
    observer.Away(c.Get(),100);observer.Away(c.Get(),120);Check(!observer.Done());
    observer.Away(c.Get(),130);Check(!observer.Done());observer.Away(c.Get(),160);Check(observer.Done());
    restored.Reset();c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);Check(restored.Get()==original);
    restoredCB.Reset();c->PSGetConstantBuffers(0,1,restoredCB.GetAddressOf());Check(restoredCB.Get()==cb.Get());
    NativeVisualLightingObservation::Recorder lighting;
    lighting.SetPath(L"Builds/native-visual-replay-tests/lighting-fixture.jsonl");
    D3D11_TEXTURE2D_DESC observedDepthDesc={};observedDepthDesc.Width=observedDepthDesc.Height=8;
    observedDepthDesc.MipLevels=observedDepthDesc.ArraySize=observedDepthDesc.SampleDesc.Count=1;
    observedDepthDesc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;observedDepthDesc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D>observedDepthTexture;ComPtr<ID3D11DepthStencilView>observedDepth,otherDepth;
    HR(d->CreateTexture2D(&observedDepthDesc,nullptr,observedDepthTexture.GetAddressOf()));
    HR(d->CreateDepthStencilView(observedDepthTexture.Get(),nullptr,observedDepth.GetAddressOf()));
    D3D11_DEPTH_STENCIL_VIEW_DESC readOnlyDesc={};readOnlyDesc.Format=observedDepthDesc.Format;
    readOnlyDesc.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;readOnlyDesc.Flags=D3D11_DSV_READ_ONLY_DEPTH;
    HR(d->CreateDepthStencilView(observedDepthTexture.Get(),&readOnlyDesc,otherDepth.GetAddressOf()));
    Check(lighting.Select(-1,false,false,1,original,nullptr,1000)==-1);
    Check(lighting.Select(0,true,false,3,original,nullptr,1000)==-1);
    Check(lighting.Select(0,true,false,3,original,observedDepth.Get(),1000)==0);
    Check(lighting.Select(3,true,false,1,views[0][0].Get(),nullptr,1000)==-1);
    Check(lighting.Select(3,true,false,1,views[0][0].Get(),otherDepth.Get(),1000)==1);
    Check(lighting.Select(-1,false,false,3,original,observedDepth.Get(),1000)==2);
    Check(lighting.Select(-1,false,false,3,original,otherDepth.Get(),1000)==-1);
    Check(lighting.Select(-1,false,false,1,views[0][0].Get(),nullptr,1000)==-1);
    Check(lighting.Select(-1,false,false,1,views[0][0].Get(),observedDepth.Get(),1000)==-1);
    Check(lighting.Select(-1,false,false,1,views[0][0].Get(),otherDepth.Get(),1000)==3);
    Check(lighting.Select(-1,false,true,3,original,observedDepth.Get(),1000)==4);
    for(UINT slot:{2u,3u,12u})c->PSSetConstantBuffers(slot,1,&b);
    for(int kind=0;kind<5;++kind){
        ID3D11RenderTargetView* observedOutputs[]={original,views[0][1].Get(),views[0][2].Get()};
        const bool transparentKind=kind==1||kind==3;
        if(transparentKind)observedOutputs[0]=views[0][0].Get();
        c->OMSetRenderTargets(kind==0||kind==2?3:1,observedOutputs,
            transparentKind?otherDepth.Get():observedDepth.Get());
        for(unsigned sample=0;sample<3;++sample){
            ULONGLONG now=1000+sample*1500;
            Check(lighting.Due(kind,now));
            Check(lighting.Record(c.Get(),kind,now,10+sample,1,2,3,kind<2));
            Check(!lighting.Due(kind,now));
            Check(!lighting.Record(c.Get(),kind,now,10+sample,1,2,3,kind<2));
        }
        Check(lighting.Count(kind)==3);
    }
    Check(lighting.Done(6000));
    restored.Reset();c->OMGetRenderTargets(1,restored.GetAddressOf(),nullptr);Check(restored.Get()==original);
    for(UINT slot:{2u,3u,12u}){restoredCB.Reset();c->PSGetConstantBuffers(slot,1,restoredCB.GetAddressOf());Check(restoredCB.Get()==b);}
    NativeVisualLightingObservation::Recorder timeout;
    Check(timeout.Select(0,true,false,3,original,observedDepth.Get(),1000)==0);Check(timeout.Done(121001));
    c->ClearState();c->Flush();
    std::printf("Captured native depth shader: %s\n",nativeDepthShader?"tested (both eye layouts)":"not requested; synthetic depth only");
    std::printf("PASS: %u native visual pixel/stereo/phase checks (%s)\n",checks,hardware?"hardware":"WARP");
}
