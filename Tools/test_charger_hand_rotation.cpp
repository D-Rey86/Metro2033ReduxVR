#include <cstdio>
#include <initializer_list>
#include <cmath>
#include "../ThirdParty/3Dmigoto/DirectX11/LateVisibleChargerRightPalm.h"
void mm(const float*a,const float*b,float*c){for(int r=0;r<3;r++)for(int k=0;k<3;k++){c[r*3+k]=0;for(int j=0;j<3;j++)c[r*3+k]+=a[r*3+j]*b[j*3+k];}}
void mv(const float*a,const float*b,float*c){for(int r=0;r<3;r++)c[r]=a[r*3]*b[0]+a[r*3+1]*b[1]+a[r*3+2]*b[2];}
void rot(int axis,float x,float*m){for(int i=0;i<9;i++)m[i]=(i%4==0);int a=(axis+1)%3,b=(axis+2)%3;m[a*3+a]=m[b*3+b]=cosf(x);m[a*3+b]=-sinf(x);m[b*3+a]=sinf(x);}
int main(){float f[1040]={};
f[973]=0.200000003f;
f[974]=-0.05000000075f;
f[975]=0.400000006f;
f[976]=0.1099999994f;
f[977]=-0.2184700072f;
f[978]=-0.4021300077f;
f[979]=1.0f;
f[980]=1.0f;
f[981]=0.0f;
f[982]=0.0f;
f[983]=0.0f;
f[984]=0.0f;
f[985]=1.0f;
f[986]=0.0f;
f[987]=-0.01500034332f;
f[988]=0.0f;
f[989]=0.0f;
f[990]=1.0f;
f[991]=0.05000305176f;
float palm[3]={.18946608f,-.17917777f,.58904850f};float old[3]={.21282630f,-.06344394f,.19065954f};float native[9]={f[980],f[981],f[982],f[984],f[985],f[986],f[988],f[989],f[990]};float np[3];mv(native,old,np);
float a0[9];rot(0,-.058f,a0);float delta[3],rd[3];for(int i=0;i<3;i++)delta[i]=palm[i]-old[i];mv(a0,delta,rd);
float maxerr=0;unsigned cases=0;
for(float scale:{.5f,1.f,1.5f,2.f})for(int cam=0;cam<4;cam++)for(int axis=0;axis<3;axis++)for(int n=-30;n<=30;n++)for(int cal=0;cal<3;cal++){
float inv[9],physical[9],base[9],local[9],final[9],target[3],lever[3],expected[3],temp[3],out[3];rot(1,cam*.6f,inv);rot(axis,n*.1f,physical);mm(inv,physical,base);if(cal==0)for(int i=0;i<9;i++)local[i]=a0[i];else rot(cal,cal*.7f,local);mm(base,local,final);
for(int i=0;i<3;i++){lever[i]=(1-scale)*np[i];temp[i]=f[973+i]+f[976+i];}mv(inv,temp,target);mv(base,lever,temp);for(int i=0;i<3;i++)target[i]+=temp[i];
AnchorLateChargerPalm(inv,base,final,native,scale,old,palm,target);
mv(final,delta,out);for(int i=0;i<3;i++)out[i]=target[i]+scale*out[i];
for(int i=0;i<3;i++)temp[i]=f[973+i]+f[976+i]+lever[i]+scale*rd[i];mv(inv,temp,expected);
for(int i=0;i<3;i++){float e=fabsf(out[i]-expected[i]);if(e>maxerr)maxerr=e;if(e>2e-6f)return 3;}cases++;
}printf("PASS %u physical/calibration rotation, scale and camera cases, max error %.9g metres\n",cases,maxerr);}
