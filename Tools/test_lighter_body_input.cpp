#include "../ThirdParty/3Dmigoto/DirectX11/LighterBodyInput.h"
#include <cassert>
#include <cstdio>
int main(){
 for(unsigned state=0;state<256;++state)
  assert(LighterVisual::AuxiliaryPresented(state)==(state>=1&&state<=7));
 // Real native holster sentinel, normal equipped/journal kinds, and every
 // one-field mismatch/transition. Unknown states must not become visible.
 assert(LighterVisual::EmptyPrimaryStowed(0xffff,0xff,0xffff,0xff));
 const unsigned kinds[]={0,1,2,3,4,0xfffe,0x10000};
 const unsigned states[]={0,1,5,0x25,0x26,0xfe,0x100};
 for(unsigned k:kinds){
  assert(!LighterVisual::EmptyPrimaryStowed(k,0xff,0xffff,0xff));
  assert(!LighterVisual::EmptyPrimaryStowed(0xffff,0xff,k,0xff));
 }
 for(unsigned s:states){
  assert(!LighterVisual::EmptyPrimaryStowed(0xffff,s,0xffff,0xff));
  assert(!LighterVisual::EmptyPrimaryStowed(0xffff,0xff,0xffff,s));
 }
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
 puts("PASS: 256 auxiliary states, 256 lighter grip/ownership/menu/journal checks and 29 empty-primary/transition checks");
}
