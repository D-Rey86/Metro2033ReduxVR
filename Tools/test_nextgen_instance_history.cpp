#include "../ThirdParty/3Dmigoto/DirectX11/NextGenInstanceHistory.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace NextGenInstanceHistory;
    History h;
    Payload native = {};
    for (unsigned i=0;i<12;++i) native.current[i] = float(i);
    native.metadata[0]=0x7fc00001; native.metadata[3]=0xffffffff;
    float desired[12]; for(unsigned i=0;i<12;++i) desired[i]=float(i+100);
    auto a=h.Submit(native,desired,10,1);
    assert(!std::memcmp(&a,&native,sizeof(a))); // Cold frame was native.
    std::memcpy(native.previous,native.current,48); native.current[3]+=1;
    auto b=h.Submit(native,desired,11,1);
    assert(!std::memcmp(b.current,desired,48));
    assert(!std::memcmp(b.previous,a.current,48));
    assert(!std::memcmp(b.metadata,native.metadata,16));
    auto duplicate=h.Submit(native,desired,11,1);
    assert(!std::memcmp(&duplicate,&b,sizeof(b)));
    std::memcpy(native.previous,native.current,48); native.current[3]+=1;
    auto c=h.Submit(native,nullptr,12,1); // Tracking loss retains actual previous.
    assert(!std::memcmp(c.current,native.current,48));
    assert(!std::memcmp(c.previous,b.current,48));
    std::memcpy(native.previous,native.current,48); native.current[3]+=1;
    auto gap=h.Submit(native,desired,14,1);
    assert(!std::memcmp(&gap,&native,sizeof(native)));
    auto epoch=h.Submit(native,desired,15,2);
    assert(!std::memcmp(&epoch,&native,sizeof(native)));
    native.previous[2]+=1;
    auto mismatch=h.Submit(native,desired,16,2);
    assert(!std::memcmp(&mismatch,&native,sizeof(native)));
    native.current[7]+=1;
    auto ambiguous=h.Submit(native,desired,16,2);
    assert(!std::memcmp(&ambiguous,&native,sizeof(native))&&!h.valid);
    auto zero=h.Submit(native,desired,17,0);
    assert(!h.valid&&!std::memcmp(&zero,&native,sizeof(native)));
    std::puts("NextGen instance history: actual submitted rows, native fallback, gaps, epochs and ambiguity pass");
}
