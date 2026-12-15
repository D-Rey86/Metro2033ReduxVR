#include "../ThirdParty/3Dmigoto/DirectX11/NativeBackpackObjective.h"
#include <cassert>

int main() {
    using namespace BackpackAmmo;
    using NativeBackpackObjective::ReadReserves;
    // The book follows its current hand. A held trigger, a modifier
    // chord, or a transfer between hands cannot turn the page.
    PageTurn turn;
    assert(!turn.Update(-1, 1, false));
    assert(!turn.Update(0, 1, false));
    assert(!turn.Update(0, 0, false));
    assert(!turn.Update(0, .6f, false));
    assert(!turn.Update(0, .4f, false));
    assert(turn.Update(0, 0, false));
    assert(turn.Update(0, 0, false));
    assert(turn.Update(0, 1, false));
    assert(turn.Update(0, 1, true));
    assert(turn.Update(0, 0, false));
    assert(turn.Update(1, 1, false));
    assert(turn.Update(1, 0, false));
    assert(turn.Update(1, 1, false));
    assert(!turn.Update(1, 0, false));
    assert(!turn.Update(1, 1, false));
    assert(turn.Update(1, 0, false));
    // A pending press cannot finish after stow, pause or handoff.
    assert(turn.Update(1, 1, false));
    assert(turn.Update(-1, 0, false));
    assert(turn.Update(0, 1, false));
    assert(turn.Update(0, 0, false));
    assert(turn.Update(0, 1, false));
    turn.Release();
    assert(turn.Update(0, 0, false));
    assert(turn.Update(0, 1, false));
    assert(!turn.Update(0, 0, false));
    assert(!turn.Update(-1, 0, false));
    assert(!turn.Update(1, 0, false));
    assert(!PageTurn{}.ammo);

    Reserves empty;
    assert(!empty.Lines() && empty.active == total);
    Reserves all;
    for (unsigned i = 0; i < total; ++i) {
        for (unsigned j = 0; j < i; ++j) assert(pools[i].section != pools[j].section);
        all.Record(pools[i].section, i + 1, false);
    }
    assert(all.Lines() == (total+1)/2);
    empty.Record(0x1234, 99, true);
    empty.Record(0xe8690f4b, 0, false);
    empty.Record(0x172a1e1e, 0xffffffff, false);
    assert(empty == Reserves{});

    // Synthetic Legacy inventory. Reserve counts differ from loaded ammo.
    static BYTE image[0xac0000], equipment[0x700], gun[0xb00], stock[5][0x600];
    unsigned sections[][2] = {{0,0xbc62ab9b},{0,0x4c6bd212},{0,0xf2c05bb2},
                               {0,0x172a1e1e},{0,0xe8690f4b}};
    unsigned amounts[] = {270,75,54,69,0};
    const BYTE* items[6]{};
    for (int i=0; i<5; ++i) {
        auto data=stock[i];
        auto entry=data+0x430;
        *reinterpret_cast<BYTE**>(entry)=image+(i==4?0xa0fa80:0xa0e420);
        *reinterpret_cast<BYTE**>(data)=image+(i==4?0xa0eb60:0xa0d4e0);
        *reinterpret_cast<unsigned**>(data+0x1b8)=sections[i];
        *reinterpret_cast<unsigned*>(i==4?entry+0x18c:data+0x4f4)=amounts[i];
        items[i]=entry;
    }
    items[5]=items[0]; // shared stock appears only once
    *reinterpret_cast<const BYTE***>(equipment+0xf0)=items;
    *reinterpret_cast<WORD*>(equipment+0xfa)=6;
    *reinterpret_cast<WORD*>(equipment+0x6a0)=3;
    *reinterpret_cast<WORD*>(equipment+0x100+2*0x1e0)=1;
    *reinterpret_cast<BYTE**>(equipment+0x38+2*8)=gun+0x430;
    gun[0x430+0xaa]=2;
    *reinterpret_cast<BYTE**>(gun)=image+0xa4ff50;
    *reinterpret_cast<unsigned*>(gun+0x448)=5;
    auto active=stock[0]+0xa0;
    *reinterpret_cast<BYTE***>(gun+0xa50)=&active;
    auto a=ReadReserves(image,equipment);
    assert(a.active==0 && a.Lines()==2 && a.rounds[0]==270 && a.rounds[1]==75);
    assert(a.rounds[2]==54 && a.rounds[3]==69 && !a.Shows(4));
    assert(a==ReadReserves(image,equipment));
    active=stock[1]+0xa0;
    auto b=ReadReserves(image,equipment);
    assert(b.active==1 && !(a==b));
    *reinterpret_cast<unsigned*>(stock[1]+0x4f4)=0;
    auto c=ReadReserves(image,equipment);
    assert(c.Shows(1) && c.rounds[1]==0 && !(c==b));
    *reinterpret_cast<BYTE**>(gun)=image+0xa67ec0;
    auto arrows=ReadReserves(image,equipment);
    assert(arrows.active==4 && arrows.Shows(4) && arrows.Lines()==3);
    *reinterpret_cast<unsigned*>(stock[4]+0x430+0x18c)=15;
    *reinterpret_cast<WORD*>(equipment+0x6a0)=0;
    auto stowed=ReadReserves(image,equipment);
    assert(stowed.active==total && stowed.rounds[4]==15);
    *reinterpret_cast<BYTE**>(stock[0])=nullptr;
    assert(!ReadReserves(image,equipment).Shows(0));
    *reinterpret_cast<WORD*>(equipment+0xfa)=129;
    assert(ReadReserves(image,equipment)==Reserves{});
}
