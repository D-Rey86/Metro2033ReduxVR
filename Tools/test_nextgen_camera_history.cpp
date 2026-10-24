#include "../ThirdParty/3Dmigoto/DirectX11/NextGenCameraHistory.h"
#include <stdio.h>
#include <stdlib.h>
using namespace NextGenCameraHistory;
static History history;
static unsigned checks;
static void Check(bool b) { ++checks; if (!b) { fprintf(stderr,"FAIL %u\n",checks); exit(1); } }
int main()
{
    float native[40] = {};
    native[0]=native[5]=native[10]=native[12]=native[17]=native[22]=1;
    native[24]=1; native[29]=1.8f; native[34]=native[38]=1; native[35]=-.1f;
    Eye a[2] = {}, b[2] = {};
    a[0].viewAndInverse[3]=-.032f; a[1].viewAndInverse[3]=.032f;
    b[0].viewAndInverse[3]=.2f; b[1].viewAndInverse[3]=.264f;
    history.Store(1,10,100,native,a);
    history.Store(1,11,101,native,b);
    Check(history.Find(1,10,101,native)->eyes[0].viewAndInverse[3]==-.032f);
    Check(history.Find(1,11,101,native)->eyes[1].viewAndInverse[3]==.264f);
    native[26]=.000135f; native[30]=-.000001f;
    Check(history.Find(1,10,101,native)!=NULL); // jitter comes from the native previous command
    Check(history.Find(1,12,101,native)==NULL); // equal picture, unrecorded identity
    Check(history.Find(1,10,102,native)==NULL); // stale render frame
    Check(history.Find(2,10,101,native)==NULL);
    float different[40];memcpy(different,native,sizeof(native));different[29]=2.1f;
    Check(history.Find(1,10,101,different)==NULL); // distinct zoom/clip family
    history.Store(1,10,100,native,b);
    Check(history.Find(1,10,101,native)==NULL); // conflicting same-generation VR endpoint
    history.Store(2,20,102,native,a);
    Check(history.Find(1,11,102,native)==NULL);
    Check(history.Find(2,20,103,native)!=NULL);
    history.Store(2,20,103,native,a);
    Check(history.Find(2,20,103,native)==NULL); // reused generation across frames
    for(unsigned i=0;i<65;++i)history.Store(2,100+i,104,native,a);
    Check(history.Find(2,100,105,native)==NULL); // bounded ring eviction
    Check(history.Find(2,164,105,native)!=NULL);
    native[0]=NAN;
    Check(history.Find(2,164,105,native)==NULL);
    printf("PASS: %u exact-generation camera-history checks\n", checks);
}
