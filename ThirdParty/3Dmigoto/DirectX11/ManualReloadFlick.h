#pragma once
#include "ManualReloadOpening.h"
#include "NativeVisualMount.h"

// Flick sensing reads cached tracking-space controller poses. Head turns and
// game-stick turns cannot produce wrist motion. Closure replays the recorded
// native hinge curve, preserving the existing ammo/fire interlock.
namespace ManualReloadFlick {
using namespace NativeVisualReplay;
using ManualReloadOpening::ClosingFraction;
inline unsigned Duration(bool isRevolver){return ManualReloadOpening::ClosingDuration(isRevolver);}
// Receiver hinge rotation is authored in the native head chart. Converting
// that chart to tracking reflects Z; angular vectors acquire the additional
// determinant sign. The closing axis is therefore +R*axis after reflection.
inline bool ReceiverAxis(const float trackingHead[12],const float headReceiver[12],unsigned column,float out[3]){
    if(!out||!MountFinite(trackingHead,12)||!MountFinite(headReceiver,12))return false;
    const float local[]={headReceiver[column],headReceiver[4+column],-headReceiver[8+column]};
    float length=0;for(unsigned r=0;r<3;++r){out[r]=trackingHead[r*4]*local[0]+trackingHead[r*4+1]*local[1]+trackingHead[r*4+2]*local[2];length+=out[r]*out[r];}
    if(!std::isfinite(length)||length<.000001f)return false;
    length=std::sqrt(length);for(unsigned i=0;i<3;++i)out[i]/=length;return true;
}
inline bool ClosingAxis(const float trackingHead[12],const float headReceiver[12],bool isRevolver,float out[3]){
    return ReceiverAxis(trackingHead,headReceiver,isRevolver?2u:0u,out);
}
inline bool UpwardPitchAxis(const float trackingHead[12],const float headReceiver[12],float out[3]){
    float muzzle[3];
    if(!out||!ReceiverAxis(trackingHead,headReceiver,2,muzzle))return false;
    // Muzzle crossed with up measures elevation independently of gun roll.
    out[0]=-muzzle[2];out[1]=0;out[2]=muzzle[0];
    return true;
}
// Track translation separately from rotation. A cylinder accepts a rightward
// sweep and the Duplet accepts an upward lift, each followed by braking.
// Distances are tracking-space metres. Freeze the direction at acquisition.
class LinearStroke {
    float previous_[3]={},axis_[3]={},travel_=0,peak_=0;
    std::uint64_t sampled_=0,quiet_=0,began_=0;
    bool seeded_=false,armed_=false,stroke_=false;
public:
    void Reset(){*this=LinearStroke{};}
    bool Update(std::uint64_t now,const float pose[12],const float direction[3],bool upward){
        const auto dt=now>=sampled_?now-sampled_:0;
        if(!direction||!MountFinite(direction,3)){Reset();return false;}
        if(!seeded_||dt>50||now<sampled_){
            const bool fresh=!seeded_;Reset();seeded_=true;armed_=upward&&fresh;sampled_=quiet_=now;
            for(unsigned i=0;i<3;++i)previous_[i]=pose[i*4+3];
            return false;
        }
        if(!dt)return false;
        float delta[3],length=0,along=0;
        for(unsigned i=0;i<3;++i){delta[i]=pose[i*4+3]-previous_[i];previous_[i]=pose[i*4+3];length+=delta[i]*delta[i];along+=delta[i]*(stroke_?axis_[i]:direction[i]);}
        sampled_=now;const float speed=std::sqrt(length)*1000.f/float(dt),closingSpeed=along*1000.f/float(dt);
        if(speed>6.f){armed_=stroke_=false;quiet_=now;return false;}
        if(!armed_){if(speed>.15f)quiet_=now;else if(now-quiet_>=80)armed_=true;return false;}
        if(!stroke_){
            if(closingSpeed>=.6f){stroke_=true;began_=now;travel_=along;peak_=closingSpeed;std::memcpy(axis_,direction,sizeof(axis_));}
            return false;
        }
        if(now-began_>250){armed_=stroke_=false;quiet_=now;return false;}
        if(closingSpeed<-.25f){
            if(upward&&travel_>=.045f){Reset();return true;}
            armed_=stroke_=false;quiet_=now;return false;
        }
        travel_+=along;peak_=(std::max)(peak_,closingSpeed);
        if(travel_>=(upward?.045f:.06f)&&(closingSpeed<.2f||closingSpeed<peak_*.45f)){Reset();return true;}
        return false;
    }
};
class Gesture {
    float previous_[9]={},travel_=0,peak_=0,from_=0;
    float approach_=0;
    std::uint64_t sampled_=0,quietAt_=0,began_=0,closingAt_=0;
    std::uint64_t approachAt_=0;
    unsigned frame_=~0u;
    bool seeded_=false,armed_=false,stroke_=false,closing_=false;
    LinearStroke linear_;
    void ForgetStroke(){travel_=peak_=approach_=0;stroke_=false;began_=approachAt_=0;}
public:
    bool Closing()const{return closing_;}
    void Reset(){*this=Gesture{};}
    float Update(bool allowed,bool isRevolver,std::uint64_t now,unsigned frame,const float trackingController[12],
        const float closingAxis[3],float angle,float usable,const float receiverRight[3]=nullptr,
        bool mechanismHeld=false,const float upwardPitch[3]=nullptr){
        if(!allowed||!trackingController||!closingAxis||!MountFinite(trackingController,12)
            ||!MountFinite(closingAxis,3)||!std::isfinite(angle)||angle<0){Reset();return angle;}
        if(frame_==frame)return closing_?from_*ClosingFraction(isRevolver,now>=closingAt_?now-closingAt_:0):angle;
        // Keep the latest pose while the support hand holds the Duplet open.
        // Releasing it transfers the next motion sample straight to the flick.
        if(!isRevolver&&mechanismHeld)Reset();
        frame_=frame;
        if(closing_){
            const auto elapsed=now>=closingAt_?now-closingAt_:0;
            angle=from_*ClosingFraction(isRevolver,elapsed);
            if(elapsed>=Duration(isRevolver)){closing_=false;seeded_=armed_=false;ForgetStroke();linear_.Reset();}
            return angle;
        }
        const float minimumAngle=isRevolver?usable:.08f;
        if(angle>=minimumAngle){
            constexpr float up[]={0,1,0};
            if(linear_.Update(now,trackingController,isRevolver?receiverRight:up,!isRevolver)){
                closing_=true;closingAt_=now;from_=angle;armed_=false;ForgetStroke();return angle;
            }
        }else linear_.Reset();
        float current[9];for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)current[r*3+c]=trackingController[r*4+c];
        const auto dt=now>=sampled_?now-sampled_:0;
        if(!seeded_||dt>50||now<sampled_||angle<minimumAngle){
            armed_=!isRevolver&&!seeded_&&angle>=minimumAngle;
            std::memcpy(previous_,current,sizeof(current));sampled_=quietAt_=now;seeded_=angle>=minimumAngle;
            ForgetStroke();return angle;
        }
        if(!dt)return angle;
        float delta[9];for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){delta[r*3+c]=0;for(unsigned k=0;k<3;++k)delta[r*3+c]+=current[r*3+k]*previous_[c*3+k];}
        std::memcpy(previous_,current,sizeof(current));sampled_=now;
        const float cosine=(std::max)(-1.f,(std::min)(1.f,(delta[0]+delta[4]+delta[8]-1)*.5f));
        const float step=std::acos(cosine),speed=step*1000.f/float(dt);
        if(!std::isfinite(speed)||speed>16.f){armed_=false;quietAt_=now;ForgetStroke();return angle;}
        const float skew[]={delta[7]-delta[5],delta[2]-delta[6],delta[3]-delta[1]};
        const float length=std::sqrt(skew[0]*skew[0]+skew[1]*skew[1]+skew[2]*skew[2]);
        const auto project=[&](const float axis[3]){
            return (skew[0]*axis[0]+skew[1]*axis[1]+skew[2]*axis[2])/length;
        };
        float along=0;
        if(length>.00001f){
            along=project(closingAxis);
            if(!isRevolver&&upwardPitch)along=(std::max)(along,project(upwardPitch));
        }
        // Measure the rotation that would close this hinge. A real wrist
        // snap can include pitch, yaw and roll in the same stroke.
        const float closingSpeed=speed*along;
        // A short Duplet snap can still have enough hinge rotation to
        // close it. Keep the revolver's existing roll thresholds.
        const float onsetSpeed=isRevolver?2.5f:1.5f;
        const float closingTravel=isRevolver?.24f:.12f;
        if(!armed_){if(speed>.8f)quietAt_=now;else if(now-quietAt_>=80)armed_=true;return angle;}
        if(!stroke_){
            // The onset can straddle two samples. Keep the short directional
            // approach so the speed gate does not discard part of the stroke.
            if(closingSpeed<=1.2f||now-approachAt_>35){
                approach_=0;
                approachAt_=now;
            }
            if(closingSpeed>1.2f)approach_+=step*along;
            if(closingSpeed>=onsetSpeed){stroke_=true;began_=now;travel_=approach_;peak_=closingSpeed;}
            return angle;
        }
        if(now-began_>220){armed_=false;quietAt_=now;ForgetStroke();return angle;}
        if(closingSpeed< -1.2f){
            if(!isRevolver&&travel_>=closingTravel){closing_=true;closingAt_=now;from_=angle;}
            armed_=false;quietAt_=now;ForgetStroke();return angle;
        }
        travel_+=step*along;peak_=(std::max)(peak_,closingSpeed);
        if(travel_>=closingTravel&&(closingSpeed<1.2f||closingSpeed<peak_*.45f)){
            closing_=true;closingAt_=now;from_=angle;armed_=false;ForgetStroke();return angle;
        }
        return angle;
    }
};
}
