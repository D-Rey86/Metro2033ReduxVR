// Included after the native hand observer and the existing IA/shadow tracking.
// This route never registers NextGen layouts in the legacy 64-byte pipeline.
#include "NextGenArmRender.inl"
#include "NextGenHeldLighter.inl"
namespace NextGenWeaponRender {
struct Key {
    ID3D11Buffer *vertices, *indices;
    ID3D11InputLayout *layout;
    UINT vertexOffset, vertexStride, indexOffset, indexFormat, count, start;
    INT base;
    UINT64 vs, ps;
    bool operator==(const Key &b) const {
        return vertices==b.vertices && indices==b.indices && layout==b.layout
            && vertexOffset==b.vertexOffset && vertexStride==b.vertexStride
            && indexOffset==b.indexOffset && indexFormat==b.indexFormat
            && count==b.count && start==b.start && base==b.base && vs==b.vs && ps==b.ps;
    }
};
struct Hash {
    size_t operator()(const Key &k) const {
        size_t h=1469598103934665603ull;
        const UINT64 values[]={UINT64(k.vertices),UINT64(k.indices),UINT64(k.layout),
            k.vertexOffset,k.vertexStride,k.indexOffset,k.indexFormat,k.count,k.start,
            UINT(k.base),k.vs,k.ps};
        for(auto v:values) h=(h^v)*1099511628211ull;
        return h;
    }
};
static std::unordered_map<Key,NextGenInstanceHistory::History,Hash> histories;
static ID3D11Buffer *instanceBuffer=nullptr;
static ID3D11DeviceContext1 *owner=nullptr;
static unsigned frame=~0u;
static LONG generation=0;
static uint64_t cameraEpoch=0;
static float affine[12]={};
static bool mounted=false, preHandDraw=false, exhausted=false, aimPublished=false;

static bool RightBounds(const NextGenNativeHandReference& reference,float out[6]){
    const auto* profile=NextGenHandFamily::Get(reference.hand.family);if(!profile)return false;
    const auto& p=reference.rig.hands;
    if(p.rows!=profile->rows||!p.current||p.current>32768-p.rows*16)return false;
    __try {
        const auto* packet=static_cast<const BYTE*>(VRPose::GetNextGenNativeCommandPacket());
        return packet&&VRPose::GetNextGenWorldHandBounds(unsigned(reference.hand.family),
            reinterpret_cast<const float*>(packet+p.current),p.rows/3,reference.instance.current,out);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

static void ClearHistories() {
    for(const auto &entry:histories) {
        entry.first.vertices->Release(); entry.first.indices->Release(); entry.first.layout->Release();
    }
    histories.clear(); exhausted=false;
}
static void Reset() {
    NextGenArmRender::Reset();
    ClearHistories();
    if(instanceBuffer) instanceBuffer->Release();
    instanceBuffer=nullptr; owner=nullptr; frame=~0u; generation=0; cameraEpoch=0;
    mounted=false; preHandDraw=false;
    sNextGenInputKind=NextGenInstanceFormat::Kind::None;
}

class Submission {
    ID3D11DeviceContext1 *context=nullptr;
    ID3D11Buffer *saved=nullptr;
    UINT savedStride=0,savedOffset=0;
public:
    Submission(ID3D11DeviceContext1 *ctx,ID3D11Device1 *device,UINT count,UINT instances,
        UINT start,INT base,UINT startInstance,UINT64 vs,UINT64 ps)
    {
        if(!NativeGameBuild::ExperimentalNextGen() || instances!=1 || startInstance
            || sIAStrides[1]!=112 || sNextGenInputKind==NextGenInstanceFormat::Kind::None
            || !IsViewmodelPass() || !sIAVertexBuffers[0] || !sIAIndexBuffer || !sCurrentInputLayout
            || !VRPose::IsGameplayModeActive() || VRPose::IsNativeMainMenuCached()
            || VRPose::IsStartupIntro() || StereoBatch::gEnabled) return;
        // A new context/device or render-resource generation invalidates both
        // object identities and previous submitted transforms.
        const LONG gen=StereoTwin::gViewGeneration;
        if(!gen) return;
        if(owner && owner!=ctx) return;
        if(generation!=gen) { ClearHistories(); generation=gen; frame=~0u; }
        owner=ctx;
        if(frame!=G->frame_no) {
            frame=G->frame_no; mounted=false; preHandDraw=false; cameraEpoch=0; aimPublished=false;
            VRPose::NoteNextGenWeaponMounted(false,0);
            ObserveNextGenNativeHandPacket(ctx,count,start,base);
            const auto &reference=sNextGenNativeHandReference;
            bool freeRight=false;
            if(reference.owner==ctx && reference.frame==frame && reference.generation==uint64_t(gen)) {
                freeRight=NextGenArmRender::EligibleFreeRight(reference.hand.family);
                float head[12],inverseView[12];
                mounted=VRPose::GetNextGenControllerWeaponAffine(reference.palm,head,&cameraEpoch);
                if(mounted){
                    float bounds[6];if(!freeRight&&RightBounds(reference,bounds))
                        VRPose::ConstrainNextGenWorldWeapon(head,reference.palm,reference.generation,bounds);
                    mounted=ControllerWeaponMount::InFirstEyeChart(head,G->vrEyeOffsetView[0],head)
                        &&NativeVisualReplay::MountInverse(G->vrViewCorrection3x4,inverseView);
                }
                if(mounted) NativeVisualReplay::MountMultiply(inverseView,head,affine);
            } else preHandDraw=true;
            if(!preHandDraw&&cameraEpoch)NextGenArmRender::Begin(ctx,device,reference,affine,cameraEpoch,mounted,freeRight);
            else NextGenArmRender::Invalidate();
        }
        // An unqualified packet must leave the whole assembly native. Never
        // move only the pieces that happen to follow a late hand reference.
        if(preHandDraw || exhausted || !cameraEpoch) return;
        const auto *bytes=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],112);
        if(!bytes) return;
        NextGenInstanceFormat::Payload native;
        memcpy(&native,bytes,sizeof(native));
        if(!NextGenInstanceFormat::FiniteTransforms(native)) return;
        if(!instanceBuffer) {
            D3D11_BUFFER_DESC desc={}; desc.ByteWidth=112;desc.Usage=D3D11_USAGE_DEFAULT;
            desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
            if(FAILED(device->CreateBuffer(&desc,nullptr,&instanceBuffer))) return;
        }
        const Key key={sIAVertexBuffers[0],sIAIndexBuffer,sCurrentInputLayout,
            sIAOffsets[0],sIAStrides[0],sIAIndexOffset,UINT(sIAIndexFormat),count,start,base,vs,ps};
        auto it=histories.find(key);
        if(it==histories.end()) {
            if(histories.size()>=256) { exhausted=true;return; }
            key.vertices->AddRef();key.indices->AddRef();key.layout->AddRef();
            it=histories.emplace(key,NextGenInstanceHistory::History{}).first;
        }
        float current[12];
        const int lighter=NextGenHeldLighter::Mount(ctx,count,start,base,vs,ps,current);
        const bool applyMount=lighter>=0?lighter==1:mounted;
        if(lighter<0&&mounted) {
            NativeVisualReplay::MountMultiply(affine,native.current,current);
            NextGenArmRender::MountWatch(ctx,count,start,base,vs,ps,native,current);
        }
        if(applyMount && !NativeVisualReplay::MountFinite(current,12)) return;
        ctx->IAGetVertexBuffers(1,1,&saved,&savedStride,&savedOffset);
        if(saved!=sIAVertexBuffers[1] || savedStride!=112 || savedOffset!=sIAOffsets[1]) {
            if(saved) saved->Release(); saved=nullptr;return;
        }
        const uint64_t epoch=(cameraEpoch<<32)|UINT(gen);
        const auto submitted=it->second.Submit(native,applyMount?current:nullptr,frame,epoch);
        if(lighter>=0)NextGenHeldLighter::Publish(native,submitted);
        if(!memcmp(&submitted,&native,sizeof(native))) {
            if(saved) saved->Release(); saved=nullptr;return;
        }
        // Native dynamic buffers and palettes are never modified. One small
        // private VB serves both inline eye draws; no staging or GPU readback.
        ctx->UpdateSubresource(instanceBuffer,0,nullptr,&submitted,0,0);
        if(lighter<0&&mounted && !aimPublished && !memcmp(submitted.current,current,48)) {
            VRPose::NoteNextGenWeaponMounted(true,cameraEpoch,affine);aimPublished=true;
        }
        const UINT stride=112,offset=0;
        ctx->IASetVertexBuffers(1,1,&instanceBuffer,&stride,&offset);
        context=ctx;
    }
    ~Submission() {
        if(!context) return;
        context->IASetVertexBuffers(1,1,&saved,&savedStride,&savedOffset);
        if(saved) saved->Release();
    }
};
}
static void ResetNextGenWeaponRender() { NextGenWeaponRender::Reset(); }
