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
static void CheckRanger(){
    const Draw draw={17784,89421,15170,0};
    auto packet=[](unsigned vertices=3398,unsigned rows=138,bool previous=true,unsigned copies=1){
        auto p=Begin();GeometryCommand(p);RigPalette(p,rows,previous);
        for(unsigned i=0;i<copies;++i)Add(p,15,{0x84001728,15170,vertices,89421,0,0x00700001});
        GeometryCommand(p);RigPalette(p,6);
        Add(p,15,{0x840007f4,84523,1904,439890,4368,0x00700001});
        Add(p,0);return p;
    };
    Hand h={};Rig rig={};auto p=packet();
    assert(Find(p.data(),unsigned(p.size()*4),draw,h,&rig));
    assert(h.family==HandArmFamily::Kind::Late&&rig.hands.rows==138&&!rig.sleeve.count);
    assert(rig.watch.count==6108&&rig.watch.instanceOffset==4368);
    const auto* profile=NextGenHandFamily::Get(h.family);
    assert(profile&&profile->geometry==0xD122188825C00007ull&&profile->leftBones==23);
    assert(HandArmFamily::Get(h.family).geometry==0x17EBD84F84E8390Full);
    for(const auto& rejected:{packet(3397),packet(3398,135),packet(3398,138,false),packet(3398,138,true,2)})
        assert(!Find(rejected.data(),unsigned(rejected.size()*4),draw,h,&rig));
    for(unsigned bytes=0;bytes<p.size()*4;bytes+=4)
        assert(!Find(p.data(),bytes,draw,h,&rig));
    p=packet();p.pop_back();GeometryCommand(p);RigPalette(p,108);HandCommand(p);Add(p,0);
    assert(!Find(p.data(),unsigned(p.size()*4),draw,h,&rig)); // Two admitted hand families are ambiguous.
    p=Begin();GeometryCommand(p);RigPalette(p,138);Sleeve(p);
    Add(p,10,{0,0,5120,2842,0,0x3d23d70a});GeometryCommand(p);RigPalette(p,138);
    Add(p,15,{0x84001728,15170,3398,89421,0,0x00700001});Add(p,0);
    assert(!Find(p.data(),unsigned(p.size()*4),{6576,46869,7950,0},h,&rig));
    assert(NextGenHandFamily::Get(HandArmFamily::Kind::Armory)->rows==120);
    assert(NextGenHandFamily::Get(HandArmFamily::Kind::Opening)->rows==126);
    // Packet metadata selects a candidate; the observer must still verify the
    // full geometry hash because a different heavy suit also has 21252 indices.
    assert(NextGenHandFamily::Match(21252,4012,126)->geometry==0x25D0965A8E14E2FAull);
    auto chart=[](Words& words,unsigned changed=0){
        Add(words,23,{63});for(unsigned i=0;i<16;++i)words.push_back(i+unsigned(changed==1));
        Add(words,22);for(unsigned i=0;i<16;++i)words.push_back(i+unsigned(changed==2));
        Add(words,10,{0,0,5120+unsigned(changed==3),2842,0,0x3d23d70a});
    };
    for(unsigned changed=0;changed<4;++changed){
        p.clear();chart(p);GeometryCommand(p);RigPalette(p,138);
        Add(p,15,{0x84001728,15170,3398,89421,0,0x00700001});
        // Intervening world camera. Wrist must explicitly rebuild the chart.
        Add(p,20);p.resize(p.size()+12);chart(p,changed);
        GeometryCommand(p);RigPalette(p,6);
        Add(p,15,{0x840007f4,84523,1904,439890,4368,0x00700001});Add(p,0);
        assert(Find(p.data(),unsigned(p.size()*4),draw,h,&rig));
        assert(bool(rig.watch.count)==(changed==0));
        assert(FindWatch(p.data(),unsigned(p.size()*4),{6108,439890,84523,4368},rig)==(changed==0));
    }
    p.clear();chart(p);GeometryCommand(p);RigPalette(p,138);
    Add(p,15,{0x84001728,15170,3398,89421,0,0x00700001});Add(p,0);
    assert(Find(p.data(),unsigned(p.size()*4),draw,h,&rig)&&rig.camera.valid&&!rig.watch.count);
    auto wrist=[&](unsigned changed=0,unsigned vertex=101,unsigned copies=1,unsigned rows=6){
        Words q;chart(q,changed);GeometryCommand(q,vertex);RigPalette(q,rows);
        for(unsigned i=0;i<copies;++i)Add(q,15,{0x840007f4,84523,1904,439890,4368,0x00700001});
        Add(q,0);return q;
    };
    const Draw casing={6108,439890,84523,4368};auto q=wrist();
    assert(FindWatch(q.data(),unsigned(q.size()*4),casing,rig));
    for(unsigned bytes=0;bytes<q.size()*4;bytes+=4)assert(!FindWatch(q.data(),bytes,casing,rig));
    for(const auto& rejected:{wrist(1),wrist(2),wrist(3),wrist(0,103),wrist(0,101,2),wrist(0,101,1,9)})
        assert(!FindWatch(rejected.data(),unsigned(rejected.size()*4),casing,rig));
    assert(!FindWatch(q.data(),unsigned(q.size()*4),{6108,439890,84523,4480},rig));
    q[2]=0x7fc00000;assert(!FindWatch(q.data(),unsigned(q.size()*4),casing,rig));
}
static void CheckAnalog(){
    auto chart=[](Words& words,unsigned changed=0){
        Add(words,23,{63});for(unsigned i=0;i<16;++i)words.push_back(i+changed);
        Add(words,22);for(unsigned i=0;i<16;++i)words.push_back(i);
        Add(words,10,{0,0,5120,2842,0,0x3d23d70a});
    };
    auto casing=[](Words& p,unsigned vertices=602,unsigned declaration=5,unsigned vertexBuffer=101,
        unsigned copies=1,unsigned flags=0x04000000){
        GeometryCommand(p,vertexBuffer,declaration);
        for(unsigned i=0;i<copies;++i)Add(p,15,{flags|846,227474,vertices,990123,3024,0x00700001});
    };
    Hand h={};Rig rig={};Draw found={};
    for(bool normal:{false,true}){
        Words p;chart(p);
        if(normal){GeometryCommand(p);RigPalette(p,24);Sleeve(p);GeometryCommand(p);RigPalette(p,108);HandCommand(p);}
        else{GeometryCommand(p);RigPalette(p,126);Add(p,15,{0x84000000|7084,223462,4012,966255,112,0x00700001});}
        casing(p);Add(p,0);
        const Draw handDraw=normal?Draw{12132,54516,9152,112}:Draw{21252,966255,223462,112};
        assert(Find(p.data(),unsigned(p.size()*4),handDraw,h,&rig));
        assert(rig.watch.count==2538&&rig.camera.valid);
        assert(FindAnalogWatch(p.data(),unsigned(p.size()*4),rig,found));
        assert(found.count==2538&&found.start==990123&&found.base==227474&&found.instanceOffset==3024);
    }
    auto packet=[&](unsigned vertices=602,unsigned declaration=5,unsigned buffer=101,unsigned copies=1,
        unsigned changed=0,unsigned flags=0x04000000){Words p;chart(p,changed);casing(p,vertices,declaration,buffer,copies,flags);Add(p,0);return p;};
    const auto p=packet();assert(FindAnalogWatch(p.data(),unsigned(p.size()*4),rig,found));
    for(const auto& rejected:{packet(601),packet(602,6),packet(602,5,102),packet(602,5,101,2),
        packet(602,5,101,1,1),packet(602,5,101,1,0,0x84000000)})
        assert(!FindAnalogWatch(rejected.data(),unsigned(rejected.size()*4),rig,found));
    for(unsigned bytes=0;bytes<p.size()*4;bytes+=4)assert(!FindAnalogWatch(p.data(),bytes,rig,found));
    Words missing;chart(missing);Add(missing,14,{5,101,0,102,0});Add(missing,15,{0x0400034e,227474,602,990123,3024,0x00700001});Add(missing,0);
    assert(!FindAnalogWatch(missing.data(),unsigned(missing.size()*4),rig,found));
}
static void CheckOpening(){
    const Draw draw={21252,946173,217487,112};
    auto packet=[](unsigned vertices=4012,unsigned rows=126,bool previous=true,unsigned copies=1){
        auto p=Begin();GeometryCommand(p);RigPalette(p,rows,previous);
        for(unsigned i=0;i<copies;++i)Add(p,15,{0x84000000u|21252/3,217487,vertices,946173,112,0x00700001});
        Add(p,0);return p;
    };
    Hand h={};Rig rig={};auto p=packet();
    assert(Find(p.data(),unsigned(p.size()*4),draw,h,&rig));
    assert(h.family==HandArmFamily::Kind::Opening&&rig.hands.rows==126&&!rig.sleeve.count);
    const auto* profile=NextGenHandFamily::Get(h.family);
    assert(profile&&profile->geometry==0x25D0965A8E14E2FAull&&profile->leftBones==21);
    assert(profile->pixelShaders[0]==0x01B6069B15E2AE8Bull);
    assert(HandArmFamily::Get(h.family).palms[1]==117);
    for(const auto& rejected:{packet(4011),packet(4012,123),packet(4012,126,false),packet(4012,126,true,2)})
        assert(!Find(rejected.data(),unsigned(rejected.size()*4),draw,h,&rig));
    for(unsigned bytes=0;bytes<p.size()*4;bytes+=4)assert(!Find(p.data(),bytes,draw,h,&rig));
    p=packet();p.pop_back();GeometryCommand(p);RigPalette(p,108);HandCommand(p);Add(p,0);
    assert(!Find(p.data(),unsigned(p.size()*4),draw,h,&rig));
}
static void CheckArmory(){
    const Draw draw={21762,130725,22096,0};
    auto packet=[](unsigned vertices=4193,unsigned rows=120,bool previous=true,unsigned copies=1){
        auto p=Begin();GeometryCommand(p);RigPalette(p,rows,previous);
        for(unsigned i=0;i<copies;++i)Add(p,15,{0x84000000u|21762/3,22096,vertices,130725,0,0x00700001});
        Add(p,0);return p;
    };
    Hand h={};Rig rig={};auto p=packet();
    assert(Find(p.data(),unsigned(p.size()*4),draw,h,&rig));
    assert(h.family==HandArmFamily::Kind::Armory&&rig.hands.rows==120&&!rig.sleeve.count);
    const auto* profile=NextGenHandFamily::Get(h.family);
    assert(profile&&profile->geometry==0xC6FF578B96246D37ull&&profile->leftBones==20);
    assert(HandArmFamily::Get(h.family).palms[1]==111);
    for(const auto& rejected:{packet(4192),packet(4193,117),packet(4193,120,false),packet(4193,120,true,2)})
        assert(!Find(rejected.data(),unsigned(rejected.size()*4),draw,h,&rig));
    for(unsigned bytes=0;bytes<p.size()*4;bytes+=4)assert(!Find(p.data(),bytes,draw,h,&rig));
    p=packet();p.pop_back();GeometryCommand(p);RigPalette(p,108);HandCommand(p);Add(p,0);
    assert(!Find(p.data(),unsigned(p.size()*4),draw,h,&rig));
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
    CheckRig();CheckWatch();CheckRanger();CheckArmory();CheckOpening();CheckAnalog();
    std::puts("NextGen packet: both draw orders, paired rig palettes, identity, sections, bounds and ambiguity pass");
}
