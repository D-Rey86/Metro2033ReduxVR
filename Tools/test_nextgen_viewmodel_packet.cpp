#include "../ThirdParty/3Dmigoto/DirectX11/NextGenViewmodelPacket.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace NextGenViewmodelPacket;
using Words=std::vector<unsigned>;
static void Add(Words& p,unsigned op,std::initializer_list<unsigned> values={}) {
    p.push_back(0x70000000+op); p.insert(p.end(),values);
}
static void GeometryCommand(Words& p,unsigned vertex=101,unsigned declaration=6) {
    Add(p,5,{111,0,0}); Add(p,14,{declaration,vertex,0,102,0});
}
static void Palette(Words& p,unsigned rows=108,bool header=true) {
    Add(p,25,{17,rows}); p.resize(p.size()+rows*4);
    if(header) Add(p,26,{18,rows});
}
static void Sleeve(Words& p) { Add(p,15,{0x84000890,7950,1202,46869,0,0x00700001}); }
static void HandCommand(Words& p) { Add(p,15,{0x84000fcc,9152,2354,54516,112,0x00700001}); }
static Words Begin() { Words p; Add(p,10,{0,0,5120,2842,0,0x3d23d70a}); return p; }
static Words Packet(bool handFirst=false) {
    auto p=Begin(); GeometryCommand(p);
    if(!handFirst) Sleeve(p);
    GeometryCommand(p); Palette(p); HandCommand(p);
    if(handFirst) Sleeve(p);
    Add(p,0); return p;
}
static bool FindHand(const Words& p,Hand& h,const Draw& d={6576,46869,7950,0}) {
    return Find(p.data(),unsigned(p.size()*4),d,h);
}
static void RigPalette(Words& p,unsigned rows,bool previous=true) {
    Palette(p,rows);
    if(previous){Add(p,25,{48,rows});p.resize(p.size()+rows*4);}
}
static Words RigPacket(bool handFirst=false) {
    auto p=Begin();
    auto hand=[&](){GeometryCommand(p);RigPalette(p,108);HandCommand(p);};
    auto sleeve=[&](){GeometryCommand(p);RigPalette(p,24);Sleeve(p);};
    if(handFirst){hand();sleeve();}else{sleeve();hand();}
    Add(p,0);return p;
}
static void CheckRig() {
    Hand h={};Rig rig={};
    for(bool handFirst:{false,true}){
        const auto p=RigPacket(handFirst);
        assert(Find(p.data(),unsigned(p.size()*4),{6576,46869,7950,0},h,&rig));
        assert(rig.sleeve.count==6576&&rig.sleeve.start==46869&&rig.sleeve.base==7950);
        assert(rig.hands.rows==108&&rig.sleeves.rows==24);
        for(const auto palette:{rig.hands,rig.sleeves}){
            const auto* bytes=reinterpret_cast<const unsigned char*>(p.data());
            assert(U32(bytes+palette.current-8)==17&&U32(bytes+palette.current-4)==palette.rows);
            assert(U32(bytes+palette.previous-8)==48&&U32(bytes+palette.previous-4)==palette.rows);
        }
        for(unsigned bytes=0;bytes<p.size()*4;bytes+=4)
            assert(!Find(p.data(),bytes,{6576,46869,7950,0},h,&rig));
    }
    const auto unchanged=rig;
    auto reject=[&](Words p){Add(p,0);assert(!Find(p.data(),unsigned(p.size()*4),{6576,46869,7950,0},h,&rig));assert(!std::memcmp(&rig,&unchanged,sizeof(rig)));};
    auto p=Begin();GeometryCommand(p);RigPalette(p,24,false);Sleeve(p);
    GeometryCommand(p);RigPalette(p,108);HandCommand(p);reject(p);
    p=Begin();GeometryCommand(p);RigPalette(p,24);Sleeve(p);
    GeometryCommand(p);RigPalette(p,108,false);HandCommand(p);reject(p);
    p=Begin();GeometryCommand(p);RigPalette(p,24);Sleeve(p);
    GeometryCommand(p);RigPalette(p,108);HandCommand(p);
    GeometryCommand(p);RigPalette(p,24);Sleeve(p);reject(p); // Ambiguous sleeves.
    p=Begin();GeometryCommand(p);RigPalette(p,24);Sleeve(p);
    Add(p,10,{0,0,5120,2842,0,0x3d23d70a});GeometryCommand(p);RigPalette(p,108);HandCommand(p);reject(p);
    p=Begin();GeometryCommand(p,103);RigPalette(p,24);Sleeve(p);
    GeometryCommand(p);RigPalette(p,108);HandCommand(p);reject(p);
    p=Begin();GeometryCommand(p);RigPalette(p,24);Sleeve(p);
    GeometryCommand(p);Palette(p,108);Add(p,25,{48,105});p.resize(p.size()+105*4);HandCommand(p);reject(p);
    p=Begin();GeometryCommand(p);RigPalette(p,24);Sleeve(p);
    GeometryCommand(p);Add(p,25,{48,108});p.resize(p.size()+108*4);HandCommand(p);reject(p); // Stale current palette.
    p=Packet();assert(FindHand(p,h));assert(!Find(p.data(),unsigned(p.size()*4),{6576,46869,7950,0},h,&rig));
    assert(Find(p.data(),unsigned(p.size()*4),{6576,46869,7950,0},h,&rig,false));
    assert(!rig.hands.rows&&!rig.sleeves.rows); // Existing weapon admission stays usable.
}
static void CheckWatch() {
    auto packet=[](unsigned copies,unsigned vertex=101,bool split=false,unsigned rows=6){
        auto p=RigPacket();p.pop_back();
        if(split)Add(p,10,{0,0,5120,2842,0,0x3d23d70a});
        for(unsigned i=0;i<copies;++i){GeometryCommand(p,vertex);RigPalette(p,rows);
            Add(p,15,{0x840007f4,101999,1904,530352,560,0x00700001});}
        Add(p,0);return p;
    };
    Hand h={};Rig rig={};
    auto p=packet(1);assert(Find(p.data(),unsigned(p.size()*4),{6576,46869,7950,0},h,&rig));
    assert(rig.watch.count==6108&&rig.watch.start==530352&&rig.watch.base==101999&&rig.watch.instanceOffset==560);
    for(const auto& rejected:{packet(0),packet(2),packet(1,103),packet(1,101,true),packet(1,101,false,9)}){
        assert(Find(rejected.data(),unsigned(rejected.size()*4),{6576,46869,7950,0},h,&rig));
        assert(!rig.watch.count); // Watch failure never broadens weapon admission.
    }
}
int main() {
    Hand h={}; auto p=Packet(); assert(FindHand(p,h));
    assert(h.start==54516&&h.base==9152&&h.instanceOffset==112&&h.effect==111);
    assert(U32(reinterpret_cast<const unsigned char*>(p.data())+h.paletteOffset-8)==17);
    assert(FindHand(Packet(true),h)); // Either native material sort order.
    assert(FindHand(p,h,{12132,54516,9152,112}));
    assert(!FindHand(p,h,{6576,46869,7950,112})); // Complete current draw identity.
    auto q=p; q.back()=0x70000023; assert(!FindHand(q,h));
    q=p; q.pop_back(); assert(!FindHand(q,h));
    assert(!Find(p.data(),Capacity+4,{6576,46869,7950,0},h));
    for(unsigned bytes=0;bytes<p.size()*4;bytes+=4)
        assert(!Find(p.data(),bytes,{6576,46869,7950,0},h));
    q=Begin(); GeometryCommand(q); Sleeve(q); GeometryCommand(q,103);
    Palette(q); HandCommand(q); Add(q,0); assert(!FindHand(q,h));
    q=Begin(); GeometryCommand(q); Sleeve(q); GeometryCommand(q,101,5);
    Palette(q); HandCommand(q); Add(q,0); assert(!FindHand(q,h));
    q=Begin(); GeometryCommand(q); Sleeve(q); Add(q,5,{111,0,0});
    Palette(q); HandCommand(q); Add(q,0); assert(!FindHand(q,h));
    q=Begin(); GeometryCommand(q); Sleeve(q); Add(q,10,{0,0,5120,2842,0,0x3d23d70a});
    Palette(q); HandCommand(q); Add(q,0); assert(!FindHand(q,h));
    q=Begin(); GeometryCommand(q); Sleeve(q); Palette(q,105); HandCommand(q); Add(q,0);
    assert(!FindHand(q,h));
    q=Begin(); GeometryCommand(q); Sleeve(q); Palette(q,108,false); HandCommand(q); Add(q,0);
    assert(!FindHand(q,h));
    q=Packet(); q.pop_back(); HandCommand(q); Add(q,0); assert(!FindHand(q,h));
    q=Packet(); q.pop_back(); Sleeve(q); Add(q,0); assert(!FindHand(q,h));
    q=Begin(); GeometryCommand(q); Sleeve(q); Add(q,25,{17,0xffffffff}); Add(q,0);
    assert(!FindHand(q,h)); // Overflow cannot wrap a variable payload size.
    q=Packet(); q.insert(q.end()-1,{0x70000027,0,0,0,0}); assert(!FindHand(q,h));
    CheckRig();CheckWatch();
    std::puts("NextGen packet: both draw orders, paired rig palettes, identity, sections, bounds and ambiguity pass");
}
