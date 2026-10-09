#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cctype>
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayout.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabGeometry.h"
bool IsEquipmentCalibrationActive();
static float TrackingWorldScale(){return 1;}
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayoutStorage.inl"
using namespace EquipmentLayout;
using namespace NativeVisualReplay;
static unsigned checks=0;
static void same(const float* a,const float* b,unsigned n=12){for(unsigned i=0;i<n;++i){assert(std::abs(a[i]-b[i])<.00002f);++checks;}}
static EquipmentBody::Frame body(float angle=0){return {{.3f,1.6f,-.1f},std::cos(angle),std::sin(angle),17,true};}
static void controller(float a,float b,float m[12]){
    const float x[12]={1,0,0,.25f,0,std::cos(b),-std::sin(b),1.25f,0,std::sin(b),std::cos(b),-.3f};
    const float y[12]={std::cos(a),0,std::sin(a),0,0,1,0,0,-std::sin(a),0,std::cos(a),0};
    MountMultiply(y,x,m);
}
int main(int argc,char** argv){
    Layout saved,preview;
    // Independent recorded calibration is the authority for embedded defaults.
    assert(argc==2);FILE* recorded=nullptr;assert(!fopen_s(&recorded,argv[1],"r")&&recorded);
    unsigned version=0;assert(fscanf_s(recorded,"METRO_BODY_LAYOUT %u",&version)==1&&version==1);
    for(unsigned i=0;i<LegacyCount;++i){unsigned id=~0u;float expected[12];
        assert(fscanf_s(recorded," %u",&id)==1&&id==i);
        for(unsigned j=0;j<12;++j)assert(fscanf_s(recorded," %f",&expected[j])==1);
        assert(!memcmp(saved.mounts[i],expected,sizeof(expected))&&ValidMount(saved.mounts[i]));
    }
    fclose(recorded);
    auto missing=LoadEquipmentLayout();same(saved.mounts[0],missing.mounts[0],Count*12);
    // Legacy five-item layouts keep their exact poses and add the four old anchors.
    assert(CopyFileA(argv[1],"vr_equipment_layout.txt",FALSE));
    auto legacy=LoadEquipmentLayout();same(saved.mounts[0],legacy.mounts[0],Count*12);
    FILE* migration=nullptr;assert(!fopen_s(&migration,"vr_throwable_layout.txt","w"));
    fputs("METRO_THROWABLE_LAYOUT 1\n0 -.3 -.4 .2\n1 .2 -.3 .1\n2 .3 -.2 .2\n3 .4 -.3 .3\n",migration);fclose(migration);
    legacy=LoadEquipmentLayout();same(saved.mounts[0],legacy.mounts[0],LegacyCount*12);
    assert(legacy.mounts[Knife][3]==-.3f&&legacy.mounts[Incendiary][11]==.3f);
    assert(SaveEquipmentLayout(saved)); // v2 takes precedence over the legacy override
    auto unified=LoadEquipmentLayout();same(saved.mounts[0],unified.mounts[0],Count*12);
    assert(DeleteFileA("vr_equipment_layout.txt"));
    legacy=LoadEquipmentLayout();assert(legacy.mounts[Knife][3]==-.3f);
    assert(DeleteFileA("vr_throwable_layout.txt"));
    preview.mounts[0][3]+=.1f;preview.Reset();same(saved.mounts[0],preview.mounts[0],Count*12);
    for(unsigned k=0;k<100;++k){const auto f=body(k*.071f);
        for(unsigned i=0;i<Count;++i){float original[12],pose[12];
            float frame[12];assert(f.ItemTransform({},frame)&&Pose(saved,i,f,Anchor(i),pose));
            MountMultiply(frame,saved.mounts[i],original);same(original,pose);
        }
        // Pick preserving exact offset; arbitrary two-axis rotation + movement.
        float start[12],moved[12];controller(k*.04f,k*.035f,start);controller(k*.04f+.4f,k*.035f-.8f,moved);
        moved[3]+=.15f;moved[7]-=.1f;
        for(unsigned i=0;i<Count;++i){Drag drag;Layout test;
            assert(!drag.Update(false,true,-1,f,start,test,preview));
            assert(!drag.Update(true,true,i,f,start,test,preview)&&drag.Item()==int(i));
            same(test.mounts[i],preview.mounts[i]);
            assert(!drag.Update(false,true,-1,f,moved,test,preview));
            // Moving the inferred torso changes local coordinates, never held tracking pose.
            auto turned=body(k*.071f+.7f);turned.origin.x+=.2f;
            assert(drag.Update(true,true,-1,turned,moved,test,preview)&&drag.Item()==-1);
            float original[12],inv[12],offset[12],expected[12],actual[12];
            Pose(test,i,f,Anchor(i),original);MountInverse(start,inv);MountMultiply(inv,original,offset);
            MountMultiply(moved,offset,expected);Pose(preview,i,turned,Anchor(i),actual);same(expected,actual);
            for(unsigned j=0;j<Count;++j)if(i!=j)same(test.mounts[j],preview.mounts[j]);
            // Same held press cannot immediately acquire again.
            assert(!drag.Update(true,true,i,turned,moved,preview,test)&&drag.Item()==-1);
        }
    }
    const auto f=body();float c[12];controller(0,0,c);
    float wrapped[12],direct[12];assert(EquipmentMount(Filter,f,Anchor(Filter),wrapped));
    assert(Pose(saved,Filter,f,Anchor(Filter),direct));same(wrapped,direct);
    Drag drag;
    assert(!drag.Update(true,true,Filter,f,c,saved,preview)&&drag.Item()==-1); // needs release
    drag.Update(false,true,-1,f,c,saved,preview);drag.Update(true,true,Filter,f,c,saved,preview);
    auto changed=f;changed.epoch++;
    assert(!drag.Update(false,true,-1,changed,c,saved,preview)&&drag.Item()==-1);same(saved.mounts[Filter],preview.mounts[Filter]);
    drag.Update(false,true,-1,f,c,saved,preview);drag.Update(true,true,Syringes,f,c,saved,preview);
    assert(!drag.Update(false,false,-1,f,c,saved,preview)&&drag.Item()==-1);same(saved.mounts[Syringes],preview.mounts[Syringes]);
    for(unsigned i=Knife;i<Count;++i){
        Drag interrupted;
        interrupted.Update(false,true,-1,f,c,saved,preview);
        interrupted.Update(true,true,i,f,c,saved,preview);
        assert(interrupted.Item()==int(i));
        assert(!interrupted.Update(false,true,-1,changed,c,saved,preview)&&interrupted.Item()==-1);
        same(saved.mounts[0],preview.mounts[0],Count*12);
        interrupted.Update(false,true,-1,f,c,saved,preview);
        interrupted.Update(true,true,i,f,c,saved,preview);
        assert(!interrupted.Update(false,false,-1,f,c,saved,preview)&&interrupted.Item()==-1);
        same(saved.mounts[0],preview.mounts[0],Count*12);
    }
    // Rotating the syringe row rotates its spacing, while all five retain size.
    const float row[12]={0,-1,0,.2f,1,0,0,-.3f,0,0,1,.15f};memcpy(saved.mounts[Syringes],row,sizeof(row));
    float first[12],last[12];const auto a=Anchor(Syringes);
    Pose(saved,Syringes,f,a,first);Pose(saved,Syringes,f,{a.x+.14f,a.y,a.z},last);
    assert(std::abs(last[3]-first[3])<1e-6f&&std::abs(last[7]-first[7]-.14f)<1e-6f);
    assert(ValidMount(row));float bad[12];memcpy(bad,row,sizeof(bad));bad[0]=.5f;assert(!ValidMount(bad));
    memcpy(bad,row,sizeof(bad));bad[10]=-1;assert(!ValidMount(bad));
    memcpy(bad,row,sizeof(bad));bad[3]=3;assert(!ValidMount(bad));
    // Real atomic persistence, reload, last-save backup and malformed-file rejection.
    assert(GetFileAttributesA("vr_equipment_layout.txt")==INVALID_FILE_ATTRIBUTES);
    for(unsigned i=Knife;i<Count;++i){controller(.2f*float(i),.1f*float(i),saved.mounts[i]);assert(ValidMount(saved.mounts[i]));}
    assert(SaveEquipmentLayout(saved));auto loaded=LoadEquipmentLayout();same(saved.mounts[0],loaded.mounts[0],Count*12);
    preview=saved;preview.mounts[Lighter][3]+=.05f;assert(SaveEquipmentLayout(preview));
    assert(GetFileAttributesA("vr_equipment_layout.bak")!=INVALID_FILE_ATTRIBUTES);
    loaded=LoadEquipmentLayout();same(preview.mounts[0],loaded.mounts[0],Count*12);
    auto invalid=preview;invalid.mounts[Knife][0]=2;
    assert(!SaveEquipmentLayout(invalid));loaded=LoadEquipmentLayout();same(preview.mounts[0],loaded.mounts[0],Count*12);
    FILE* header=nullptr;assert(!fopen_s(&header,"vr_equipment_layout.txt","r"));
    assert(fscanf_s(header,"METRO_BODY_LAYOUT %u",&version)==1&&version==2);fclose(header);
    FILE* file=nullptr;fopen_s(&file,"vr_equipment_layout.txt","w");assert(file);fputs("METRO_BODY_LAYOUT 1\n0 nan",file);fclose(file);
    loaded=LoadEquipmentLayout();Layout defaults;same(defaults.mounts[0],loaded.mounts[0],Count*12);
    fopen_s(&file,"vr_equipment_layout.txt","w");assert(file);fputs("METRO_BODY_LAYOUT 2\n",file);
    for(unsigned i=0;i<Count-1;++i){fprintf(file,"%u",i);for(float v:defaults.mounts[i])fprintf(file," %.9g",v);fputs("\n",file);}fclose(file);
    loaded=LoadEquipmentLayout();same(defaults.mounts[0],loaded.mounts[0],Count*12);
    static_assert(sizeof(EquipmentGrab::Settings)==5*3*sizeof(float),"Existing grab layout must remain five items");
    EquipmentGrab::Settings sizes;sizes.scale[2][0]=1.75f;sizes.scale[3][2]=.5f;
    assert(SaveEquipmentGrabSettings(sizes));auto loadedSizes=LoadEquipmentGrabSettings();
    assert(!memcmp(&sizes,&loadedSizes,sizeof(sizes)));
    sizes.scale[4][1]=2.f;assert(SaveEquipmentGrabSettings(sizes));
    assert(GetFileAttributesA("vr_equipment_grab_sizes.bak")!=INVALID_FILE_ATTRIBUTES);
    fopen_s(&file,"vr_equipment_grab_sizes.txt","w");assert(file);fputs("METRO_GRAB_SIZES 1\n0 nan 1 1",file);fclose(file);
    loadedSizes=LoadEquipmentGrabSettings();EquipmentGrab::Settings defaultSizes;assert(!memcmp(&loadedSizes,&defaultSizes,sizeof(defaultSizes)));
    printf("PASS: %u component comparisons; rigid drag, torso change, ownership, cancellation, row rotation, atomic save/reload/backup and invalid-file rejection\n",checks);
}
