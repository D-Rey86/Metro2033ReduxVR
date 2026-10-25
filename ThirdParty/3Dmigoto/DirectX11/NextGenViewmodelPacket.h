#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include "NextGenHandFamily.h"

// Exact NextGen command schema, measured against its native interpreter.
// This reads an existing packet; it never executes, changes or copies it.
namespace NextGenViewmodelPacket {
constexpr unsigned Capacity = 32768;
struct Draw { unsigned count, start, base, instanceOffset; };
struct Hand {
    unsigned start, base, instanceOffset, paletteOffset, shaderVariant;
    uint64_t effect;
    HandArmFamily::Kind family;
};
struct PaletteSpan { unsigned current, previous, rows; };
struct Geometry { unsigned declaration; uint64_t vertices, indices; bool valid; };
struct CameraState { unsigned words[39]; bool valid; };
struct Rig {
    Draw sleeve;
    PaletteSpan hands, sleeves;
    Draw watch;
    Geometry geometry;
    CameraState camera;
};
struct ViewChart { unsigned view,projection,viewport; bool valid; };
inline unsigned U32(const unsigned char* p) { unsigned v; std::memcpy(&v,p,4); return v; }
inline uint64_t U64(const unsigned char* p) { uint64_t v; std::memcpy(&v,p,8); return v; }
inline bool Same(const Geometry& a,const Geometry& b) {
    return a.valid && b.valid && a.declaration==6 && b.declaration==6
        && a.vertices && a.indices && a.vertices==b.vertices && a.indices==b.indices;
}
inline bool Instanced(const unsigned char* p) {
    return (U32(p)&0xff000000u)==0x84000000u && U32(p+20)==0x00700001u;
}
inline bool RigidInstance(const unsigned char* p) {
    return (U32(p)&0xff000000u)==0x04000000u && U32(p+20)==0x00700001u;
}
inline bool AnalogGeometry(const Geometry& hand,const Geometry& watch) {
    return hand.valid&&watch.valid&&hand.declaration==6&&watch.declaration==5
        &&hand.vertices&&hand.indices&&hand.vertices==watch.vertices&&hand.indices==watch.indices;
}
inline bool SameChart(const unsigned char* packet,const ViewChart& a,const ViewChart& b) {
    return a.valid&&b.valid&&!std::memcmp(packet+a.view,packet+b.view,68)
        &&!std::memcmp(packet+a.projection,packet+b.projection,64)
        &&!std::memcmp(packet+a.viewport,packet+b.viewport,24);
}
inline void AdvanceChart(unsigned op,unsigned payload,const unsigned char* packet,ViewChart& chart,unsigned& stage) {
    if(op==4||op==20||op==21){chart={};stage=0;}
    if(op==23&&U32(packet+payload)==63){chart={payload,0,0,false};stage=1;}
    if(op==22){if(stage==1){chart.projection=payload;stage=2;}else{chart={};stage=0;}}
    if(op==10){if(stage==2){chart.viewport=payload;chart.valid=true;stage=3;}else{chart={};stage=0;}}
}
inline CameraState CaptureChart(const unsigned char* packet,const ViewChart& chart) {
    CameraState result={};if(!chart.valid)return result;
    std::memcpy(result.words,packet+chart.view,68);
    std::memcpy(result.words+17,packet+chart.projection,64);
    std::memcpy(result.words+33,packet+chart.viewport,24);
    for(unsigned i=1;i<39;++i){float value;std::memcpy(&value,result.words+i,4);if(!std::isfinite(value))return CameraState{};}
    result.valid=true;return result;
}
inline bool ReadCommand(const unsigned char* packet,unsigned offset,unsigned bytes,unsigned& op,unsigned& size) {
    if(offset>bytes-4)return false;
    const unsigned opcode=U32(packet+offset);
    if(opcode<0x70000000u||opcode>0x7000002cu)return false;
    op=opcode-0x70000000u;
    static const int sizes[45]={0,0,16,8,40,12,12,16,-2,0,24,8,4,4,20,24,
        16,8,4,4,48,64,64,68,20,-3,8,8,8,4,4,4,0,12,8,-1,-1,16,0,-1,-1,8,-1,4,8};
    int n=sizes[op];const unsigned remain=bytes-offset-4;
    if(n==-2||n==-3){const unsigned prefix=n==-2?4:8;
        if(remain<prefix)return false;
        const unsigned count=U32(packet+offset+4+prefix-4);
        if(count>(remain-prefix)/16)return false;
        n=int(prefix+count*16);
    }
    if(n<0||unsigned(n)>remain)return false;
    size=unsigned(n);return true;
}
inline bool Matches(const unsigned char* p,const Draw& d) {
    return Instanced(p) && (U32(p)&0xffffffu)*3==d.count
        && U32(p+4)==d.base && U32(p+12)==d.start && U32(p+16)==d.instanceOffset;
}
// Require a unique current draw and audited hand in the same explicit native
// viewmodel section, with the same native vertex/index buffers and declaration.
inline bool Find(const void* data,unsigned bytes,const Draw& draw,Hand& out,Rig* rig=nullptr,
    bool requireRig=true) {
    if(!data || bytes>Capacity || bytes<4 || (bytes&3)) return false;
    const auto* packet=static_cast<const unsigned char*>(data);
    Geometry geometry={},anchorGeometry={},handGeometry={},sleeveGeometry={},watchGeometry={};
    ViewChart chart={},handChart={},watchChart={};unsigned chartStage=0;
    unsigned section=0,anchorSection=0,handSection=0,anchors=0,hands=0;
    unsigned palette=0,rows=0,header=0,variant=0,previous=0,previousRows=0;
    unsigned sleeves=0,sleeveSection=0,watches=0,watchSection=0;
    unsigned material=0,currentMaterial=0,previousMaterial=0;
    uint64_t effect=0;
    bool viewmodel=false,ended=false;
    Hand candidate={};
    Rig paired={};
    for(unsigned offset=0;offset<=bytes-4;) {
        unsigned op,size;if(!ReadCommand(packet,offset,bytes,op,size))return false;
        if(!op) { ended=true; break; }
        // Payload bytes. Reserved commands and native callbacks have no
        // admitted interpretation here and therefore cannot supply a pose.
        const auto* p=packet+offset+4;
        // Ranger emits its wrist assembly after world draws, rebuilding the
        // exact same view/projection/viewport. Only this complete explicit
        // sequence can establish equivalence across native sections.
        AdvanceChart(op,offset+4,packet,chart,chartStage);
        if(op==4 || op==20 || op==21 || op==22 || (op==23 && U32(p)==63)) {
            ++section; palette=rows=header=previous=previousRows=0;
        }
        if(op==10) {
            float depth; std::memcpy(&depth,p+20,4);
            viewmodel=std::isfinite(depth) && depth>0 && depth<.5f;
            ++section; palette=rows=header=previous=previousRows=0;
        }
        if(op==5) {
            effect=U64(p); variant=U32(p+8); geometry.valid=false;
            ++material;
            // A new material must explicitly bind its own two palettes.
            previous=previousRows=0;
        }
        if(op==14) geometry={U32(p),U64(p+4),U64(p+12),true};
        // Other explicit geometry/stream bindings are not the admitted pair.
        if(op==7 || op==34 || op==37) geometry.valid=false;
        if(op==25 && U32(p)==17) { rows=U32(p+4); palette=offset+12; header=0; currentMaterial=material; }
        if(op==25 && U32(p)==48) { previousRows=U32(p+4); previous=offset+12; previousMaterial=material; }
        if(op==26 && U32(p)==18) header=U32(p+4);
        if(op==15 && viewmodel) {
            if(Matches(p,draw)) { ++anchors; anchorSection=section; anchorGeometry=geometry; }
            const auto* profile=NextGenHandFamily::Match((U32(p)&0xffffffu)*3,U32(p+8),rows);
            if(Instanced(p) && profile && header==rows && palette && effect) {
                ++hands; handSection=section; handGeometry=geometry;
                handChart=chart;
                candidate={U32(p+12),U32(p+4),U32(p+16),palette,variant,effect,profile->kind};
                paired.hands={palette,previous,previousRows==rows
                    &&currentMaterial==material&&previousMaterial==material?rows:0};
            }
            if(Instanced(p) && (U32(p)&0xffffffu)==2036 && U32(p+8)==1904) {
                ++watches; watchSection=section; watchGeometry=geometry;
                watchChart=chart;
                if(rows==6 && header==6 && palette && effect && currentMaterial==material)
                    paired.watch={6108,U32(p+12),U32(p+4),U32(p+16)};
            }
            // Rigid Survival casing has no bone-palette contract. Require its
            // own explicit material, camera and declaration instead.
            if(RigidInstance(p)&&(U32(p)&0xffffffu)==846&&U32(p+8)==602) {
                ++watches;watchSection=section;watchGeometry=geometry;watchChart=chart;
                if(effect)paired.watch={2538,U32(p+12),U32(p+4),U32(p+16)};
            }
            if(Instanced(p) && (U32(p)&0xffffffu)==2192 && U32(p+8)==1202
                && rows==24 && header==24 && palette && effect) {
                ++sleeves; sleeveSection=section; sleeveGeometry=geometry;
                paired.sleeve={6576,U32(p+12),U32(p+4),U32(p+16)};
                paired.sleeves={palette,previous,previousRows==rows
                    &&currentMaterial==material&&previousMaterial==material?rows:0};
            }
        }
        offset+=unsigned(size)+4;
    }
    if(!ended || anchors!=1 || hands!=1 || anchorSection!=handSection
        || !Same(anchorGeometry,handGeometry)) return false;
    const auto* profile=NextGenHandFamily::Get(candidate.family);
    const bool pairedValid=profile && paired.hands.previous && paired.hands.rows==profile->rows
        && (candidate.family!=HandArmFamily::Kind::Normal || (sleeves==1
            && sleeveSection==handSection && Same(handGeometry,sleeveGeometry)
            && paired.sleeves.previous && paired.sleeves.rows==24));
    if(rig && requireRig && !pairedValid) return false;
    const bool watchView=watchSection==handSection || (candidate.family==HandArmFamily::Kind::Late
        &&SameChart(packet,handChart,watchChart));
    const bool analog=paired.watch.count==2538;
    const bool watchCompatible=analog?(SameChart(packet,handChart,watchChart)
        &&AnalogGeometry(handGeometry,watchGeometry)):Same(handGeometry,watchGeometry);
    if(watches!=1 || (!analog&&!watchView) || !watchCompatible) paired.watch={};
    paired.geometry=handGeometry;paired.camera=CaptureChart(packet,handChart);
    if(rig) *rig=pairedValid?paired:Rig{};
    out=candidate; return true;
}
// Called once at the actual Ranger casing draw. Its packet may differ from
// the hand packet; require the same explicit camera and geometry, never a
// previous-frame instance offset or an inferred attachment pose.
inline bool FindWatch(const void* data,unsigned bytes,const Draw& draw,const Rig& handRig) {
    if(!data||bytes>Capacity||bytes<4||(bytes&3)||draw.count!=6108||!handRig.camera.valid)return false;
    const auto* packet=static_cast<const unsigned char*>(data);
    ViewChart chart={};Geometry geometry={};unsigned stage=0,material=0,currentMaterial=0,rows=0,header=0;
    unsigned anchors=0,watches=0;bool viewmodel=false,ended=false,qualified=false;uint64_t effect=0;
    for(unsigned offset=0;offset<=bytes-4;){
        unsigned op,size;if(!ReadCommand(packet,offset,bytes,op,size))return false;
        if(!op){ended=true;break;}const auto* p=packet+offset+4;
        AdvanceChart(op,offset+4,packet,chart,stage);
        if(op==4||op==20||op==21||op==22||(op==23&&U32(p)==63))rows=header=0;
        if(op==10){float depth;std::memcpy(&depth,p+20,4);viewmodel=std::isfinite(depth)&&depth>0&&depth<.5f;rows=header=0;}
        if(op==5){effect=U64(p);++material;geometry.valid=false;}
        if(op==14)geometry={U32(p),U64(p+4),U64(p+12),true};
        if(op==7||op==34||op==37)geometry.valid=false;
        if(op==25&&U32(p)==17){rows=U32(p+4);currentMaterial=material;}
        if(op==26&&U32(p)==18)header=U32(p+4);
        if(op==15&&viewmodel&&Instanced(p)&&(U32(p)&0xffffffu)*3==6108){
            ++watches;
            if(Matches(p,draw)){++anchors;const auto camera=CaptureChart(packet,chart);
                qualified=U32(p+8)==1904&&rows==6&&header==6&&effect&&currentMaterial==material
                    &&Same(geometry,handRig.geometry)&&camera.valid
                    &&!std::memcmp(camera.words,handRig.camera.words,sizeof(camera.words));}
        }
        offset+=size+4;
    }
    return ended&&anchors==1&&watches==1&&qualified;
}
// The timer can precede the casing. Resolve only the same packet's unique
// rigid casing; live traces prove its complete native112 data are ready before
// that early draw. Never borrow a preceding frame's angle or instance offset.
inline bool FindAnalogWatch(const void* data,unsigned bytes,const Rig& handRig,Draw& out) {
    if(!data||bytes>Capacity||bytes<4||(bytes&3)||!handRig.camera.valid)return false;
    const auto* packet=static_cast<const unsigned char*>(data);
    ViewChart chart={};Geometry geometry={};unsigned stage=0,watches=0;
    uint64_t effect=0;bool viewmodel=false,ended=false,qualified=false;Draw candidate={};
    for(unsigned offset=0;offset<=bytes-4;){
        unsigned op,size;if(!ReadCommand(packet,offset,bytes,op,size))return false;
        if(!op){ended=true;break;}const auto* p=packet+offset+4;
        AdvanceChart(op,offset+4,packet,chart,stage);
        if(op==4||op==20||op==21||op==22||(op==23&&U32(p)==63)){effect=0;geometry.valid=false;}
        if(op==10){float depth;std::memcpy(&depth,p+20,4);viewmodel=std::isfinite(depth)&&depth>0&&depth<.5f;effect=0;geometry.valid=false;}
        if(op==5){effect=U64(p);geometry.valid=false;}
        if(op==14)geometry={U32(p),U64(p+4),U64(p+12),true};
        if(op==7||op==34||op==37)geometry.valid=false;
        if(op==15&&viewmodel&&RigidInstance(p)&&(U32(p)&0xffffffu)*3==2538){
            ++watches;const auto camera=CaptureChart(packet,chart);
            qualified=U32(p+8)==602&&effect&&AnalogGeometry(handRig.geometry,geometry)
                &&camera.valid&&!std::memcmp(camera.words,handRig.camera.words,sizeof(camera.words));
            candidate={2538,U32(p+12),U32(p+4),U32(p+16)};
        }
        offset+=size+4;
    }
    if(!ended||watches!=1||!qualified)return false;
    out=candidate;return true;
}
}
