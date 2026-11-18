#pragma once
#include "NativeVisualReplayState.h"
#include "VRPose.h"
#include "EquipmentGrabGeometry.h"
#if defined(METRO_MANUAL_RELOAD)
#include "ManualReloadHelp.h"
#endif
#if defined(METRO_SHARED_BODY_GRAB)
#include "BodyThrowableCounter.h"
#endif
#if defined(METRO_PHYSICAL_THROWABLES)
#include "ThrowableFuseCue.h"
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
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
    Microsoft::WRL::ComPtr<ID3D11VertexShader> ammoVS_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> ammoDepth_;
    bool ammoAttempted_=false;
#endif
#if defined(METRO_PHYSICAL_THROWABLES)
    Microsoft::WRL::ComPtr<ID3D11PixelShader> fusePS_;
    Microsoft::WRL::ComPtr<ID3D11BlendState> fuseBlend_;
    bool fuseAttempted_=false,fuseReady_=false;
#endif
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
            (std::max)(EquipmentGrab::MaxBoxes*30u,384u);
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
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
    void InitWorldAmmo(ID3D11Device1* device){
        if(ammoAttempted_||!ready_)return;
        ammoAttempted_=true;
        const char* source="struct V{float4 p:POSITION;float4 c:COLOR;};struct O{float4 p:SV_Position;float4 c:COLOR;};"
            "O vs(V v){O o;o.p=v.p;o.c=v.c;return o;}";
        Microsoft::WRL::ComPtr<ID3DBlob> shader;
        if(FAILED(D3DCompile(source,strlen(source),"world_ammo",nullptr,nullptr,"vs","vs_5_0",
            D3DCOMPILE_OPTIMIZATION_LEVEL3,0,shader.GetAddressOf(),nullptr))
            ||FAILED(device->CreateVertexShader(shader->GetBufferPointer(),shader->GetBufferSize(),nullptr,ammoVS_.GetAddressOf())))return;
        D3D11_DEPTH_STENCIL_DESC depth={};
        depth.DepthEnable=TRUE;
        depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        depth.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        device->CreateDepthStencilState(&depth,ammoDepth_.GetAddressOf());
    }

    void DrawWorldAmmo(ID3D11DeviceContext1* context,const NativeVisualReplay::EyeBindings (&eyes)[2],
        unsigned eyeCount,const float submitted[12],const VRPose::WorldAmmoVisual& ammo){
        if(!ammoVS_||!ammoDepth_||!ammo.count||!NativeVisualReplay::MountFinite(submitted,12))return;
        using Shape=VRPose::WorldAmmoShape;
        struct Profile {float radius[5],axis[5];float body[3],tip[3];};
        // Axis lengths and case diameters are in metres. Only a representative
        // pair is drawn when taking a handful of ammunition out of a gun.
        static constexpr Profile profiles[]={
            {{0,.005f,.005f,.003f,0},{-.032f,-.032f,.013f,.018f,.026f},{.27f,.19f,.10f},{.61f,.41f,.18f}},
            {{0,.010f,.010f,.009f,0},{-.035f,-.035f,-.023f,.035f,.035f},{.57f,.40f,.17f},{.42f,.055f,.035f}},
            {{0,.006f,.006f,.005f,0},{-.021f,-.021f,.011f,.016f,.024f},{.52f,.33f,.15f},{.36f,.36f,.34f}},
            {{0,.005f,.002f,.002f,0},{-.10f,-.086f,-.050f,.080f,.100f},{.25f,.19f,.13f},{.51f,.47f,.38f}},
            {{0,.006f,.0075f,.006f,0},{-.0075f,-.004f,0,.004f,.0075f},{.32f,.34f,.36f},{.38f,.39f,.41f}},
            {{0,.016f,.018f,.012f,0},{-.032f,-.032f,.027f,.034f,.034f},{.30f,.28f,.19f},{.61f,.45f,.20f}},
            {{0,.005f,.005f,.003f,0},{-.032f,-.032f,.013f,.018f,.026f},{.55f,.36f,.16f},{.75f,.49f,.21f}},
        };
        static constexpr float ring[8][2]={{1,0},{.707107f,.707107f},{0,1},{-.707107f,.707107f},
            {-1,0},{-.707107f,-.707107f},{0,-1},{.707107f,-.707107f}};
        const auto shape=unsigned(ammo.shape);
        if(shape>=ARRAYSIZE(profiles))return;
        const auto& profile=profiles[shape];
        const unsigned units=ammo.count>1&&ammo.shape!=Shape::Bolt&&ammo.shape!=Shape::Fuel?2:1;
        NativeVisualReplay::Scope scope(context,state_);
        if(!scope.Active())return;
        context->VSSetShader(ammoVS_.Get(),nullptr,0);context->PSSetShader(ps_.Get(),nullptr,0);
        context->GSSetShader(nullptr,nullptr,0);context->HSSetShader(nullptr,nullptr,0);context->DSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(layout_.Get());
        const UINT stride=sizeof(Vertex),offset=0;
        ID3D11Buffer* buffer=vertices_.Get();
        context->IASetVertexBuffers(0,1,&buffer,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->OMSetDepthStencilState(ammoDepth_.Get(),0);context->OMSetBlendState(nullptr,nullptr,~0u);
        context->RSSetState(raster_.Get());
        for(unsigned eye=0;eye<eyeCount;++eye){
            const auto& binding=eyes[eye];
            if(!binding.depth||!binding.outputCount||binding.vsConstants[1].size<160)continue;
            float projection[16],clip[16]={};
            memcpy(projection,static_cast<const BYTE*>(binding.vsConstants[1].bytes)+96,sizeof(projection));
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){
                clip[4*r+c]=c==3?projection[4*r+3]:0.f;
                for(unsigned j=0;j<3;++j)clip[4*r+c]+=projection[4*r+j]*submitted[4*j+c];
            }
            Vertex triangles[384];unsigned count=0;
            for(unsigned unit=0;unit<units;++unit)for(unsigned section=0;section<4;++section)for(unsigned side=0;side<8;++side){
                const float left=units==2?profile.radius[1]*1.1f*(unit?1.f:-1.f):0.f;
                const float shade=.74f+.22f*ring[side][0];
                const float* color=section>=2?profile.tip:profile.body;
                static constexpr unsigned corners[6][2]={{0,0},{0,1},{1,1},{0,0},{1,1},{1,0}};
                for(const auto& corner:corners){
                    const unsigned row=section+corner[0],angle=(side+corner[1])%8;
                    const float point[]={ammo.scale*(left+profile.radius[row]*ring[angle][0]),
                        ammo.scale*profile.radius[row]*ring[angle][1],ammo.scale*profile.axis[row]};
                    auto& vertex=triangles[count++];
                    for(unsigned r=0;r<4;++r){
                        const float* m=clip+4*r;
                        vertex.p[r]=m[0]*point[0]+m[1]*point[1]+m[2]*point[2]+m[3];
                    }
                    for(unsigned k=0;k<3;++k)vertex.color[k]=color[k]*shade;
                    vertex.color[3]=1.f;
                }
            }
            D3D11_MAPPED_SUBRESOURCE mapped={};
            if(FAILED(context->Map(vertices_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return;
            memcpy(mapped.pData,triangles,sizeof(Vertex)*count);
            context->Unmap(vertices_.Get(),0);
            auto viewport=binding.viewport;
            viewport.MinDepth=0.f;viewport.MaxDepth=1.f;
            context->RSSetViewports(1,&viewport);
            context->OMSetRenderTargets(1,binding.outputs,binding.depth);
            context->Draw(count,0);
        }
    }
#endif
#if defined(METRO_PHYSICAL_THROWABLES)
    bool InitFuse(ID3D11Device1* device){
        if(fuseAttempted_)return fuseReady_;fuseAttempted_=true;
        if(!ready_)return false;
        // Same vertex shader, layout and dynamic buffer as calibration/counts.
        // COLOR carries centred sprite UV and brightness for this pixel shader.
        const char* source="struct O{float4 p:SV_Position;float4 c:COLOR;};"
            "float4 ps(O v):SV_Target{float r=dot(v.c.xy,v.c.xy);"
            "float halo=saturate(1-r);halo*=halo;"
            "float core=saturate(1-r*6);"
            "if(v.c.w>.5){float end=saturate((1-abs(v.c.x))*5);"
            "halo=saturate(1-v.c.y*v.c.y);halo=halo*halo*end;"
            "core=saturate(1-abs(v.c.y)*4)*end;}"
            "return float4(float3(1,.48,.055)*halo*v.c.z+float3(1,.9,.5)*core*v.c.z,0);}";
        Microsoft::WRL::ComPtr<ID3DBlob> ps;
        D3D11_BLEND_DESC blend={};auto& b=blend.RenderTarget[0];
        b.BlendEnable=TRUE;b.SrcBlend=b.DestBlend=D3D11_BLEND_ONE;b.BlendOp=D3D11_BLEND_OP_ADD;
        b.SrcBlendAlpha=D3D11_BLEND_ZERO;b.DestBlendAlpha=D3D11_BLEND_ONE;b.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_RED|D3D11_COLOR_WRITE_ENABLE_GREEN|D3D11_COLOR_WRITE_ENABLE_BLUE;
        fuseReady_=SUCCEEDED(D3DCompile(source,strlen(source),"throwable_fuse",nullptr,nullptr,"ps","ps_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,ps.GetAddressOf(),nullptr))
            &&SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,fusePS_.GetAddressOf()))
            &&SUCCEEDED(device->CreateBlendState(&blend,fuseBlend_.GetAddressOf()));
        return fuseReady_;
    }
    bool DrawFuse(ID3D11DeviceContext1* context,ID3D11RenderTargetView* const targets[2],
        const D3D11_VIEWPORT& viewport,const float itemClip[2][16],const float projection[2][16],
        unsigned item,bool prepared,double seconds){
        if(!fuseReady_||!targets[0]||!targets[1])return false;
        for(unsigned e=0;e<2;++e)if(!std::isfinite(projection[e][0])||!std::isfinite(projection[e][5])
            ||std::abs(projection[e][0])<1e-6f||std::abs(projection[e][5])<1e-6f)return false;
        ThrowableFuseCue::Sprite sprites[ThrowableFuseCue::Capacity];
        const unsigned count=ThrowableFuseCue::Build(item,prepared,seconds,sprites);
        if(!count)return true;
        NativeVisualReplay::Scope scope(context,state_);if(!scope.Active())return false;
        context->VSSetShader(vs_.Get(),nullptr,0);context->PSSetShader(fusePS_.Get(),nullptr,0);
        context->GSSetShader(nullptr,nullptr,0);context->HSSetShader(nullptr,nullptr,0);context->DSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(layout_.Get());const UINT stride=sizeof(Vertex),offset=0;
        ID3D11Buffer* vb=vertices_.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->OMSetDepthStencilState(depth_.Get(),0);context->OMSetBlendState(fuseBlend_.Get(),nullptr,~0u);
        context->RSSetState(raster_.Get());context->RSSetViewports(1,&viewport);
        static const float corners[6][2]={{-1,-1},{-1,1},{1,1},{-1,-1},{1,1},{1,-1}};
        for(unsigned e=0;e<2;++e){Vertex vertices[ThrowableFuseCue::Capacity*6];unsigned n=0;
            for(unsigned i=0;i<count;++i){const auto& s=sprites[i];float head[4],tail[4];
                for(unsigned r=0;r<4;++r){head[r]=itemClip[e][r*4]*s.point[0]+itemClip[e][r*4+1]*s.point[1]
                    +itemClip[e][r*4+2]*s.point[2]+itemClip[e][r*4+3];
                    tail[r]=itemClip[e][r*4]*s.tail[0]+itemClip[e][r*4+1]*s.tail[1]
                        +itemClip[e][r*4+2]*s.tail[2]+itemClip[e][r*4+3];}
                if(!std::isfinite(head[3])||!std::isfinite(tail[3])||head[3]<=0||tail[3]<=0)continue;
                // Project both endpoints in the actual eye chart. Expand in
                // eye-view metres, keeping the two ends' independent depth.
                const float dx=(head[0]/head[3]-tail[0]/tail[3])/projection[e][0];
                const float dy=(head[1]/head[3]-tail[1]/tail[3])/projection[e][5];
                const float length=std::sqrt(dx*dx+dy*dy);
                const float ux=length>1e-8f?dx/length:1.f,uy=length>1e-8f?dy/length:0.f;
                for(const auto& corner:corners){auto& v=vertices[n++];
                    const float* end=corner[0]>0?head:tail;
                    const float x=s.radius*(ux*corner[0]-uy*corner[1]),y=s.radius*(uy*corner[0]+ux*corner[1]);
                    for(unsigned r=0;r<4;++r)v.p[r]=end[r]+projection[e][r*4]*x+projection[e][r*4+1]*y;
                    v.color[0]=corner[0];v.color[1]=corner[1];v.color[2]=s.intensity;v.color[3]=i>=2?1.f:0.f;
                }
            }
            if(!n)continue;
            D3D11_MAPPED_SUBRESOURCE mapped={};if(FAILED(context->Map(vertices_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return false;
            memcpy(mapped.pData,vertices,sizeof(Vertex)*n);context->Unmap(vertices_.Get(),0);
            context->OMSetRenderTargets(1,&targets[e],nullptr);context->Draw(n,0);
        }
        return true;
    }
#endif
#if defined(METRO_SHARED_BODY_GRAB)
    bool DrawCounts(ID3D11DeviceContext1* context,ID3D11RenderTargetView* const targets[2],
        const D3D11_VIEWPORT& viewport,const float eyeMatrix[2][16],const VRPose::ThrowableHolder holders[4],unsigned eyeCount=2){
        if(!ready_||!holders||(eyeCount!=1&&eyeCount!=2)||!targets[0]||(eyeCount==2&&!targets[1]))return false;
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
        for(unsigned e=0;e<eyeCount;++e){Vertex vertices[4*426];unsigned n=0;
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
        const VRPose::EquipmentGrabBox* boxes,unsigned count,unsigned eyeCount=2){
        if(!ready_||!count||count>EquipmentGrab::MaxBoxes||(eyeCount!=1&&eyeCount!=2)||!targets[0]||(eyeCount==2&&!targets[1]))return false;
        NativeVisualReplay::Scope scope(context,state_);if(!scope.Active())return false;
        context->VSSetShader(vs_.Get(),nullptr,0);context->PSSetShader(ps_.Get(),nullptr,0);
        context->GSSetShader(nullptr,nullptr,0);context->HSSetShader(nullptr,nullptr,0);context->DSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(layout_.Get());const UINT stride=sizeof(Vertex),offset=0;
        ID3D11Buffer* vb=vertices_.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        context->OMSetDepthStencilState(depth_.Get(),0);context->OMSetBlendState(nullptr,nullptr,~0u);
        context->RSSetState(raster_.Get());context->RSSetViewports(1,&viewport);
        for(unsigned eye=0;eye<eyeCount;++eye){Vertex vertices[EquipmentGrab::MaxBoxes*30];unsigned n=0;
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
#if defined(METRO_MANUAL_RELOAD)
    bool DrawReloadHelp(ID3D11DeviceContext1* context,ID3D11RenderTargetView* const targets[2],
        const D3D11_VIEWPORT& viewport,const float eyeMatrix[2][16],const ManualReloadHelp::Geometry& geometry,unsigned eyeCount=2){
        if(!ready_||!geometry.count||geometry.count>ManualReloadHelp::Geometry::Capacity||(eyeCount!=1&&eyeCount!=2)||!targets[0]||(eyeCount==2&&!targets[1]))return false;
        NativeVisualReplay::Scope scope(context,state_);if(!scope.Active())return false;
        context->VSSetShader(vs_.Get(),nullptr,0);context->PSSetShader(ps_.Get(),nullptr,0);
        context->GSSetShader(nullptr,nullptr,0);context->HSSetShader(nullptr,nullptr,0);context->DSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(layout_.Get());const UINT stride=sizeof(Vertex),offset=0;
        ID3D11Buffer* vb=vertices_.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        context->OMSetDepthStencilState(depth_.Get(),0);context->OMSetBlendState(nullptr,nullptr,~0u);
        context->RSSetState(raster_.Get());context->RSSetViewports(1,&viewport);
        for(unsigned eye=0;eye<eyeCount;++eye){Vertex vertices[ManualReloadHelp::Geometry::Capacity];
            for(unsigned i=0;i<geometry.count;++i){const auto& source=geometry.vertices[i];auto& v=vertices[i];
                for(unsigned r=0;r<4;++r){v.p[r]=eyeMatrix[eye][r*4+3];for(unsigned k=0;k<3;++k)v.p[r]+=eyeMatrix[eye][r*4+k]*source.point[k];}
                memcpy(v.color,source.color,12);v.color[3]=1;
            }
            D3D11_MAPPED_SUBRESOURCE mapped={};if(FAILED(context->Map(vertices_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return false;
            memcpy(mapped.pData,vertices,sizeof(Vertex)*geometry.count);context->Unmap(vertices_.Get(),0);
            context->OMSetRenderTargets(1,&targets[eye],nullptr);context->Draw(geometry.count,0);
        }
        return true;
    }
#endif

};
