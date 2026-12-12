#include "../ThirdParty/3Dmigoto/DirectX11/WorldCollisionNative.h"
#include <array>
#include <vector>
#include <cassert>
#include <cstdio>
using namespace WeaponCollisionGeometry;
static Catalogue catalogue;
template<class T,std::size_t N>static void Put(std::array<unsigned char,N>& b,unsigned offset,T value){assert(offset+sizeof(value)<=N);std::memcpy(b.data()+offset,&value,sizeof(value));}
static void Append(std::vector<unsigned char>& b,const void* p,std::size_t n){const auto* s=static_cast<const unsigned char*>(p);b.insert(b.end(),s,s+n);}
static void AssetBytes(std::vector<unsigned char>& b,const char* name,const Influence* bones,unsigned count){
    char label[NameBytes]={};strcpy_s(label,name);unsigned char sha[32]={};Append(b,label,sizeof(label));Append(b,sha,sizeof(sha));Append(b,&count,4);
    for(unsigned i=0;i<count;++i){Append(b,&bones[i].bone,4);Append(b,&bones[i].low,12);Append(b,&bones[i].high,12);}
    Append(b,&count,4);for(unsigned i=0;i<count;++i){Pattern p={{static_cast<std::uint8_t>(bones[i].bone),0,0,0},{255,0,0,0}};Append(b,&p,sizeof(p));}
    const unsigned edges=0;Append(b,&edges,4);
}
struct Model {
    std::array<unsigned char,0x120> hud{};std::array<unsigned char,0x100> resource{};
    std::array<unsigned char,0x30> visual{};std::array<unsigned char,0x100> token{};
    std::array<const void*,16> hudTable{},modelTable{},resourceTable{};
    std::array<const void*,2> model{};const void* reference=nullptr;float skin[52*36]={};
    void Init(const unsigned char* game,const void* owner,const char* name,unsigned bones,float y){
        hudTable[3]=game+0x26a140;modelTable[1]=game+0xb6270;resourceTable[8]=game+0x77b730;
        model[0]=modelTable.data();model[1]=resource.data();reference=model.data();
        Put(hud,0,static_cast<const void*>(hudTable.data()));Put(hud,8,static_cast<const void*>(&reference));Put(hud,0x110,static_cast<const unsigned char*>(owner)+8);
        Put(resource,0,static_cast<const void*>(resourceTable.data()));Put(resource,0x40,static_cast<const void*>(visual.data()));Put(resource,0x50,static_cast<const float*>(skin));
        resource[0x89]=static_cast<unsigned char>(bones);Put(visual,0x10,static_cast<const void*>(token.data()));strcpy_s(reinterpret_cast<char*>(token.data()+0x14),token.size()-0x14,name);
        const std::uint32_t visible[4]={~0u,~0u,~0u,~0u};std::memcpy(resource.data()+0x10,visible,sizeof(visible));
        const float world[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,y,0,1};std::memcpy(hud.data()+0x80,world,sizeof(world));
        for(unsigned i=0;i<bones;++i){const auto m=HandFingerPose::Identity();std::memcpy(skin+i*36+12,m.m,48);}
    }
};
int main(){
    std::vector<unsigned char> bytes;Append(bytes,"MWCOLL3\0",8);unsigned v=3,n=2;Append(bytes,&v,4);Append(bytes,&n,4);
    const Influence rootBones[]={{0,{-.1f,-.01f,-.1f},{.1f,.01f,.4f}},{47,{-.01f,-.2f,0},{.01f,0,.1f}},{51,{.02f,.02f,.05f},{.03f,.03f,.08f}}};
    const Influence shell[]={{0,{-.02f,-.2f,0},{.02f,0,.1f}}};
    AssetBytes(bytes,"reload/root",rootBones,3);AssetBytes(bytes,"reload/shell",shell,1);const auto seal=Hash(bytes.data(),bytes.size());Append(bytes,&seal,8);assert(catalogue.Decode(bytes.data(),bytes.size()));
    const auto* game=reinterpret_cast<const unsigned char*>(0x140000000ull);
    std::array<unsigned char,0xc00> player{},weapon{};std::array<unsigned char,0x700> equipment{};std::array<unsigned char,0x500> attachment{};
    std::array<const void*,0x60> equipmentTable{},itemTable{};equipmentTable[0xc8/8]=game+0x4f70d0;itemTable[0x2b0/8]=game+0x1ce8c0;
    Put(player,0xb70,equipment.data());Put(equipment,0,equipmentTable.data());Put(equipment,0xe8,1u);Put(equipment,0x6a0,static_cast<unsigned short>(1));Put(equipment,0x100,static_cast<unsigned short>(1));
    Put(equipment,0x48,weapon.data()+0x430);Put(weapon,0x430,itemTable.data());weapon[0x4da]=2;
    Model root,mag;root.Init(game,weapon.data(),"reload/root",52,0);mag.Init(game,attachment.data(),"reload/shell",1,-.4f);
    root.skin[47*36+12+7]=-.5f;Put(attachment,0x4f8,mag.hud.data());const void* attachments[]={attachment.data()};Put(weapon,0xb78,attachments);Put(weapon,0xb80,static_cast<unsigned short>(1));Put(weapon,0xb82,static_cast<unsigned short>(1));
    WorldCollisionNative::Context context;context.game=game;context.player=player.data();WorldCollisionNative::GunBinding cache;
    const auto view=HandFingerPose::Identity();WorldContact::Vec low,high;
    assert(WorldCollisionNative::BindGun(context,catalogue,root.hud.data(),&view,cache,low,high));assert(std::abs(low.y+.7f)<.000001f);const auto identity=cache.identity;
    std::array<unsigned char,16> original;std::memcpy(original.data(),root.resource.data()+0x10,16);
    const std::uint32_t excluded[]={0xfffffffcu,0x0003ffffu,0,0};
    assert(WorldCollisionNative::BindGun(context,catalogue,root.hud.data(),&view,cache,low,high,nullptr,excluded));assert(std::abs(low.y+.6f)<.000001f);
    assert(WorldCollisionNative::BindGun(context,catalogue,root.hud.data(),&view,cache,low,high,mag.hud.data(),excluded));assert(std::abs(low.y+.01f)<.000001f&&high.y==.03f);
    assert(cache.identity==identity);assert(!std::memcmp(original.data(),root.resource.data()+0x10,16));
    assert(WorldCollisionNative::BindGun(context,catalogue,root.hud.data(),&view,cache,low,high));assert(std::abs(low.y+.7f)<.000001f&&cache.identity==identity);
    low={17,18,19};high={20,21,22};
    Put(weapon,0xb82,static_cast<unsigned short>(0));
    assert(WorldCollisionNative::BindGun(context,catalogue,root.hud.data(),nullptr,cache,low,high));
    assert(cache.identity!=identity && low.y==18 && high.y==21);
    Put(weapon,0xb82,static_cast<unsigned short>(1));
    assert(WorldCollisionNative::BindGun(context,catalogue,root.hud.data(),nullptr,cache,low,high));
    assert(cache.identity==identity && low.y==18 && high.y==21);
    std::puts("PASS: magazine subtree/attachment exclusion, fixed receiver/bolt, stable binding identity and unchanged native visibility");
}
