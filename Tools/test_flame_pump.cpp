#define _CRT_SECURE_NO_WARNINGS
#include "../ThirdParty/3Dmigoto/DirectX11/FlamePumpGeometry.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <cstring>
static unsigned checks=0;
static void check(bool v){++checks;if(!v){std::fprintf(stderr,"Flame check %u failed\n",checks);std::exit(1);}}
int main(int argc,char**argv){using namespace FlamePump;using namespace NativeVisualReplay;
 for(unsigned i=0;i<=100;++i){float m[12],inverse[12],identity[12],piston[12],link[12];const float a=MaximumAngle*i/100;
  Lever(a,m);check(MountInverse(m,inverse));MountMultiply(m,inverse,identity);Coupled(a,piston,link);
  for(unsigned r=0;r<3;++r){check(std::abs(m[r*4]*Hinge()[0]+m[r*4+1]*Hinge()[1]+m[r*4+2]*Hinge()[2]+m[r*4+3]-Hinge()[r])<1e-6f);
   for(unsigned c=0;c<4;++c)check(std::abs(identity[r*4+c]-(r==c?1.f:0.f))<1e-5f);}
  check(MountInverse(link,inverse));MountMultiply(link,inverse,identity);for(unsigned k=0;k<12;++k)check(std::abs(identity[k]-((k==0||k==5||k==10)?1.f:0.f))<1e-5f);
  // At every angle, the actual fat horizontal grip remains the same material
  // point. Thin support/receiver space does not acquire it.
  float grip[12]={1,0,0,.10858f,0,1,0,.06042f,0,0,1,.08423f},moved[12],relative[12];MountMultiply(m,grip,moved);check(MountInverse(m,inverse));MountMultiply(inverse,moved,relative);check(Touches(relative,{.005f,.005f,.005f}));
 }
 float box[12]={1,0,0,.10858f,0,1,0,.06042f,0,0,1,.08423f};check(Touches(box,{.005f,.005f,.005f}));box[3]=0;check(!Touches(box,{.005f,.005f,.005f}));
 PneumaticPump::Stroke s;s.Update(false,true,true,0,MaximumAngle);s.Update(true,true,true,.2f,MaximumAngle);check(s.held);
 check(!s.Update(true,true,true,.2f+MaximumAngle*.5f,MaximumAngle));check(!s.Update(true,true,true,.2f,MaximumAngle));
 check(!s.Update(true,true,true,.2f+MaximumAngle,MaximumAngle));check(s.Update(true,true,true,.2f,MaximumAngle));check(!s.Update(true,true,true,.2f,MaximumAngle));
 s.Update(true,true,true,.2f+MaximumAngle,MaximumAngle);s.Update(false,true,true,.2f,MaximumAngle);check(!s.held&&!s.opened);
 s.Update(true,false,true,0,MaximumAngle);check(!s.held);s.Update(true,true,true,0,MaximumAngle);check(!s.held);
 s.Update(false,true,true,0,MaximumAngle);s.Update(true,true,true,0,MaximumAngle);s.Update(true,true,true,std::numeric_limits<float>::quiet_NaN(),MaximumAngle);check(!s.held);
 check(Body(40740,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull));check(!Body(40740,0,0));check(Fuel(2472,0x867655DE4399E1DBull,0xC2E68980CB8BB8E1ull));check(!Fuel(40740,0,0));
 check(Rigid(7806,0x65C62A5148831C58ull,0x6597099FD3B895DBull));check(Rigid(1236,0x93EF04911A6F1F6Dull,0xAE44CA1E2081CDAEull));check(!Rigid(1236,0,0));
 if(argc>1){auto*file=std::fopen(argv[1],"rb");check(file!=nullptr);unsigned rows=0;check(std::fread(&rows,4,1,file)==1&&rows>0&&rows<10000);
  for(unsigned row=0;row<rows;++row){unsigned n=0;float live[12],rest[12],palette[304],original[304];check(std::fread(&n,4,1,file)==1);check(n==40740||n==2472);
   check(std::fread(live,4,12,file)==12);check(std::fread(rest,4,12,file)==12);const unsigned count=4+(n==40740?9:25)*12;check(std::fread(palette,4,count,file)==count);memcpy(original,palette,count*4);
   for(unsigned step=0;step<=10;++step){memcpy(palette,original,count*4);const float a=MaximumAngle*step/10;check(Patch(n,palette,count,live,rest,a));check(!std::memcmp(palette,original,16));
    float inverse[12],delta[12],expected[12];check(MountInverse(live,inverse));MountMultiply(rest,inverse,delta);
    for(unsigned bone=0;bone<(n==40740?9u:25u);++bone){if(n==40740&&bone>=1&&bone<=3)continue;MountMultiply(delta,original+4+bone*12,expected);
     for(unsigned k=0;k<12;++k)check(std::abs(palette[4+bone*12+k]-expected[k])<1e-6f);}
    float parent[12]={0,-1,0,6,1,0,0,-3,0,0,1,11},component[12],pinned[12];MountMultiply(parent,live,component);check(PinRigid(component,live,rest,pinned));MountMultiply(parent,rest,expected);
    for(unsigned k=0;k<12;++k)check(std::abs(pinned[k]-expected[k])<.00001f);
   }
  }check(std::fgetc(file)==EOF);std::fclose(file);
 }
 std::printf("PASS %u Flame pump mechanism/ownership checks\n",checks);
}
