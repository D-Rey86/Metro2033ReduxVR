#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

// Exact NextGen command schema, measured against its native interpreter.
// This reads an existing packet; it never executes, changes or copies it.
namespace NextGenViewmodelPacket {
constexpr unsigned Capacity = 32768;
struct Draw { unsigned count, start, base, instanceOffset; };
struct Hand {
    unsigned start, base, instanceOffset, paletteOffset, shaderVariant;
    uint64_t effect;
};
struct PaletteSpan { unsigned current, previous, rows; };
struct Rig {
    Draw sleeve;
    PaletteSpan hands, sleeves;
    Draw watch;
};
struct Geometry { unsigned declaration; uint64_t vertices, indices; bool valid; };
inline unsigned U32(const unsigned char* p) { unsigned v; std::memcpy(&v,p,4); return v; }
inline uint64_t U64(const unsigned char* p) { uint64_t v; std::memcpy(&v,p,8); return v; }
inline bool Same(const Geometry& a,const Geometry& b) {
    return a.valid && b.valid && a.declaration==6 && b.declaration==6
        && a.vertices && a.indices && a.vertices==b.vertices && a.indices==b.indices;
}
inline bool Instanced(const unsigned char* p) {
    return (U32(p)&0xff000000u)==0x84000000u && U32(p+20)==0x00700001u;
}
inline bool Matches(const unsigned char* p,const Draw& d) {
    return Instanced(p) && (U32(p)&0xffffffu)*3==d.count
        && U32(p+4)==d.base && U32(p+12)==d.start && U32(p+16)==d.instanceOffset;
}
// Require a unique current draw and normal hand in the same explicit native
// viewmodel section, with the same native vertex/index buffers and declaration.
inline bool Find(const void* data,unsigned bytes,const Draw& draw,Hand& out,Rig* rig=nullptr,
    bool requireRig=true) {
    if(!data || bytes>Capacity || bytes<4 || (bytes&3)) return false;
    const auto* packet=static_cast<const unsigned char*>(data);
    Geometry geometry={},anchorGeometry={},handGeometry={},sleeveGeometry={},watchGeometry={};
    unsigned section=0,anchorSection=0,handSection=0,anchors=0,hands=0;
    unsigned palette=0,rows=0,header=0,variant=0,previous=0,previousRows=0;
    unsigned sleeves=0,sleeveSection=0,watches=0,watchSection=0;
    unsigned material=0,currentMaterial=0,previousMaterial=0;
    uint64_t effect=0;
    bool viewmodel=false,ended=false;
    Hand candidate={};
    Rig paired={};
    for(unsigned offset=0;offset<=bytes-4;) {
        const unsigned opcode=U32(packet+offset);
        if(opcode<0x70000000u || opcode>0x7000002cu) return false;
        const unsigned op=opcode-0x70000000u;
        if(!op) { ended=true; break; }
        // Payload bytes. Reserved commands and native callbacks have no
        // admitted interpretation here and therefore cannot supply a pose.
        static const int sizes[45]={0,0,16,8,40,12,12,16,-2,0,24,8,4,4,20,24,
            16,8,4,4,48,64,64,68,20,-3,8,8,8,4,4,4,0,12,8,-1,-1,16,0,-1, -1,8,-1,4,8};
        int size=sizes[op];
        const unsigned remain=bytes-offset-4;
        const auto* p=packet+offset+4;
        if(size==-2 || size==-3) {
            const unsigned prefix=size==-2?4:8;
            if(remain<prefix) return false;
            const unsigned count=U32(p+prefix-4);
            if(count>(remain-prefix)/16) return false;
            size=int(prefix+count*16);
        }
        if(size<0 || unsigned(size)>remain) return false;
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
            if(Instanced(p) && (U32(p)&0xffffffu)==4044 && U32(p+8)==2354
                && rows==108 && header==108 && palette && effect) {
                ++hands; handSection=section; handGeometry=geometry;
                candidate={U32(p+12),U32(p+4),U32(p+16),palette,variant,effect};
                paired.hands={palette,previous,previousRows==rows
                    &&currentMaterial==material&&previousMaterial==material?rows:0};
            }
            if(Instanced(p) && (U32(p)&0xffffffu)==2036 && U32(p+8)==1904) {
                ++watches; watchSection=section; watchGeometry=geometry;
                if(rows==6 && header==6 && palette && effect && currentMaterial==material)
                    paired.watch={6108,U32(p+12),U32(p+4),U32(p+16)};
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
    const bool pairedValid=sleeves==1 && sleeveSection==handSection && Same(handGeometry,sleeveGeometry)
        && paired.hands.previous && paired.hands.rows==108
        && paired.sleeves.previous && paired.sleeves.rows==24;
    if(rig && requireRig && !pairedValid) return false;
    if(watches!=1 || watchSection!=handSection || !Same(handGeometry,watchGeometry)) paired.watch={};
    if(rig) *rig=pairedValid?paired:Rig{};
    out=candidate; return true;
}
}
