#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned checks, observed, forwarded, expectedId;
static void *expectedContext;
static const float *expectedMatrix;
static const void *expectedCursor;
static void Check(bool b) { ++checks; if (!b) { fprintf(stderr,"FAIL %u\n",checks); exit(1); } }
extern "C" unsigned char MetroTestUniformReturn;
extern "C" uint64_t TestMetroUniformBridge(void *, unsigned, const float *, const void *);
extern "C" void MetroNextGenTemporalObserver(void *context, unsigned id,
    const float *matrix, const void *cursor, const void *caller)
{
    ++observed;
    Check(context==expectedContext && id==expectedId && matrix==expectedMatrix);
    Check(cursor==expectedCursor);
    Check(caller==&MetroTestUniformReturn);
}
static uint64_t Forward(void *context, unsigned id, const float *matrix)
{
    ++forwarded;
    Check(context==expectedContext && id==expectedId && matrix==expectedMatrix);
    return 0xFEDC0000ull+id;
}
extern "C" { void *MetroNextGenUniformTrampoline=reinterpret_cast<void *>(&Forward); }
int main()
{
    alignas(16) float matrix[16] = {};
    expectedContext=matrix+4; expectedMatrix=matrix; expectedCursor=matrix+16;
    const unsigned ids[] = {0,60,61,62,63,255,0x13d};
    for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);++i) {
        expectedId=ids[i]; const unsigned before=observed;
        Check(TestMetroUniformBridge(expectedContext,expectedId,matrix,expectedCursor)==0xFEDC0000ull+expectedId);
        Check(forwarded==i+1);
        Check(observed-before==((expectedId&255)==61?1u:0u));
    }
    printf("PASS: %u x64 uniform-bridge ABI checks\n",checks);
}
