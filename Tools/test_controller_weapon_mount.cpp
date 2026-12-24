#include "../ThirdParty/3Dmigoto/DirectX11/ControllerWeaponMount.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandCalibration.h"
#include <cstdlib>
#include <limits>
static unsigned checks=0;
static void require(bool value){++checks;if(!value)std::abort();}
static void close(float a,float b){require(std::isfinite(a)&&std::fabs(a-b)<.00008f);}
// The runner enters its build directory. Avoid creating files at the drive root.
static FILE* temporary(){
    FILE* f=nullptr;
    require(!fopen_s(&f,"controller-mount-test.tmp","w+bxD")&&f);
    return f;
}
static void turn(unsigned axis,float angle,float out[12]){
    std::memset(out,0,48);out[0]=out[5]=out[10]=1;
    const unsigned a=(axis+1)%3,b=(axis+2)%3;
    out[a*4+a]=out[b*4+b]=std::cos(angle);out[a*4+b]=-std::sin(angle);out[b*4+a]=std::sin(angle);
}
int main(int argc,char** argv){
    using namespace NativeVisualReplay;using namespace ControllerWeaponMount;
    for(bool left:{false,true})for(float scale:{.75f,1.f,1.25f}){
        float m[12],palm[12],eyes[2][3]{};
        turn(0,0,m);turn(0,0,palm);
        m[0]=left?-scale:scale;m[5]=m[10]=scale;
        m[11]=.35f*scale;
        const int eye=left?0:1;
        eyes[eye][0]=m[0]*(-.0019f+.0002f*.383f/.206f);
        eyes[eye][1]=scale*(.1007f-.0026f*.383f/.206f);
        require(RevolverIronsAligned(m,palm,eyes));
        eyes[eye][0]+=.03f;
        require(!RevolverIronsAligned(m,palm,eyes));
        eyes[eye][0]-=.03f;eyes[eye][2]=.6f;
        require(!RevolverIronsAligned(m,palm,eyes));
        m[0]=0;require(!RevolverIronsAligned(m,palm,eyes));
    }
    require(argc==1||argc==3||argc==4);
    for(bool mirror:{false,true})for(float units:{.5f,1.f,2.f})
    for(float handSize:{.75f,1.f,1.25f})for(float gunSize:{.75f,1.f,1.25f}){
        float native[12],barrel[12],support[12],gun[12],hand[12],expected[12];
        turn(1,.2f,native);turn(2,-.72f,barrel);turn(0,.54f,support);
        native[3]=.08f;native[7]=-.12f;native[11]=.25f;
        barrel[3]=-.21f;barrel[7]=-.09f;barrel[11]=.44f;
        const float rot[]={support[0],support[1],support[2],support[4],support[5],support[6],support[8],support[9],support[10]};
        require(FromBarrelPose(barrel,native,rot,units,gunSize,gun,mirror));
        require(FromBarrelPose(barrel,native,rot,units,handSize,expected,mirror));
        std::memcpy(hand,gun,sizeof(hand));
        ResizeAtPalm(hand,native[3],native[7],native[11],handSize/gunSize);
        for(int i=0;i<12;++i)close(hand[i],expected[i]);
    }
    // The gun and fist animations have different bind poses. Compare the
    // rendered anatomical anchors, not the numbers in two slider groups.
    for(bool left:{false,true})for(float units:{.8f,1.f,1.4f}){
        float palm[12],aim[12],held[12],fist[12];
        turn(2,.37f,palm);turn(0,-.45f,aim);
        turn(1,.13f,held);turn(2,-.39f,fist);
        ReflectLocalX(held);ReflectLocalX(fist);
        palm[3]=left?-.18f:.18f;palm[7]=-.26f;palm[11]=-.48f;
        held[3]=.14f;held[7]=-.15f;held[11]=.32f;
        fist[3]=.09f;fist[7]=-.24f;fist[11]=.21f;
        auto gun=SharedWeaponCalibration::Defaults();
        gun.rotation[0]=-23.f*ControllerGripCalibration::Pi/180.f;
        require(gun.Rebuild());
        ControllerGripCalibration::Offset fit;
        require(EmptyHandFromGun(palm,aim,held,gun,left,fit));
        float barrel[12],adjusted[12],gunParent[12],hand[12],freeParent[12],a[12],b[12];
        require(AtGripPoint(aim,palm,barrel)&&gun.Apply(barrel,adjusted));
        float open[12],freeEdit[12],heldEdit[12];
        require(OpenPalmBase(palm,aim,gun,open));
        ControllerGripCalibration::Offset edit;
        edit.rotation[0]=-23.f*ControllerGripCalibration::Pi/180.f;
        edit.position[2]=.02f;
        require(edit.Rebuild()&&HandCalibration::Apply(palm,open,edit,freeEdit)
            &&HandCalibration::Apply(palm,adjusted,edit,heldEdit));
        for(int i=0;i<12;++i){
            if(i%4==3)close(freeEdit[i],heldEdit[i]);
            else close(open[i],palm[i]);
        }
        ControllerGripCalibration::Offset solved;
        require(HandCalibration::Solve(palm,open,freeEdit,solved));
        for(int i=0;i<12;++i)close(solved.local[i],edit.local[i]);
        require(FromBarrelPose(adjusted,held,nullptr,units,1.f,gunParent,left));
        float matched[12];
        require(MatchedOpenPalm(palm,aim,held,gun,left,matched));
        require(fit.Apply(palm,hand)&&ControllerHandMount::HeadParent(matched,fist,units,1.f,freeParent,left));
        for(int i=0;i<12;++i)close(matched[i],hand[i]);
        MountMultiply(gunParent,held,a);MountMultiply(freeParent,fist,b);
        for(int i=0;i<12;++i)close(a[i],b[i]);
        // Solve from either visible pose. The same rigid edit must preserve
        // the anatomical match across holster, handedness, scale and reload.
        for(bool armed:{false,true}){
            HandCalibration::Fit saved[2],loaded[2];
            auto& savedEdit=saved[left?0:1].edit;
            saved[left?1:0].defaults=true;
            saved[left?1:0].frame=armed?HandCalibration::Frame::Grip:HandCalibration::Frame::XRGrip;
            ControllerGripCalibration::Offset gesture;
            require(gesture.Adjust(false,0,-.032f)&&gesture.Adjust(false,2,.018f)
                &&gesture.Adjust(true,0,-.40142573f)&&gesture.Adjust(true,1,.12f)
                &&gesture.Adjust(true,2,-.31f));
            float target[12],inverse[12],delta[12],after[12],empty[12];
            require(MountInverse(palm,inverse));
            MountMultiply(palm,gesture.local,delta);MountMultiply(delta,inverse,delta);
            const auto base=armed?adjusted:hand;
            MountMultiply(delta,base,target);
            require(HandCalibration::Solve(palm,base,target,savedEdit));
            FILE* file=temporary();require(HandCalibration::Write(file,saved));rewind(file);
            require(HandCalibration::Read(file,loaded));fclose(file);
            const auto& restored=loaded[left?0:1].edit;
            require(!loaded[left?0:1].defaults&&loaded[left?1:0].defaults);
            require(!HandCalibration::Changed(loaded[left?1:0].edit));
            require(loaded[left?1:0].frame==saved[left?1:0].frame);
            require(loaded[left?0:1].frame==HandCalibration::Frame::Palm);
            require(HandCalibration::Apply(palm,adjusted,restored,after));
            require(HandCalibration::Apply(palm,hand,restored,empty));
            for(int i=0;i<12;++i){
                close(gesture.local[i],restored.local[i]);
                close((armed?after:empty)[i],target[i]);
            }
            require(FromBarrelPose(after,held,nullptr,units,1.f,gunParent,left));
            require(ControllerHandMount::HeadParent(empty,fist,units,1.f,freeParent,left));
            MountMultiply(gunParent,held,a);MountMultiply(freeParent,fist,b);
            for(int i=0;i<12;++i)close(a[i],b[i]);
            for(unsigned r=0;r<3;++r)close(gunParent[4*r+2],after[4*r+2]*(r==2?units:-units));
            float legacy[12];require(PoseCorrection(barrel,after,units,legacy));
        }
        float invalid[12]={};
        require(!HandCalibration::Solve(invalid,adjusted,hand,fit));
        FILE* broken=temporary();
        fputs("METRO_HAND_FIT 1 3\nMETRO_HANDPALM 2\n0 0 0 0 0 0\n0 nan 0 0 0 0\n",broken);
        rewind(broken);HandCalibration::Fit unchanged[2];
        require(!HandCalibration::Read(broken,unchanged)&&!unchanged[0].defaults);fclose(broken);
        require(!EmptyHandFromGun(palm,aim,invalid,gun,left,fit));
        require(!EmptyHandFromGun(invalid,aim,held,gun,left,fit));
        require(!EmptyHandFromGun(palm,invalid,held,gun,left,fit));
    }
    {
        const float grip[] = {.14f, -.22f, -.51f};
        const float near[] = {.16f, -.20f, -.49f};
        const float sideways[] = {.193f, -.22f, -.51f};
        const float expanded[] = {.215f, -.22f, -.51f};
        const float outside[] = {.225f, -.22f, -.51f};
        const float ahead[] = {.14f, -.22f, -.62f};
        require(SupportContact(near, grip) && SupportContact(sideways, grip));
        require(SupportContact(expanded, grip));
        float primary[12]={}, support[12]={};
        primary[3]=.13f; support[3]=.035f;
        require(AdjacentPalms(primary,support) && AdjacentPalms(support,primary));
        support[7]=.09f;
        require(!AdjacentPalms(primary,support));
        support[7]=std::numeric_limits<float>::quiet_NaN();
        require(!AdjacentPalms(primary,support));
        require(!SupportContact(outside, grip) && !SupportContact(ahead, grip));
        float idle[12], next[12];
        turn(1, .6f, idle);
        std::memcpy(next, idle, 48);
        next[7] += .001f;
        require(SupportPoseSettled(idle, next));
        next[7] += .012f;
        require(!SupportPoseSettled(idle, next));
        turn(1, .8f, next);
        require(!SupportPoseSettled(idle, next));
    }
    const char* nativeFile=argc>=3?argv[1]:"Tools/fixtures/weapon_native_palms_20261015.bin";
    const char* runtimeFile=argc>=3?argv[2]:"Tools/fixtures/runtime_attachment_components_20261012.bin";
    FILE* f=nullptr;require(!fopen_s(&f,nativeFile,"rb")&&f);
    unsigned count=0;require(std::fread(&count,4,1,f)==1&&count==3);
    float native[3][12];require(std::fread(native,sizeof(native),1,f)==1);std::fclose(f);
    require(!fopen_s(&f,runtimeFile,"rb")&&f);require(std::fread(&count,4,1,f)==1&&count<4096&&count);
    unsigned poses=0,cases=0;
    for(unsigned i=0;i<count;++i){
        unsigned kind;float component[12];require(std::fread(&kind,4,1,f)==1&&std::fread(component,48,1,f)==1);
        if(kind!=unsigned(ControllerGripPose::Space::Aim))continue;
        ++poses;
        // A controller whose driver lacks HandModel still supplies a named
        // grip. Neither that grip's axes nor a translated ray origin may turn
        // the gun or move its attachment away from the chosen grasp point.
        float grip[12],combined[12];turn(1,.73f,grip);grip[3]=.17f;grip[7]=-.28f;grip[11]=-.39f;
        require(AtGripPoint(component,grip,combined));
        for(unsigned r=0;r<3;++r){close(combined[r*4+3],grip[r*4+3]);for(unsigned c=0;c<3;++c)close(combined[r*4+c],component[r*4+c]);}
        for(unsigned gun=0;gun<3;++gun)for(unsigned axis=0;axis<3;++axis)for(int step=-6;step<=6;++step){
            float raw[12],secondary[12],palm[12];turn(axis,step*.43f,raw);turn((axis+1)%3,.37f,secondary);
            raw[3]=.21f;raw[7]=-.19f;raw[11]=-.47f;
            float noncommuting[12];MountMultiply(raw,secondary,noncommuting);MountMultiply(noncommuting,component,palm);
            SharedWeaponCalibration::Offset offset;require(offset.Adjust(false,0,.021f)&&offset.Adjust(false,1,-.013f));
            require(offset.Adjust(true,0,.31f)&&offset.Adjust(true,1,-.23f)&&offset.Adjust(true,2,.17f));
            float adjusted[12];require(offset.Apply(palm,adjusted));
            for(float units:{.7f,1.f,1.6f})for(float scale:{.8f,1.f,1.3f})for(unsigned supported=0;supported<2;++supported){
                float support[12];turn((axis+2)%3,supported?.47f:0.f,support);
                const float q[9]={support[0],support[1],support[2],support[4],support[5],support[6],support[8],support[9],support[10]};
                float result[12],placed[12];require(FromBarrelPose(adjusted,native[gun],q,units,scale,result));
                MountMultiply(result,native[gun],placed);
                const float contacts[6][3]={{.02f,-.03f,.20f},{0,0,-.10f},{.15f,0,.20f},
                    {0,.15f,.20f},{0,0,.50f},{0,0,.04f}};
                for(unsigned contact=0;contact<6;++contact){
                    float point[3];
                    for(unsigned r=0;r<3;++r){
                        point[r]=placed[r*4+3];
                        for(unsigned c=0;c<3;++c)point[r]+=result[r*4+c]*contacts[contact][c]/scale;
                    }
                    bool inside=false;require(SupportContains(result,native[gun],point,units,inside));
                    require(inside==(contact==0));
                }
                for(unsigned r=0;r<3;++r){
                    close(placed[r*4+3],(r==2?-units:units)*adjusted[r*4+3]);
                    for(unsigned c=0;c<3;++c){
                        float expected=0;
                        for(unsigned k=0;k<3;++k)expected+=q[r*3+k]*(k==2?-1.f:1.f)*adjusted[k*4+c]*(c==2?-1.f:1.f)*units*scale;
                        close(result[r*4+c],expected);
                    }
                }
                // Regression: changing the gun's native wrist rotation must
                // not turn its barrel. The former palm-to-palm map fails this
                // on the three actual game fixtures above.
                float other[12];require(FromBarrelPose(adjusted,native[(gun+1)%3],q,units,scale,other));
                for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)close(result[r*4+c],other[r*4+c]);
                float animated[12];std::memcpy(animated,native[gun],48);
                for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)animated[r*4+c]=noncommuting[r*4+c];
                require(FromBarrelPose(adjusted,animated,q,units,scale,other));
                for(unsigned k=0;k<12;++k)close(result[k],other[k]);
                if(units==1.f&&scale==1.f&&!supported){
                    float mirrored[12],mirroredPalm[12];
                    require(FromBarrelPose(adjusted,native[gun],q,units,scale,mirrored,true));
                    require(ReversesWinding(mirrored)&&!ReversesWinding(result));
                    MountMultiply(mirrored,native[gun],mirroredPalm);
                    for(unsigned r=0;r<3;++r){
                        close(mirroredPalm[r*4+3],placed[r*4+3]);
                        close(mirrored[r*4],-result[r*4]);
                        close(mirrored[r*4+1],result[r*4+1]);
                        close(mirrored[r*4+2],result[r*4+2]);
                    }
                    const float eye[3]={-.032f,.001f,-.002f};
                    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
                    float inEye[12],inverse[12],submitted[12],acceptedHand[12];
                    require(InFirstEyeChart(result,eye,inEye));
                    require(MountInverse(noncommuting,inverse));MountMultiply(inverse,inEye,submitted);
                    require(ComposeHeadCenteredMount(result,noncommuting,eye,identity,acceptedHand));
                    for(unsigned k=0;k<12;++k)close(submitted[k],acceptedHand[k]);
                }
                ++cases;
            }
            float correction[12];require(LocalCorrection(palm,offset,1.f,correction));
            // An arbitrary palm-local point must receive the same local trim
            // in either chart, independent of controller rotation or weapon.
            const float point[3]={.031f,-.027f,.043f};float before[3],after[3],expected[3],local[3];
            for(unsigned r=0;r<3;++r){
                before[r]=(r==2?-1.f:1.f)*(palm[r*4]*point[0]+palm[r*4+1]*point[1]+palm[r*4+2]*point[2]+palm[r*4+3]);
                local[r]=offset.local[r*4]*point[0]+offset.local[r*4+1]*point[1]+offset.local[r*4+2]*point[2]+offset.local[r*4+3];
            }
            for(unsigned r=0;r<3;++r){
                after[r]=correction[r*4]*before[0]+correction[r*4+1]*before[1]+correction[r*4+2]*before[2]+correction[r*4+3];
                expected[r]=(r==2?-1.f:1.f)*(palm[r*4]*local[0]+palm[r*4+1]*local[1]+palm[r*4+2]*local[2]+palm[r*4+3]);close(after[r],expected[r]);
            }
        }
    }
    fclose(f);require(poses>0);
    SharedWeaponCalibration::State state;
    for(float yaw : {-1.57079632679f,-.4f,.6f,1.57079632679f}){
        SharedWeaponCalibration::Offset known,base,matched;
        known.position[0]=.031f;known.position[1]=-.075f;known.position[2]=.021f;
        known.rotation[0]=.29f;known.rotation[1]=yaw;known.rotation[2]=-.19f;
        base.rotation[0]=-.29f;base.rotation[1]=.42f;base.rotation[2]=.10f;
        require(known.Rebuild()&&base.Rebuild());
        float reference[12],reconstructed[12];
        require(known.Apply(base.local,reference));
        require(SharedWeaponCalibration::MatchPose(base.local,reference,matched));
        require(matched.Apply(base.local,reconstructed));
        for(unsigned i=0;i<12;++i)close(reference[i],reconstructed[i]);
        reference[3]+=2.f;
        require(!SharedWeaponCalibration::MatchPose(base.local,reference,matched));
    }
    // Keep the December 12 factory fit separate from a saved user profile.
    const float position[]={-.0152374804f,-.038800329f,-.0297656953f};
    const float rotation[]={-.708862007f,-.0919958502f,.329184681f};
    require(!std::memcmp(state.preview.position,position,sizeof(position)));
    require(!std::memcmp(state.preview.rotation,rotation,sizeof(rotation)));
    if(argc==4){
        FILE* approved=nullptr;require(!fopen_s(&approved,argv[3],"r")&&approved);
        SharedWeaponCalibration::State legacy;require(legacy.Load(approved));fclose(approved);
        SharedWeaponCalibration::Offset saved;
        saved.rotation[0]=-.0942477509f;require(saved.Rebuild());
        require(!std::memcmp(legacy.preview.position,saved.position,sizeof(saved.position)));
        require(!std::memcmp(legacy.preview.rotation,saved.rotation,sizeof(saved.rotation)));
        require(!std::memcmp(legacy.preview.local,saved.local,sizeof(saved.local)));
        require(!std::memcmp(legacy.committed.local,saved.local,sizeof(saved.local)));
    }
    for(unsigned k=0;k<12;++k)close(state.preview.local[k],state.committed.local[k]);
    require(state.preview.Adjust(false,2,.037f)&&state.preview.Adjust(true,2,.29f));
    f=temporary();require(state.Save(f));rewind(f);SharedWeaponCalibration::State read;require(read.Load(f));fclose(f);
    close(read.preview.position[2],position[2]+.037f);close(read.preview.rotation[2],rotation[2]+.29f);
    close(read.preview.rotation[0],state.preview.rotation[0]);
    // An existing absolute saved correction must not receive the default again.
    f=temporary();fputs("METRO_WEAPONAIM 1\n0 0 0 0 0 0\n",f);rewind(f);
    SharedWeaponCalibration::State savedIdentity;require(savedIdentity.Load(f));fclose(f);
    close(savedIdentity.preview.rotation[0],0.f);close(savedIdentity.committed.rotation[0],0.f);
    const char* invalid[]={"v4 6273 0 0 0 0 0 0 0 0", "METRO_HANDPALM 2\n0 0 0 0 0 0", "METRO_WEAPONPALM 1\n0 0 0 0 0 0", "METRO_WEAPONAIM 2\n0 0 0 0 0 0",
        "METRO_WEAPONAIM 1\n0 0 0 0 0", "METRO_WEAPONAIM 1\n0 0 0 0 0 0\njunk", "METRO_WEAPONAIM 1\n0 nan 0 0 0 0",
        "METRO_WEAPONAIM 1\n.76 0 0 0 0 0", "METRO_WEAPONAIM 1\n0 0 0 0 0 3.2"};
    for(const auto* bad:invalid){f=temporary();fputs(bad,f);rewind(f);require(!read.Load(f));fclose(f);close(read.preview.position[2],position[2]+.037f);}
    float bad[12]={},out[12];for(float& v:out)v=9.f;
    require(!FromBarrelPose(bad,native[0],nullptr,1.f,1.f,out));for(float v:out)require(v==9.f);
    require(!FromBarrelPose(native[0],native[0],nullptr,1.f,1.f,nullptr));
    std::printf("PASS: %u runtime aim fixtures, %u weapon-independent barrel/support/scale cases, %u checks\n",poses,cases,checks);
}
