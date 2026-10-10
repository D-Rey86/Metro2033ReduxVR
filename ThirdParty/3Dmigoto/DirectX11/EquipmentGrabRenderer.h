#pragma once
#include "NativeVisualReplayState.h"
#include "VRPose.h"
#include "EquipmentGrabGeometry.h"
#if defined(METRO_SHARED_BODY_GRAB)
#include "BodyThrowableCounter.h"
#endif
// Optional calibration outlines only. Reuses the native stereo color targets;
// no camera, render texture, readback, scene search or per-frame allocation.
class EquipmentGrabRenderer {
    NativeVisualReplay::State state_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> ps_;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> layout_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertices_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> raster_;
    struct Vertex {float p[4],color[4];};
    bool attempted_=false,ready_=false;
#if defined(METRO_SHARED_BODY_GRAB)
    BodyThrowableCounter::Glyph glyphs_[4];
#endif
public:
    bool Init(ID3D11Device1* device){
        if(attempted_)return ready_;attempted_=true;
        using Microsoft::WRL::ComPtr;
        const char* source="struct V{float4 p:POSITION;float4 c:COLOR;};struct O{float4 p:SV_Position;float4 c:COLOR;};"
            "O vs(V v){O o;o.p=v.p;o.p.z=0;o.c=v.c;return o;}float4 ps(O v):SV_Target{return v.c;}";
        ComPtr<ID3DBlob> vs,ps;
        if(FAILED(state_.Create(device))
            ||FAILED(D3DCompile(source,strlen(source),"grab_boxes",nullptr,nullptr,"vs","vs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,vs.GetAddressOf(),nullptr))
            ||FAILED(D3DCompile(source,strlen(source),"grab_boxes",nullptr,nullptr,"ps","ps_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,ps.GetAddressOf(),nullptr))
            ||FAILED(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,vs_.GetAddressOf()))
            ||FAILED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,ps_.GetAddressOf())))return false;
        const D3D11_INPUT_ELEMENT_DESC elements[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0}};
        D3D11_BUFFER_DESC buffer={};buffer.ByteWidth=sizeof(Vertex)*
#if defined(METRO_SHARED_BODY_GRAB)
            (4*426);
#else
            (EquipmentGrab::MaxBoxes*30);
#endif
        buffer.Usage=D3D11_USAGE_DYNAMIC;buffer.BindFlags=D3D11_BIND_VERTEX_BUFFER;buffer.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        D3D11_DEPTH_STENCIL_DESC depth={};depth.DepthEnable=FALSE;
        D3D11_RASTERIZER_DESC raster={};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=TRUE;
        ready_=SUCCEEDED(device->CreateInputLayout(elements,2,vs->GetBufferPointer(),vs->GetBufferSize(),layout_.GetAddressOf()))
            &&SUCCEEDED(device->CreateBuffer(&buffer,nullptr,vertices_.GetAddressOf()))
            &&SUCCEEDED(device->CreateDepthStencilState(&depth,depth_.GetAddressOf()))
            &&SUCCEEDED(device->CreateRasterizerState(&raster,raster_.GetAddressOf()));
        return ready_;
    }
#if defined(METRO_SHARED_BODY_GRAB)
    bool DrawCounts(ID3D11DeviceContext1* context,ID3D11RenderTargetView* const targets[2],
        const D3D11_VIEWPORT& viewport,const float eyeMatrix[2][16],const VRPose::ThrowableHolder holders[4]){
        if(!ready_||!holders||!targets[0]||!targets[1])return false;
        bool any=false;for(unsigned i=0;i<4;++i)if(holders[i].counter){glyphs_[i].Set(holders[i].count);any=true;}
        if(!any)return true;
        NativeVisualReplay::Scope scope(context,state_);if(!scope.Active())return false;
        context->VSSetShader(vs_.Get(),nullptr,0);context->PSSetShader(ps_.Get(),nullptr,0);
        context->GSSetShader(nullptr,nullptr,0);context->HSSetShader(nullptr,nullptr,0);context->DSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(layout_.Get());const UINT stride=sizeof(Vertex),offset=0;
        ID3D11Buffer* vb=vertices_.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->OMSetDepthStencilState(depth_.Get(),0);context->OMSetBlendState(nullptr,nullptr,~0u);
        context->RSSetState(raster_.Get());context->RSSetViewports(1,&viewport);
        for(unsigned e=0;e<2;++e){Vertex vertices[4*426];unsigned n=0;
            for(unsigned i=0;i<4;++i)if(holders[i].counter){
                // Head-facing label, fixed to its holder's 3D position. Both
                // eyes retain independent projection and their relative offset.
                const auto& h=holders[i];const auto& glyph=glyphs_[i];
                for(unsigned j=0;j<glyph.Size();++j){const auto p=glyph.Points()[j];
                    const float point[3]={h.mount[3]+p.x,h.mount[7]+p.y+.09f,h.mount[11]};
                    auto& v=vertices[n++];for(unsigned r=0;r<4;++r)v.p[r]=eyeMatrix[e][r*4]*point[0]
                        +eyeMatrix[e][r*4+1]*point[1]+eyeMatrix[e][r*4+2]*point[2]+eyeMatrix[e][r*4+3];
                    const float color=j<6?.025f:.92f;v.color[0]=v.color[1]=v.color[2]=color;v.color[3]=1;
                }
            }
            D3D11_MAPPED_SUBRESOURCE mapped={};if(FAILED(context->Map(vertices_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return false;
            memcpy(mapped.pData,vertices,sizeof(Vertex)*n);context->Unmap(vertices_.Get(),0);
            context->OMSetRenderTargets(1,&targets[e],nullptr);context->Draw(n,0);
        }
        return true;
    }
#endif
    bool Draw(ID3D11DeviceContext1* context,ID3D11RenderTargetView* const targets[2],
        const D3D11_VIEWPORT& viewport,const float eyeMatrix[2][16],
        const VRPose::EquipmentGrabBox* boxes,unsigned count){
        if(!ready_||!count||count>EquipmentGrab::MaxBoxes||!targets[0]||!targets[1])return false;
        NativeVisualReplay::Scope scope(context,state_);if(!scope.Active())return false;
        context->VSSetShader(vs_.Get(),nullptr,0);context->PSSetShader(ps_.Get(),nullptr,0);
        context->GSSetShader(nullptr,nullptr,0);context->HSSetShader(nullptr,nullptr,0);context->DSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(layout_.Get());const UINT stride=sizeof(Vertex),offset=0;
        ID3D11Buffer* vb=vertices_.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        context->OMSetDepthStencilState(depth_.Get(),0);context->OMSetBlendState(nullptr,nullptr,~0u);
        context->RSSetState(raster_.Get());context->RSSetViewports(1,&viewport);
        for(unsigned eye=0;eye<2;++eye){Vertex vertices[EquipmentGrab::MaxBoxes*30];unsigned n=0;
            for(unsigned i=0;i<count;++i){const auto& b=boxes[i];float mvp[16];
                VRPose::Multiply4x4Affine3x4(eyeMatrix[eye],b.mount,mvp);
                auto vertex=[&](const float point[3],unsigned axis){Vertex& v=vertices[n++];
                    for(unsigned r=0;r<4;++r)v.p[r]=mvp[r*4]*point[0]+mvp[r*4+1]*point[1]+mvp[r*4+2]*point[2]+mvp[r*4+3];
                    const bool hand=b.item==EquipmentGrab::HandBoxItem;
                    v.color[0]=hand?.9f:b.selected?(axis==0?1.f:.25f):.1f;
                    v.color[1]=hand?.9f:b.selected?(axis==1?1.f:.25f):.85f;
                    v.color[2]=hand?.9f:b.selected?(axis==2?1.f:.25f):.85f;v.color[3]=1;
                };
                for(unsigned corner=0;corner<8;++corner)for(unsigned axis=0;axis<3;++axis)if(!(corner&(1u<<axis))){
                    float a[3],end[3];for(unsigned r=0;r<3;++r)a[r]=end[r]=(corner&(1u<<r))?b.high[r]:b.low[r];
                    end[axis]=b.high[axis];vertex(a,axis);vertex(end,axis);
                }
                // Palm-centre cross makes the point-based targets unambiguous.
                if(b.item==EquipmentGrab::HandBoxItem)for(unsigned axis=0;axis<3;++axis){float a[3]={},end[3]={};a[axis]=-.006f;end[axis]=.006f;vertex(a,axis);vertex(end,axis);}
            }
            D3D11_MAPPED_SUBRESOURCE mapped={};if(FAILED(context->Map(vertices_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return false;
            memcpy(mapped.pData,vertices,sizeof(Vertex)*n);context->Unmap(vertices_.Get(),0);
            context->OMSetRenderTargets(1,&targets[eye],nullptr);context->Draw(n,0);
        }
        return true;
    }
};
