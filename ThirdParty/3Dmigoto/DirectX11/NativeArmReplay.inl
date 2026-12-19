// Experimental: capture-only mode1; mode2 draws after the final current-frame hand.
// Existing Pass owns geometry/material/pipeline. Existing stereo surfaces reused.
namespace ArmDeferred09 {
using NativeVisualReplay::ComPtr;
static std::unique_ptr<NativeVisualReplay::Pass> pass;
static ComPtr<ID3D11Device1> device;static ComPtr<ID3D11DeviceContext1> owner;
static ComPtr<ID3D11PixelShader> worldPositionPS;
static ComPtr<ID3D11Buffer> fittedSleeve;
static ComPtr<ID3D11RenderTargetView> outputs[2][3];static ComPtr<ID3D11DepthStencilView> depths[2];
static unsigned stagedFrame=~0u,flushedFrame=~0u,fittedHandFrame=~0u;
#if defined(METRO_IK_DIAGNOSTICS)
static unsigned stageCalls=0,stages=0,flushes=0,qualified=0,draws=0,lastSides=0,lastGate=0;
#endif
static HRESULT captureResult=E_PENDING;
#if defined(METRO_IK_DIAGNOSTICS)
static volatile unsigned captureStep12=0;
#endif
static unsigned long long generation=0;
static unsigned nativeQualifiedFrame20=~0u;
static bool Flush(ID3D11DeviceContext1* context);
static float nativeParent[16],nativePalette[964];
static bool surfaceLinked18=false,templateReady18=false;static unsigned preparedAttempt18=~0u;static unsigned long long assetGeneration18=0;
static unsigned char cameras[2][NativeVisualReplay::EquipmentCamera::ByteWidth]{};
static D3D11_VIEWPORT viewport{};static D3D11_RECT scissor{};
#if defined(METRO_IK_DIAGNOSTICS)
static unsigned mode=0;
#endif
static unsigned Mode(){ARM_DIAGNOSTIC(mode=ArmProbe::requested?2u:0u);return ArmProbe::requested?2u:0u;}
// Acquisition only: verify original bytes before rebasing the private mesh.
// Native VS has no SV_VertexID input; HS/DS consume control-point attributes.
// normal-geometry-fnv01: indices0..1201,13152 index +38464 vertex =51616 total.
#if defined(METRO_IK_DIAGNOSTICS)
static volatile unsigned compactStep14=0,compactVertexBytes14=0,compactIndexBytes14=0;
static unsigned long long compactHash14=0;
#endif
static HRESULT CompactSleeve14(ID3D11DeviceContext1* context,UINT start,INT base,
 ComPtr<ID3D11Buffer>& vertices,ComPtr<ID3D11Buffer>& indices){
 ARM_DIAGNOSTIC(compactStep14=1);
 if(!context||!device||!sIAIndexBuffer||!sIAVertexBuffers[0]
   ||sIAIndexFormat!=DXGI_FORMAT_R16_UINT||sIAStrides[0]!=32)return E_INVALIDARG;
 ComPtr<ID3D11Device> actual,ibOwner,vbOwner,canonical;
 context->GetDevice(actual.GetAddressOf());sIAIndexBuffer->GetDevice(ibOwner.GetAddressOf());sIAVertexBuffers[0]->GetDevice(vbOwner.GetAddressOf());
 if(FAILED(device.As(&canonical))||actual.Get()!=canonical.Get()||actual.Get()!=ibOwner.Get()||actual.Get()!=vbOwner.Get())return E_INVALIDARG;
 D3D11_BUFFER_DESC ibDesc{},vbDesc{};sIAIndexBuffer->GetDesc(&ibDesc);sIAVertexBuffers[0]->GetDesc(&vbDesc);
 constexpr UINT indexBytes=6576*2;const unsigned long long ibBegin=(unsigned long long)sIAIndexOffset+(unsigned long long)start*2;
 if(ibBegin+indexBytes>ibDesc.ByteWidth)return E_INVALIDARG;
 ARM_DIAGNOSTIC(compactStep14=2);
 std::unique_ptr<unsigned char,decltype(&free)> rawIndices(ReadBufferRange(context,sIAIndexBuffer,UINT(ibBegin),indexBytes),&free);
 if(!rawIndices)return E_FAIL;
 auto* values=reinterpret_cast<unsigned short*>(rawIndices.get());UINT lo=65535,hi=0;
 for(unsigned i=0;i<6576;++i){lo=min(lo,UINT(values[i]));hi=max(hi,UINT(values[i]));}
 const long long first=(long long)base+lo;
 const unsigned long long vbBegin=first>=0?(unsigned long long)sIAOffsets[0]+(unsigned long long)first*32:~0ull;
 const unsigned long long vertexBytes=(unsigned long long)(hi-lo+1)*32;
 if(first<0||vertexBytes!=38464||vbBegin>vbDesc.ByteWidth||vertexBytes>vbDesc.ByteWidth-vbBegin)return E_INVALIDARG;
 ARM_DIAGNOSTIC(compactStep14=3);
 std::unique_ptr<unsigned char,decltype(&free)> rawVertices(ReadBufferRange(context,sIAVertexBuffers[0],UINT(vbBegin),UINT(vertexBytes)),&free);
 if(!rawVertices)return E_FAIL;
 unsigned long long hash=14695981039346656037ull;
 auto append=[&](const unsigned char* bytes,unsigned size){for(unsigned i=0;i<size;++i){hash^=bytes[i];hash*=1099511628211ull;}};
 append(rawIndices.get(),indexBytes);append(rawVertices.get(),UINT(vertexBytes));ARM_DIAGNOSTIC(compactHash14=hash);
 if(hash!=0x284370619E3D2907ull)return E_INVALIDARG;
 // Preserve index order, triangle side ranges, and every packed vertex attribute.
 for(unsigned i=0;i<6576;++i)values[i]=static_cast<unsigned short>(UINT(values[i])-lo);
 D3D11_BUFFER_DESC desc{};desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;desc.ByteWidth=UINT(vertexBytes);
 D3D11_SUBRESOURCE_DATA data{};data.pSysMem=rawVertices.get();ARM_DIAGNOSTIC(compactStep14=4);
 HRESULT hr=device->CreateBuffer(&desc,&data,vertices.GetAddressOf());if(FAILED(hr))return hr;
 FitNormalOpenCuff(rawVertices.get(), UINT(vertexBytes)/32);
 device->CreateBuffer(&desc,&data,fittedSleeve.GetAddressOf());
 desc.BindFlags=D3D11_BIND_INDEX_BUFFER;desc.ByteWidth=indexBytes;data.pSysMem=rawIndices.get();ARM_DIAGNOSTIC(compactStep14=5);
 hr=device->CreateBuffer(&desc,&data,indices.GetAddressOf());if(FAILED(hr))return hr;
 ARM_DIAGNOSTIC(compactVertexBytes14=UINT(vertexBytes);compactIndexBytes14=indexBytes);ARM_DIAGNOSTIC(compactStep14=6);return S_OK;
}
// Capture immutable mesh/material/shaders independently of native draw order.
static bool Stage(ID3D11DeviceContext1* context,UINT start,INT base,ID3D11PixelShader* positionPS){
 ARM_DIAGNOSTIC(++stageCalls;lastGate=0);
 if(!Mode()||ArmGeometryCore06::family!=HandArmFamily::Kind::Normal||!ArmGeometry06::Allowed()||!context)return false;ARM_DIAGNOSTIC(lastGate|=1);
 const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);const auto gen=StereoTwin::gViewGeneration;
 if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no||raw->second.data.size()!=3856||!gen)return false;ARM_DIAGNOSTIC(lastGate|=2);
 if(!owner){ComPtr<ID3D11Device> d;context->GetDevice(d.GetAddressOf());if(FAILED(d.As(&device)))return false;owner=context;}
 if(owner.Get()!=context)return false;
 if(worldPositionPS.Get()!=positionPS)worldPositionPS=positionPS;
 if(!pass){
  pass.reset(new NativeVisualReplay::Pass);NativeVisualReplay::PassSpec spec;
  spec.indexCount=6576;spec.outputCount=3;spec.phase=1;spec.preserveTessellation=true;
  spec.dsConstants=(1u<<1)|(1u<<5);spec.liveDSConstants=1u<<1;spec.dsMaterialTextures=1;spec.dsSamplers=1u<<1;
  spec.vsConstants=(1u<<1)|(1u<<5)|(1u<<8);spec.liveVSConstants=1u<<1;
  spec.psConstants=(1u<<1)|(1u<<5);spec.livePSConstants=1u<<1;spec.materialTextures=7;spec.samplers=1u<<1;
  ComPtr<ID3D11Buffer> vb,ib;captureResult=CompactSleeve14(context,start,base,vb,ib);
  if(SUCCEEDED(captureResult)){NativeVisualReplay::CaptureOverrides geometry;geometry.vertices=vb.Get();geometry.indices=ib.Get();geometry.stride=32;geometry.indexFormat=DXGI_FORMAT_R16_UINT;
   captureResult=pass->Capture(device.Get(),context,spec,&geometry);ARM_DIAGNOSTIC(captureStep12=SUCCEEDED(captureResult)?5u:0u);}
  if(SUCCEEDED(captureResult)){surfaceLinked18=pass->ShareSurfaceConstant5(context);if(!surfaceLinked18)captureResult=E_INVALIDARG;}
  if(SUCCEEDED(captureResult)){memcpy(nativePalette,raw->second.data.data(),3856);templateReady18=true;}
 }
 if(FAILED(captureResult)||!templateReady18||!surfaceLinked18||!pass->ReadyFor(context,1,3))return false;ARM_DIAGNOSTIC(lastGate|=4);
 NativeVisualReplay::MaterialInput material[16]{};for(unsigned slot=0;slot<3;++slot)material[slot].view=sBoundPSSRVs[slot];
 if(FAILED(pass->RefreshMaterials(device.Get(),context,material)))return false;
 ComPtr<ID3D11ShaderResourceView> bump;context->DSGetShaderResources(0,1,bump.GetAddressOf());
 if(!pass->RefreshDomainMaterial(context,0,bump.Get()))return false;
 ARM_DIAGNOSTIC(lastGate|=8);assetGeneration18=gen;nativeQualifiedFrame20=G->frame_no;ARM_DIAGNOSTIC(++stages);
 // Armed: source precedes targets. Holstered: current source follows targets.
 // Whichever callback completes the pair draws once, with both current.
 Flush(context);return true;
}
static bool Eyes18(NativeVisualReplay::EyeBindings (&eyes)[2]){
 constexpr unsigned size=NativeVisualReplay::EquipmentCamera::ByteWidth;
 for(unsigned e=0;e<EquipmentEyeCount();++e){auto& eye=eyes[e];eye.frame=G->frame_no;eye.generation=generation;eye.phase=1;eye.outputCount=3;
  for(unsigned i=0;i<3;++i)eye.outputs[i]=outputs[e][i].Get();eye.depth=depths[e].Get();eye.viewport=viewport;eye.scissor=scissor;eye.instance=nativeParent;
  eye.vsConstants[1].bytes=cameras[e];eye.vsConstants[1].size=size;eye.dsConstants[1].bytes=cameras[e];eye.dsConstants[1].size=size;
  eye.psConstants[1].bytes=cameras[e];eye.psConstants[1].size=size;
 }
 return pass&&pass->CanReplayEyes(owner.Get(),eyes,EquipmentEyeCount());
}
// Call at the exact normal hand pass, after RestoreEye0, before cuff edits.
static bool PrepareHand(ID3D11DeviceContext1* context){
 if(stagedFrame==G->frame_no&&context==owner.Get())return true;
 if(preparedAttempt18==G->frame_no)return false;preparedAttempt18=G->frame_no;stagedFrame=~0u;
 if(!Mode()||!ArmGeometry06::Allowed()||!pass||FAILED(captureResult)||!templateReady18||!surfaceLinked18
   ||context!=owner.Get()||!pass->ReadyFor(context,1,3)||assetGeneration18!=StereoTwin::gViewGeneration)return false;
 const auto& camera=sTrackedVRSlots[1];constexpr unsigned size=NativeVisualReplay::EquipmentCamera::ByteWidth;
 const auto* source=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
 if(!source||sIAStrides[1]!=64||sBoundRTVCount!=3||!sBoundDSV||!StereoTwin::gViewGeneration
   ||sLiveSourceCameraFrame!=G->frame_no||camera.buffer!=sBoundVSCB[1]
   ||camera.eye0Bytes.size()!=size||(StereoTwin::gDoubleDraw?camera.eye1Bytes.size()!=size:!camera.HasCurrentPrimary())
   ||!sBoundVSCB[5]||sBoundVSCB[5]!=sBoundPSCB[5]||sBoundVSCB[5]!=sBoundDSCB[5])return false;
 for(unsigned i=0;i<3;++i){
  auto* primary=sBoundRTVs[i];if(!primary)return false;
  outputs[0][i]=primary;
  if(StereoTwin::gDoubleDraw){
   auto* twin=StereoTwin::TwinRTV(primary);if(!twin||primary==twin)return false;
   outputs[1][i]=twin;
  }
 }
 depths[0]=sBoundDSV;
 if(StereoTwin::gDoubleDraw){
  auto* twin=StereoTwin::TwinDSV(sBoundDSV);if(!twin||twin==sBoundDSV)return false;
  depths[1]=twin;
 }
 if(!pass->CopySharedConstant(context,1,5,sBoundVSCB[5]))return false;
 // All weighted sleeve bones are rewritten in view space. Preserve CURRENT
 // native material payload, which c69 proved shared by both mesh parts.
 memset(nativeParent,0,48);nativeParent[0]=nativeParent[5]=nativeParent[10]=1;memcpy(nativeParent+12,source+48,16);
 memcpy(cameras[0],camera.eye0Bytes.data(),size);
 if(StereoTwin::gDoubleDraw)memcpy(cameras[1],camera.eye1Bytes.data(),size);
 viewport=sRSViewport;scissor={0,0,LONG(viewport.Width),LONG(viewport.Height)};generation=StereoTwin::gViewGeneration;
 NativeVisualReplay::EyeBindings eyes[2];if(!Eyes18(eyes))return false;
 stagedFrame=G->frame_no;sArmSleeveStagedFrame=G->frame_no;ARM_DIAGNOSTIC(++qualified);return true;
}
static ID3D11Buffer* PaletteForHand(ID3D11DeviceContext1* context){
 const auto* geometry=pass?pass->NativeGeometry(context):nullptr;return stagedFrame==G->frame_no&&geometry?geometry->constants[8].Get():nullptr;
}
static bool CanFitCuff(ID3D11DeviceContext1* context){
 return owner.Get()==context&&templateReady18&&fittedSleeve;
}
static void NoteFittedHand(){fittedHandFrame=G->frame_no;}
static bool Flush(ID3D11DeviceContext1* context){
 ARM_DIAGNOSTIC(++flushes;lastSides=0);
 if(!Mode()||ArmGeometryCore06::family!=HandArmFamily::Kind::Normal||nativeQualifiedFrame20!=G->frame_no||stagedFrame!=G->frame_no||flushedFrame==G->frame_no||generation!=StereoTwin::gViewGeneration||!pass||context!=owner.Get())return false;
 if(sBoundRTVCount!=3||sBoundDSV!=depths[0].Get())return false;for(unsigned i=0;i<3;++i)if(sBoundRTVs[i]!=outputs[0][i].Get())return false;
 NativeVisualReplay::EyeBindings eyes[2];if(!Eyes18(eyes))return false;flushedFrame=G->frame_no;
 if(Mode()!=2)return true;const unsigned sides=ArmGeometry06::frame==G->frame_no?ArmGeometry06::readyMask:0;if(!sides)return false;
 float palette[964];memcpy(palette,nativePalette,sizeof(palette));
 if(!ArmGeometryCore06::Skin(ArmGeometry06::targets,nativeParent,true,false,sides,palette)||!pass->UploadSharedVSConstant(context,8,palette,sizeof(palette)))return false;
 auto* positionPS=viewport.MinDepth==0.f&&viewport.MaxDepth==1.f?worldPositionPS.Get():nullptr;
 auto* cuff=fittedHandFrame==G->frame_no?fittedSleeve.Get():nullptr;
 const auto replay=[&](unsigned mask,bool reflected){
  return !mask||pass->ReplayEyes(context,eyes,EquipmentEyeCount(),mask==1?3288:0,mask==3?6576:3288,
     nullptr,reflected,cuff,positionPS);
 };
 const unsigned reflected=(unsigned(ArmGeometry06::reflectedArm[0])|(unsigned(ArmGeometry06::reflectedArm[1])<<1))&sides;
 float scaledParent[16];
 const float scale=ArmGeometry06::RigScale();
 if(scale!=1.f){
  memcpy(scaledParent,nativeParent,sizeof(scaledParent));
  ArmGeometry06::ScaleAboutBody(scaledParent,scale);
  for(auto& eye:eyes)eye.instance=scaledParent;
 }
 if(!replay(sides&~reflected,false))return false;
 if(reflected){
  // The palette was solved in the authored torso chart. Use the same chart
  // conversion as the hand and combined-sleeve draws.
  float parent[16];memcpy(parent,nativeParent,sizeof(parent));
  NativeVisualReplay::MountMultiply(ArmGeometry06::bodyReflection,eyes[0].instance,parent);
  for(auto& eye:eyes)eye.instance=parent;
  if(!replay(reflected,true))return false;
 }
 ARM_DIAGNOSTIC(lastSides=sides);ARM_DIAGNOSTIC(++draws);return true;
}
}
