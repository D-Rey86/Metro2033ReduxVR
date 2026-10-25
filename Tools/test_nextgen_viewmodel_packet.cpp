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
    std::puts("NextGen packet: both draw orders, identity, geometry, sections, bounds and ambiguity pass");
}
