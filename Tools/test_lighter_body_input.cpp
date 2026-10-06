#include "../ThirdParty/3Dmigoto/DirectX11/LighterBodyInput.h"
#include <cassert>
#include <cstdio>
int main(){
 for(unsigned flags=0;flags<32;++flags){
  const bool allowed=flags&1,out=flags&2,journal=flags&4,touch=flags&8,body=flags&16;
  LighterVisual::Input s;
  const bool expected=allowed&&!journal&&((out&&body)||(!out&&touch));
  assert(s.Update(true,allowed,out,journal,touch,body)==expected);
  assert(s.owns==expected);
  assert(!s.Update(true,allowed,!out,journal,true,true));
  assert(s.owns==expected); // same held grip cannot trigger another action
  assert(!s.Update(false,allowed,out,journal,touch,body)&&!s.owns);
  assert(s.Update(true,allowed,out,journal,touch,body)==expected);
  assert(!s.Update(true,false,out,journal,touch,body)&&!s.owns);
  assert(!s.Update(true,true,out,false,true,true)); // no acquisition after resume until release
 }
 puts("PASS: 256 lighter grip/ownership/menu/journal checks");
}
