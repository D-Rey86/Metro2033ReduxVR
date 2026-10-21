// Optional native-bytecode conformance test. Pass the original E1FDE311 VS DXBC
// extracted/assembled locally from the game. Do not redistribute game bytecode.
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cassert>
#include <vector>
#include "../ThirdParty/3Dmigoto/DirectX11/LighterFlameGeometry.h"
using Microsoft::WRL::ComPtr;
static void ok(HRESULT h){if(FAILED(h)){printf("HRESULT %08x\n",unsigned(h));exit(2);}}
template<class T>static ComPtr<ID3D11Buffer> buffer(ID3D11Device* d,const T& data,UINT bind){
 D3D11_BUFFER_DESC desc={};desc.ByteWidth=sizeof(data);desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=bind;
 D3D11_SUBRESOURCE_DATA initial={};initial.pSysMem=&data;ComPtr<ID3D11Buffer> b;ok(d->CreateBuffer(&desc,&initial,&b));return b;
}
int main(int argc,char**argv){
 if(argc!=2)return 2;std::ifstream f(argv[1],std::ios::binary);std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
 unsigned checks=0;float maxError=0;
 for(auto type:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
  ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;ok(D3D11CreateDevice(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&d,nullptr,&c));
  ComPtr<ID3D11VertexShader>vs;ok(d->CreateVertexShader(bytes.data(),bytes.size(),nullptr,&vs));
  const char* gs="struct V {float4 p:SV_Position;};[maxvertexcount(1)] void main(point V i[1],inout PointStream<V> s){s.Append(i[0]);}";
  ComPtr<ID3DBlob>code,error;ok(D3DCompile(gs,strlen(gs),nullptr,nullptr,nullptr,"main","gs_5_0",0,0,&code,&error));
  const D3D11_SO_DECLARATION_ENTRY output={0,"SV_Position",0,0,4,0};const UINT outputStride=16;
  ComPtr<ID3D11GeometryShader>shader;ok(d->CreateGeometryShaderWithStreamOutput(code->GetBufferPointer(),code->GetBufferSize(),&output,1,&outputStride,1,D3D11_SO_NO_RASTERIZED_STREAM,nullptr,&shader));
  D3D11_INPUT_ELEMENT_DESC layout[]={{"TEXCOORD",0,DXGI_FORMAT_R32_UINT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"inst",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",1,DXGI_FORMAT_R32G32B32A32_FLOAT,1,16,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",2,DXGI_FORMAT_R16G16B16A16_UNORM,1,32,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",3,DXGI_FORMAT_R16G16_UNORM,1,40,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",4,DXGI_FORMAT_R16G16_UINT,1,44,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",5,DXGI_FORMAT_R16G16B16A16_UNORM,1,48,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",6,DXGI_FORMAT_R8G8B8A8_UNORM,1,56,D3D11_INPUT_PER_INSTANCE_DATA,1},
   {"inst",7,DXGI_FORMAT_R8G8B8A8_UNORM,1,60,D3D11_INPUT_PER_INSTANCE_DATA,1}};
  ComPtr<ID3D11InputLayout>il;ok(d->CreateInputLayout(layout,9,bytes.data(),bytes.size(),&il));
  const unsigned ids[4]={0,1,2,3};auto vertices=buffer(d.Get(),ids,D3D11_BIND_VERTEX_BUFFER);
  D3D11_BUFFER_DESC desc={};desc.ByteWidth=64;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_STREAM_OUTPUT;
  ComPtr<ID3D11Buffer>so,read;ok(d->CreateBuffer(&desc,nullptr,&so));desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ok(d->CreateBuffer(&desc,nullptr,&read));
  for(unsigned trial=0;trial<96;++trial){
   unsigned char packet[64]={};float pos[4]={.1f,.2f,.7f,.04f},vel[4]={.2f,.01f,-.3f,.07f};
   memcpy(packet,pos,16);memcpy(packet+16,vel,16);
   const unsigned short packed[16]={24,45,100,110,static_cast<unsigned short>(trial*421),static_cast<unsigned short>(30000+trial*31),0,255,32760,32790,32740,0,65535,65535,65535,65535};
   memcpy(packet+32,packed,32);
   float p[28]={};p[3]=100;p[4]=.8f;p[5]=.1f;p[6]=-.3f;p[7]=trial/95.f;
   const float profile[12]={.125f,1.f/3,8,18,1,.5f,1,0,0,0,0,0};memcpy(p+12,profile,48);
   const float eye[4]={-.2f,.1f,-.1f,0};const float desired[3]={.3f,.2f,-.6f};
   const float a=trial*.17f,ca=cosf(a),sa=sinf(a);float matrix[52]={};
   const float wv[12]={ca,-sa,0,.2f,sa,ca,0,-.1f,0,0,1,.7f};memcpy(matrix+36,wv,48);matrix[51]=1;
   auto cb0=buffer(d.Get(),matrix,D3D11_BIND_CONSTANT_BUFFER),cb4=buffer(d.Get(),eye,D3D11_BIND_CONSTANT_BUFFER),cb10=buffer(d.Get(),p,D3D11_BIND_CONSTANT_BUFFER),instance=buffer(d.Get(),packet,D3D11_BIND_VERTEX_BUFFER);
   ID3D11Buffer* inputs[2]={vertices.Get(),instance.Get()};const UINT strides[2]={4,64},offsets[2]={};
   c->IASetInputLayout(il.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);c->IASetVertexBuffers(0,2,inputs,strides,offsets);
   c->VSSetShader(vs.Get(),nullptr,0);ID3D11Buffer* cb=cb0.Get();c->VSSetConstantBuffers(0,1,&cb);cb=cb4.Get();c->VSSetConstantBuffers(4,1,&cb);cb=cb10.Get();c->VSSetConstantBuffers(10,1,&cb);
   c->GSSetShader(shader.Get(),nullptr,0);cb=so.Get();UINT zero=0;c->SOSetTargets(1,&cb,&zero);c->DrawInstanced(4,1,0,0);cb=nullptr;c->SOSetTargets(1,&cb,&zero);
   c->CopyResource(read.Get(),so.Get());D3D11_MAPPED_SUBRESOURCE mapped={};ok(c->Map(read.Get(),0,D3D11_MAP_READ,0,&mapped));float gpu[4][4];memcpy(gpu,mapped.pData,64);c->Unmap(read.Get(),0);
   float quad[4][3];const float scale=.5427f;assert(LighterFlameGeometry::Quad(packet,p,eye,wv,desired,scale,quad));
   for(unsigned n=0;n<4;++n)for(unsigned k=0;k<3;++k){float expected=desired[k]+scale*(gpu[n][k]-(gpu[0][k]+gpu[2][k])*.5f);float err=fabsf(expected-quad[n][k]);maxError=std::fmax(maxError,err);if(err>2e-6f){printf("mismatch trial=%u vertex=%u axis=%u gpu=%g cpu=%g\n",trial,n,k,expected,quad[n][k]);return 3;}++checks;}
  }
 }
 printf("Native VS hardware+WARP comparison: %u coordinates, max error %.9g\n",checks,maxError);
}
