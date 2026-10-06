#include "../ThirdParty/3Dmigoto/DirectX11/ChargerContactTrace.h"
#include <cassert>
#include <cstdio>
int main() {
    ChargerContactTrace::Gate gate;
    assert(!gate.Pending(0));assert(gate.Take(0)==0);
    assert(gate.Begin(100)==1);assert(gate.Pending(100));
    assert(gate.Take(99)==0);assert(gate.Take(101)==0);
    assert(gate.Take(100)==1);assert(gate.Take(100)==0);
    assert(gate.Begin(102)==2);assert(gate.Begin(103)==3);
    assert(!gate.Pending(102));assert(gate.Take(102)==0);assert(gate.Take(103)==3);
    for(unsigned n=4;n<=8;++n){assert(gate.Begin(n+100)==n);assert(gate.Take(n+100)==n);}
    assert(gate.Begin(200)==0);assert(!gate.Pending(200));assert(gate.Take(200)==0);
    std::puts("PASS bounded same-frame charger contact receipt gate");
}
