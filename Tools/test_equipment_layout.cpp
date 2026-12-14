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
namespace VRMenu {
static bool leftHanded=false;
bool LeftHandedActive(){return leftHanded;}
}
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayoutStorage.inl"
using namespace EquipmentLayout;
using namespace NativeVisualReplay;
static unsigned checks=0;
static void sameImpl(unsigned line,const float* a,const float* b,unsigned n=12){
    for(unsigned i=0;i<n;++i){
        if(std::abs(a[i]-b[i])>=.00002f){std::fprintf(stderr,"Layout mismatch at line %u component %u: %.9g != %.9g\n",line,i,a[i],b[i]);std::abort();}
        ++checks;
    }
}
#define same(...) sameImpl(__LINE__,__VA_ARGS__)
static EquipmentBody::Frame body(float angle=0){return {{.3f,1.6f,-.1f},std::cos(angle),std::sin(angle),17,true};}
static void controller(float a,float b,float m[12]){
    const float x[12]={1,0,0,.25f,0,std::cos(b),-std::sin(b),1.25f,0,std::sin(b),std::cos(b),-.3f};
    const float y[12]={std::cos(a),0,std::sin(a),0,0,1,0,0,-std::sin(a),0,std::cos(a),0};
    MountMultiply(y,x,m);
}
int main(int argc,char** argv){
    Layout saved,preview;
    // V4 body / V3 size files predate the pouch. Preserve every saved field
    // exactly and default only the appended item; never reinterpret row counts.
    {
        Layout custom=saved;custom.mounts[MeleeKnife][3]+=.017f;
        custom.targets[Filter]=RightArm;custom.arms[Filter].local.m[7]-=.011f;
        FILE* old=nullptr;assert(!tmpfile_s(&old)&&old);fputs("METRO_BODY_LAYOUT 4\n",old);
        for(unsigned i=0;i<MeleeLayoutCount;++i){fprintf(old,"%u",i);
            for(float v:custom.mounts[i])fprintf(old," %.9g",v);
            fprintf(old," %u %u",custom.targets[i],custom.arms[i].segment);
            for(float v:custom.arms[i].local.m)fprintf(old," %.9g",v);fputs("\n",old);}
        rewind(old);Layout migrated;assert(Read(old,migrated));fclose(old);
        assert(!memcmp(custom.mounts,migrated.mounts,MeleeLayoutCount*12*sizeof(float)));
        assert(!memcmp(custom.targets,migrated.targets,MeleeLayoutCount*sizeof(unsigned)));
        assert(!memcmp(custom.arms,migrated.arms,MeleeLayoutCount*sizeof(ArmEquipment::Placement)));
        assert(!memcmp(saved.mounts[AmmoPouch],migrated.mounts[AmmoPouch],12*sizeof(float)));
        assert(!tmpfile_s(&old)&&old);fputs("METRO_GRAB_SIZES 3\n",old);
        EquipmentGrab::Settings customSizes;customSizes.scale[MeleeKnife][2]=1.5f;
        for(unsigned i=0;i<MeleeLayoutCount;++i)fprintf(old,"%u %.9g %.9g %.9g\n",i,
            customSizes.scale[i][0],customSizes.scale[i][1],customSizes.scale[i][2]);
        rewind(old);EquipmentGrab::Settings migratedSizes;assert(EquipmentGrab::ReadSettings(old,migratedSizes));fclose(old);
        assert(!memcmp(&customSizes,&migratedSizes,sizeof(customSizes)));
        const auto b=EquipmentGrab::Base(AmmoPouch,1);assert(b.low[1]<0&&b.high[1]>0);
        float touching[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        assert(EquipmentGrab::Hit(AmmoPouch,touching,{.02f,.02f,.02f},1,migratedSizes));
        touching[3]=.5f;assert(!EquipmentGrab::Hit(AmmoPouch,touching,{.02f,.02f,.02f},1,migratedSizes));
    }
    // Independent recorded calibration is the authority for embedded defaults.
    assert(argc==4);FILE* recorded=nullptr;assert(!fopen_s(&recorded,argv[1],"r")&&recorded);
    Layout accepted;
    assert(Read(recorded,accepted));
    fclose(recorded);
    const Layout recordedLayout=accepted;
    // Only the chest filter was superseded on December 7. Use the same
    // independent calibration as test_embedded_body_defaults.py.
    const float approvedFilter[12]={
        .876204133f,.419760376f,-.236782253f,-.18628113f,
        -.429922462f,.902814627f,.00957620144f,-.340395808f,
        .217789724f,.0934081003f,.971514463f,.0130661093f};
    memcpy(accepted.mounts[Filter],approvedFilter,sizeof(approvedFilter));
    auto shipped=DefaultEquipmentLayout();
    ApplyRadioBackpackDefaults(shipped);
    for(unsigned i=0;i<Count;++i){
        assert(!memcmp(saved.mounts[i],accepted.mounts[i],sizeof(saved.mounts[i]))&&ValidMount(saved.mounts[i]));
        assert(shipped.targets[i]==accepted.targets[i]&&saved.arms[i].segment==accepted.arms[i].segment);
        assert(!memcmp(saved.arms[i].local.m,accepted.arms[i].local.m,sizeof(saved.arms[i].local.m)));
    }
    unsigned version=0;
    auto missing=LoadEquipmentLayout();same(saved.mounts[0],missing.mounts[0],Count*12);
    // Older custom layouts retain their five original poses; missing slots use new defaults.
    Layout oldExpected=saved;
    assert(!fopen_s(&recorded,argv[2],"r")&&recorded);
    assert(fscanf_s(recorded,"METRO_BODY_LAYOUT %u",&version)==1&&version==1);
    for(unsigned i=0;i<LegacyCount;++i){unsigned id=~0u;
        assert(fscanf_s(recorded," %u",&id)==1&&id==i);
        for(float& v:oldExpected.mounts[i])assert(fscanf_s(recorded," %f",&v)==1);
    }
    fclose(recorded);
    assert(CopyFileA(argv[2],"vr_equipment_layout.txt",FALSE));
    auto legacy=LoadEquipmentLayout();same(oldExpected.mounts[0],legacy.mounts[0],Count*12);
    FILE* migration=nullptr;assert(!fopen_s(&migration,"vr_throwable_layout.txt","w"));
    fputs("METRO_THROWABLE_LAYOUT 1\n0 -.3 -.4 .2\n1 .2 -.3 .1\n2 .3 -.2 .2\n3 .4 -.3 .3\n",migration);fclose(migration);
    legacy=LoadEquipmentLayout();same(oldExpected.mounts[0],legacy.mounts[0],LegacyCount*12);
    assert(legacy.mounts[Knife][3]==-.3f&&legacy.mounts[Incendiary][11]==.3f);
    assert(SaveEquipmentLayout(saved)); // Unified layouts take precedence over the legacy override.
    auto unified=LoadEquipmentLayout();same(saved.mounts[0],unified.mounts[0],Count*12);
    assert(DeleteFileA("vr_equipment_layout.txt"));
    legacy=LoadEquipmentLayout();assert(legacy.mounts[Knife][3]==-.3f);
    assert(DeleteFileA("vr_throwable_layout.txt"));
    // An accepted pre-v3 knife fit survives missing/v2 body files. Once the
    // unified file is saved, its explicit target and fit win over legacy data.
    auto knifeFit=ArmEquipment::DefaultKnifePlacement();knifeFit.local.m[3]+=.013f;
    assert(!fopen_s(&migration,"vr_knife_arm_mount.txt","w"));
    fprintf(migration,"METRO_ARM_KNIFE 1 %u",knifeFit.segment);
    for(float v:knifeFit.local.m)fprintf(migration," %.9g",double(v));
    fputs("\n",migration);fclose(migration);
    auto armLegacy=LoadEquipmentLayout();assert(armLegacy.targets[Knife]==LeftArm);
    same(armLegacy.arms[Knife].local.m,knifeFit.local.m);
    assert(CopyFileA(argv[3],"vr_equipment_layout.txt",FALSE));
    armLegacy=LoadEquipmentLayout();same(armLegacy.arms[Knife].local.m,knifeFit.local.m);
    // A v3 document explicitly owns its arm placement and must ignore legacy data.
    assert(CopyFileA(argv[1],"vr_equipment_layout.txt",FALSE));
    armLegacy=LoadEquipmentLayout();same(armLegacy.arms[Knife].local.m,saved.arms[Knife].local.m);
    armLegacy.targets[Knife]=RightArm;armLegacy.targets[Filter]=LeftArm;
    armLegacy.arms[Knife].local.m[3]-=.027f;
    assert(SaveEquipmentLayout(armLegacy));
    const auto armUnified=LoadEquipmentLayout();
    assert(armUnified.targets[Knife]==RightArm&&armUnified.targets[Filter]==LeftArm);
    same(armUnified.arms[Knife].local.m,armLegacy.arms[Knife].local.m);
    // This isolated storage fixture reads the original poses. Apply the
    // shared-body migration explicitly, as the release loader does.
    same(armUnified.mounts[0],recordedLayout.mounts[0],Count*12);
    auto migrated=armUnified;
    ApplyRadioBackpackDefaults(migrated);
    same(migrated.mounts[0],saved.mounts[0],Count*12);
    assert(DeleteFileA("vr_knife_arm_mount.txt")&&DeleteFileA("vr_equipment_layout.txt"));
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
    // Either controller may own any item. The other grip never saves or steals it.
    for(unsigned hand=0;hand<2;++hand)for(unsigned item=0;item<Count;++item){
        TwoHandDrag both;Layout original,held;
        float left[12],right[12];controller(.1f,.2f,left);controller(-.2f,.1f,right);
        const float* poses[2]={left,right};bool grips[2]={false,false},valid[2]={true,true};
        int hits[2]={int(item),int(item)};
        assert(both.Update(grips,valid,hits,f,poses,original,held)==-1);
        assert(both.WantsPickup(hand,true));grips[hand]=true;
        assert(both.Update(grips,valid,hits,f,poses,original,held)==-1&&both.Owner()==int(hand));
        float initial[12],inverse[12],offset[12];Pose(original,item,f,Anchor(item),initial);
        MountInverse(poses[hand],inverse);MountMultiply(inverse,initial,offset);
        grips[hand]=false;grips[1-hand]=true;
        assert(both.Update(grips,valid,hits,f,poses,original,held)==-1&&both.Owner()==int(hand));
        float* moving=hand?right:left;controller(.4f,-.3f,moving);moving[3]+=.12f;
        // Losing the unused hand does not invalidate the owner's pose.
        valid[1-hand]=false;
        assert(both.Update(grips,valid,hits,f,poses,original,held)==-1);
        float expected[12],actual[12];MountMultiply(moving,offset,expected);Pose(held,item,f,Anchor(item),actual);same(expected,actual);
        grips[hand]=true;
        assert(both.Update(grips,valid,hits,f,poses,original,held)==int(hand)&&both.Owner()==-1);
        for(unsigned other=0;other<Count;++other)if(other!=item)same(original.mounts[other],held.mounts[other]);
        assert(!both.WantsPickup(1-hand,true));
        // New release/press acquires again; losing owner tracking discards preview.
        grips[0]=grips[1]=false;valid[0]=valid[1]=true;
        both.Update(grips,valid,hits,f,poses,original,held);grips[hand]=true;
        both.Update(grips,valid,hits,f,poses,original,held);assert(both.Owner()==int(hand));
        valid[hand]=false;both.Update(grips,valid,hits,f,poses,original,held);
        assert(both.Owner()==-1);same(original.mounts[0],held.mounts[0],Count*12);
    }
    {TwoHandDrag both;Layout original,held;const float* poses[2]={c,c};
        bool grips[2]={true,true},valid[2]={true,true};int hits[2]={Knife,Grenade};
        both.Update(grips,valid,hits,f,poses,original,held);assert(both.Owner()==-1); // preheld
        grips[0]=grips[1]=false;both.Update(grips,valid,hits,f,poses,original,held);
        grips[0]=grips[1]=true;both.Update(grips,valid,hits,f,poses,original,held);assert(both.Owner()==0);
        both.Cancel(grips);assert(both.Owner()==-1&&!both.WantsPickup(0,true)&&!both.WantsPickup(1,true));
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
    assert(fscanf_s(header,"METRO_BODY_LAYOUT %u",&version)==1&&version==7);fclose(header);
    FILE* file=nullptr;fopen_s(&file,"vr_equipment_layout.txt","w");assert(file);fputs("METRO_BODY_LAYOUT 1\n0 nan",file);fclose(file);
    loaded=LoadEquipmentLayout();Layout defaults;same(defaults.mounts[0],loaded.mounts[0],Count*12);
    fopen_s(&file,"vr_equipment_layout.txt","w");assert(file);fputs("METRO_BODY_LAYOUT 2\n",file);
    for(unsigned i=0;i<ThrowableLayoutCount-1;++i){fprintf(file,"%u",i);for(float v:defaults.mounts[i])fprintf(file," %.9g",v);fputs("\n",file);}fclose(file);
    loaded=LoadEquipmentLayout();same(defaults.mounts[0],loaded.mounts[0],Count*12);
    VRMenu::leftHanded=true;
    auto left=LoadEquipmentLayout();assert(Valid(left));
    for(unsigned i=0;i<Count;++i){
        assert(std::abs(left.mounts[i][3]+defaults.mounts[i][3])<1e-6f);
        assert(left.mounts[i][7]==defaults.mounts[i][7]);
        const float depth=i==Lighter?Anchor(i).z:defaults.mounts[i][11];
        assert(left.mounts[i][11]==depth);
    }
    left.mounts[MeleeKnife][3]-=.05f;
    assert(SaveEquipmentLayout(left));
    loaded=LoadEquipmentLayout();same(left.mounts[0],loaded.mounts[0],Count*12);
    VRMenu::leftHanded=false;
    loaded=LoadEquipmentLayout();same(defaults.mounts[0],loaded.mounts[0],Count*12);
    static_assert(sizeof(EquipmentGrab::Settings)==EquipmentGrab::Count*3*sizeof(float),
        "Every equipment pickup needs three grab-size axes");
    static_assert(EquipmentGrab::Count==Revolver,"The revolver uses weapon holster grab geometry");
    EquipmentGrab::Settings sizes;sizes.scale[2][0]=1.75f;sizes.scale[3][2]=.5f;
    assert(SaveEquipmentGrabSettings(sizes));auto loadedSizes=LoadEquipmentGrabSettings();
    assert(!memcmp(&sizes,&loadedSizes,sizeof(sizes)));
    sizes.scale[4][1]=2.f;assert(SaveEquipmentGrabSettings(sizes));
    assert(GetFileAttributesA("vr_equipment_grab_sizes.bak")!=INVALID_FILE_ATTRIBUTES);
    fopen_s(&file,"vr_equipment_grab_sizes.txt","w");assert(file);fputs("METRO_GRAB_SIZES 1\n0 nan 1 1",file);fclose(file);
    loadedSizes=LoadEquipmentGrabSettings();EquipmentGrab::Settings defaultSizes;assert(!memcmp(&loadedSizes,&defaultSizes,sizeof(defaultSizes)));
    printf("PASS: %u component comparisons; rigid drag, torso change, ownership, cancellation, row rotation, atomic save/reload/backup and invalid-file rejection\n",checks);
}
