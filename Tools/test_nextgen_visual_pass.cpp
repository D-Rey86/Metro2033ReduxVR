#define METRO_NEXTGEN_EXPERIMENTAL 1
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualPass.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NextGenInstanceFormat.h"
#include <d3dcompiler.h>
#include <d3d11shader.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"Temporal pass FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT hr){Check(SUCCEEDED(hr));}
static ComPtr<ID3DBlob> Shader(const char* text,const char* profile){
    ComPtr<ID3DBlob> code,errors;const auto hr=D3DCompile(text,std::strlen(text),nullptr,nullptr,nullptr,
        "main",profile,D3DCOMPILE_ENABLE_STRICTNESS,0,code.GetAddressOf(),errors.GetAddressOf());
    if(FAILED(hr)&&errors)std::fprintf(stderr,"%s",static_cast<const char*>(errors->GetBufferPointer()));
    HR(hr);return code;
}
static void Linkage(ID3DBlob* vertex,ID3DBlob* pixel){
    ComPtr<ID3D11ShaderReflection> vs,ps;
    HR(D3DReflect(vertex->GetBufferPointer(),vertex->GetBufferSize(),IID_PPV_ARGS(vs.GetAddressOf())));
    HR(D3DReflect(pixel->GetBufferPointer(),pixel->GetBufferSize(),IID_PPV_ARGS(ps.GetAddressOf())));
    D3D11_SHADER_DESC vd={},pd={};HR(vs->GetDesc(&vd));HR(ps->GetDesc(&pd));
    for(unsigned i=0;i<pd.InputParameters;++i){
        D3D11_SIGNATURE_PARAMETER_DESC input={};HR(ps->GetInputParameterDesc(i,&input));bool matched=false;
        for(unsigned j=0;j<vd.OutputParameters;++j){D3D11_SIGNATURE_PARAMETER_DESC output={};HR(vs->GetOutputParameterDesc(j,&output));
            if(!std::strcmp(input.SemanticName,output.SemanticName)&&input.SemanticIndex==output.SemanticIndex){
                if(input.Register!=output.Register)std::fprintf(stderr,"Shader linkage %s%u PS v%u versus VS o%u\n",input.SemanticName,input.SemanticIndex,input.Register,output.Register);
                matched=input.Register==output.Register&&(input.Mask&~output.Mask)==0;break;
            }
        }
        Check(matched);
    }
}
static ComPtr<ID3D11Buffer> Buffer(ID3D11Device* d,UINT bind,const void* data,UINT size,bool immutable=false){
    D3D11_BUFFER_DESC desc={};desc.ByteWidth=size;desc.BindFlags=bind;desc.Usage=immutable?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;
    D3D11_SUBRESOURCE_DATA initial={};initial.pSysMem=data;ComPtr<ID3D11Buffer> out;
    HR(d->CreateBuffer(&desc,&initial,out.GetAddressOf()));return out;
}
static ComPtr<ID3D11Texture2D> Target(ID3D11Device* d,UINT bind){
    D3D11_TEXTURE2D_DESC desc={};desc.Width=desc.Height=8;desc.ArraySize=desc.MipLevels=1;
    desc.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;desc.SampleDesc.Count=1;desc.BindFlags=bind;
    ComPtr<ID3D11Texture2D> out;HR(d->CreateTexture2D(&desc,nullptr,out.GetAddressOf()));return out;
}
static void Pixel(ID3D11Device* d,ID3D11DeviceContext* c,ID3D11Texture2D* t,const float expected[4]){
    D3D11_TEXTURE2D_DESC desc={};t->GetDesc(&desc);desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;HR(d->CreateTexture2D(&desc,nullptr,staging.GetAddressOf()));c->CopyResource(staging.Get(),t);
    D3D11_MAPPED_SUBRESOURCE map={};HR(c->Map(staging.Get(),0,D3D11_MAP_READ,0,&map));
    const auto* p=reinterpret_cast<const float*>(static_cast<const char*>(map.pData)+map.RowPitch*4)+16;
    for(unsigned i=0;i<4;++i){
        if(std::fabs(p[i]-expected[i])>=1e-6f)std::fprintf(stderr,"channel %u actual %.9g expected %.9g\n",i,p[i],expected[i]);
        Check(std::fabs(p[i]-expected[i])<1e-6f);
    }
    c->Unmap(staging.Get(),0);
}
int main(int argc,char** argv){
    const bool hardware=argc>1&&!std::strcmp(argv[1],"--hardware");
    ComPtr<ID3D11Device> base;ComPtr<ID3D11DeviceContext> bc;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,0,
        nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),nullptr,bc.GetAddressOf()));
    ComPtr<ID3D11Device1> d;ComPtr<ID3D11DeviceContext1> c;HR(base.As(&d));HR(bc.As(&c));
    const char* vsText=
        "cbuffer Material:register(b5){float4 material[4];}"
        "struct O{float4 p:SV_Position;nointerpolation float4 a:TEXCOORD0;nointerpolation float4 b:TEXCOORD1;nointerpolation float4 m:TEXCOORD2;};"
        "O main(float2 p:POSITION,float4 a:XFORM0,float4 b:XFORM1,float4 c:XFORM2,float4 x:XFORM3,float4 y:XFORM4,float4 z:XFORM5,float4 m:XFORM6){"
        "O o;float4 q=float4(p,0,1);o.p=float4(dot(a,q),dot(b,q),.5,1);o.a=float4(a.w,b.w,c.w,1)*material[0].x;o.b=float4(x.w,y.w,z.w,1)*material[0].x;o.m=m*material[0].x;return o;}";
    const char* psText=
        "cbuffer Material:register(b5){float4 material[4];}"
        "struct O{float4 a:SV_Target0;float4 b:SV_Target1;float4 m:SV_Target2;float4 v:SV_Target3;};"
        "O main(float4 position:SV_Position,nointerpolation float4 a:TEXCOORD0,nointerpolation float4 b:TEXCOORD1,nointerpolation float4 m:TEXCOORD2){O o;o.a=a+material[0].y;o.b=b+material[0].y;o.m=m+material[0].y;o.v=a-b+material[0].y;return o;}";
    auto vsCode=Shader(vsText,"vs_5_0"),psCode=Shader(psText,"ps_5_0");
    Linkage(vsCode.Get(),psCode.Get());
    ComPtr<ID3D11VertexShader> vs;ComPtr<ID3D11PixelShader> ps;ComPtr<ID3D11InputLayout> layout;
    HR(d->CreateVertexShader(vsCode->GetBufferPointer(),vsCode->GetBufferSize(),nullptr,vs.GetAddressOf()));
    HR(d->CreatePixelShader(psCode->GetBufferPointer(),psCode->GetBufferSize(),nullptr,ps.GetAddressOf()));
    D3D11_INPUT_ELEMENT_DESC elements[8]={{"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0}};
    for(unsigned i=0;i<7;++i)elements[i+1]={"XFORM",i,DXGI_FORMAT_R32G32B32A32_FLOAT,1,i*16,D3D11_INPUT_PER_INSTANCE_DATA,1};
    HR(d->CreateInputLayout(elements,8,vsCode->GetBufferPointer(),vsCode->GetBufferSize(),layout.GetAddressOf()));
    const float vertices[]={-1,-1,-1,3,3,-1};const unsigned indices[]={0,1,2};
    auto vb=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,vertices,sizeof(vertices));auto ib=Buffer(d.Get(),D3D11_BIND_INDEX_BUFFER,indices,sizeof(indices));
    NextGenInstanceFormat::Payload poses[2]={};
    for(unsigned e=0;e<2;++e){auto& p=poses[e];p.current[0]=p.current[5]=p.current[10]=p.previous[0]=p.previous[5]=p.previous[10]=1;
        p.current[3]=.125f+e*.125f;p.current[7]=-.125f;p.current[11]=.25f;
        p.previous[3]=-.25f-e*.125f;p.previous[7]=.125f;p.previous[11]=-.125f;
        const float metadata[]={1.5f+e,-2.25f,3.125f,.625f};memcpy(p.metadata,metadata,16);}
    auto nativeInstance=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,poses,sizeof(poses[0]));
    ID3D11Buffer* buffers[]={vb.Get(),nativeInstance.Get()};UINT strides[]={8,112},offsets[2]={};
    c->IASetVertexBuffers(0,2,buffers,strides,offsets);c->IASetIndexBuffer(ib.Get(),DXGI_FORMAT_R32_UINT,0);
    c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);
    float material[16]={1};auto cb5=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,material,sizeof(material));
    ID3D11Buffer* cb=cb5.Get();c->VSSetConstantBuffers(5,1,&cb);c->PSSetConstantBuffers(5,1,&cb);
    D3D11_RASTERIZER_DESC raster={};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=TRUE;
    ComPtr<ID3D11RasterizerState> rs;HR(d->CreateRasterizerState(&raster,rs.GetAddressOf()));c->RSSetState(rs.Get());
    PassSpec spec;spec.instanceBytes=112;spec.phase=1;spec.outputCount=4;spec.indexCount=3;spec.vsConstants=spec.psConstants=1u<<5;
    Pass invalid;auto badSpec=spec;badSpec.instanceBytes=80;Check(invalid.Capture(d.Get(),c.Get(),badSpec)==E_INVALIDARG);
    Pass pass;HR(pass.Capture(d.Get(),c.Get(),spec));Check(!pass.NativeGeometry(c.Get()));
    Check(pass.ShareTemporalSurfaceConstant5(c.Get()));
    auto alternate=Buffer(d.Get(),D3D11_BIND_CONSTANT_BUFFER,material,sizeof(material));
    cb=alternate.Get();c->PSSetConstantBuffers(5,1,&cb);
    Check(!pass.ShareTemporalSurfaceConstant5(c.Get()));
    c->VSSetConstantBuffers(5,1,&cb);Check(!pass.ShareTemporalSurfaceConstant5(c.Get()));
    cb=cb5.Get();c->VSSetConstantBuffers(5,1,&cb);c->PSSetConstantBuffers(5,1,&cb);

    // Reuse only explicitly supplied immutable authored geometry. Ordinary
    // acquisition still snapshots, and mutable or incomplete overrides fail.
    auto immutableVB=Buffer(d.Get(),D3D11_BIND_VERTEX_BUFFER,vertices,sizeof(vertices),true);
    auto immutableIB=Buffer(d.Get(),D3D11_BIND_INDEX_BUFFER,indices,sizeof(indices),true);
    CaptureOverrides shared;shared.retainImmutableGeometry=true;shared.vertices=immutableVB.Get();
    shared.indices=immutableIB.Get();shared.stride=8;shared.indexFormat=DXGI_FORMAT_R32_UINT;
    auto legacySpec=spec;legacySpec.instanceBytes=64;
    Pass geometryA,geometryB;HR(geometryA.Capture(d.Get(),c.Get(),legacySpec,&shared));
    HR(geometryB.Capture(d.Get(),c.Get(),legacySpec,&shared));
    const auto* ga=geometryA.NativeGeometry(c.Get());const auto* gb=geometryB.NativeGeometry(c.Get());
    Check(ga&&gb&&ga->vertices==immutableVB&&ga->indices==immutableIB
        &&gb->vertices==ga->vertices&&gb->indices==ga->indices);
    Check(!geometryA.ShareTemporalSurfaceConstant5(c.Get()));
    shared.retainImmutableGeometry=false;Pass cloned;HR(cloned.Capture(d.Get(),c.Get(),legacySpec,&shared));
    const auto* gc=cloned.NativeGeometry(c.Get());Check(gc&&gc->vertices!=immutableVB&&gc->indices!=immutableIB);
    shared.retainImmutableGeometry=true;shared.vertices=vb.Get();Pass mutableGeometry;
    Check(mutableGeometry.Capture(d.Get(),c.Get(),spec,&shared)==E_INVALIDARG);
    shared.vertices=immutableVB.Get();shared.indices=ib.Get();Pass mixedGeometry;
    Check(mixedGeometry.Capture(d.Get(),c.Get(),spec,&shared)==E_INVALIDARG);
    CaptureOverrides missing;missing.retainImmutableGeometry=true;Pass missingGeometry;
    Check(missingGeometry.Capture(d.Get(),c.Get(),spec,&missing)==E_INVALIDARG);
    EyeBindings eyes[2];ComPtr<ID3D11Texture2D> targets[2][4];ComPtr<ID3D11RenderTargetView> views[2][4];
    const float black[4]={};
    for(unsigned e=0;e<2;++e){auto& eye=eyes[e];eye.phase=1;eye.outputCount=4;eye.instanceBytes=112;
        eye.instance=reinterpret_cast<const float*>(&poses[e]);eye.viewport={0,0,8,8,0,1};eye.scissor={0,0,8,8};
        for(unsigned i=0;i<4;++i){targets[e][i]=Target(d.Get(),D3D11_BIND_RENDER_TARGET);HR(d->CreateRenderTargetView(targets[e][i].Get(),nullptr,views[e][i].GetAddressOf()));
            eye.outputs[i]=views[e][i].Get();c->ClearRenderTargetView(views[e][i].Get(),black);}}
    eyes[1].instanceBytes=64;Check(!pass.ReplayStereo(c.Get(),eyes));
    for(auto& eye:targets)for(auto& t:eye)Pixel(d.Get(),c.Get(),t.Get(),black);
    eyes[1].instanceBytes=112;Check(pass.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e){const auto& p=poses[e];const float a[]={p.current[3],p.current[7],p.current[11],1};
        const float b[]={p.previous[3],p.previous[7],p.previous[11],1};float metadata[4],velocity[4];memcpy(metadata,p.metadata,16);
        for(unsigned i=0;i<4;++i)velocity[i]=a[i]-b[i];
        Pixel(d.Get(),c.Get(),targets[e][0].Get(),a);Pixel(d.Get(),c.Get(),targets[e][1].Get(),b);
        Pixel(d.Get(),c.Get(),targets[e][2].Get(),metadata);Pixel(d.Get(),c.Get(),targets[e][3].Get(),velocity);}
    ComPtr<ID3D11Buffer> restored;UINT stride=0,offset=0;c->IAGetVertexBuffers(1,1,restored.GetAddressOf(),&stride,&offset);
    Check(restored.Get()==nativeInstance.Get()&&stride==112&&offset==0);
    // A single private upload must reach both shader stages while preserving
    // the caller's native material buffer and bindings.
    material[0]=2;material[1]=.5f;Check(pass.UploadSharedVSConstant(c.Get(),5,material,sizeof(material)));
    Check(pass.ReplayStereo(c.Get(),eyes));
    for(unsigned e=0;e<2;++e){const auto& p=poses[e];float metadata[4];memcpy(metadata,p.metadata,sizeof(metadata));
        const float values[4][4]={{p.current[3],p.current[7],p.current[11],1},
            {p.previous[3],p.previous[7],p.previous[11],1},
            {metadata[0],metadata[1],metadata[2],metadata[3]},
            {p.current[3]-p.previous[3],p.current[7]-p.previous[7],p.current[11]-p.previous[11],0}};
        for(unsigned i=0;i<4;++i){float expected[4];for(unsigned j=0;j<4;++j)expected[j]=values[i][j]*2+.5f;
            Pixel(d.Get(),c.Get(),targets[e][i].Get(),expected);}}
    restored.Reset();c->PSGetConstantBuffers(5,1,restored.GetAddressOf());Check(restored==cb5);
    std::printf("NextGen temporal replay: %u GPU current/previous/metadata/motion and atomic extent checks passed (%s)\n",checks,hardware?"hardware":"WARP");
}
