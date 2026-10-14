// Combined outfits reuse their native draw pipeline, mesh and stereo targets.
// Only a private bone constant buffer is needed; no captured clothing replay.
namespace ArmCombined {
using NativeVisualReplay::ComPtr;
static ComPtr<ID3D11Buffer> palette;
static ID3D11DeviceContext1* owner=nullptr;
static unsigned long long generation=0,drawSerial=0;
static unsigned drawFrame=~0u,drawMask=0;
static bool openingRight=false;
static UINT openingStart=0;static INT openingBase=0;
static ID3D11Buffer* Palette(ID3D11DeviceContext1* context){
    if(!context)return nullptr;
    const auto gen=StereoTwin::gViewGeneration;
    if(owner!=context||generation!=gen){palette.Reset();owner=context;generation=gen;}
    if(!palette){
        ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=3856;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if(FAILED(device->CreateBuffer(&desc,nullptr,palette.GetAddressOf())))return nullptr;
    }
    return palette.Get();
}
static bool Apply(ID3D11DeviceContext1* context,bool left,const float parent[12],ID3D11Buffer*& saved,ID3D11Buffer*& result){
    if(!context||!parent||ArmGeometryCore06::family==HandArmFamily::Kind::Normal)return false;
    ID3D11Buffer* bound=nullptr;context->VSGetConstantBuffers(8,1,&bound);
    float data[1024];result=Palette(context);
    if(!bound||!result||!ArmGeometry06::Hand(left,parent,bound,data)){if(bound)bound->Release();return false;}
    context->UpdateSubresource(result,0,nullptr,data,0,0);context->VSSetConstantBuffers(8,1,&result);saved=bound;return true;
}
static bool ClaimSleeves(unsigned side){
    if(drawFrame!=G->frame_no||drawSerial!=ArmReference21::serial){drawFrame=G->frame_no;drawSerial=ArmReference21::serial;drawMask=0;}
    const unsigned bit=1u<<side;if(drawMask&bit)return false;drawMask|=bit;return true;
}
static void DrawSleeves(ID3D11DeviceContext1* context,UINT start,INT base,unsigned side,UINT instance){
    const auto& layout=HandArmFamily::Get(ArmGeometryCore06::family);
    // Caller has claimed exactly one side and bound that side's completed
    // palette. Palm/thumb weights at prologue sleeve boundaries stay intact.
    for(unsigned i=0;i<layout.sleeveRanges;++i){const auto& range=layout.sleeves[i];
        if(range.side==side)context->DrawIndexedInstanced(range.count,1,start+range.start,base,instance);
    }
}
}
