#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace metro_sim {
struct Input {
    unsigned buttons = 0; // A, application menu, grip, pad click
    float trigger = 0, x = 0, y = 0, grip = 0;
};
struct Pose { bool valid=false; float x=0,y=0,z=0,yaw=0,pitch=0,roll=0; };
class Control {
public:
    explicit Control(uint64_t session) : session_(session) {}
    bool Apply(const char* request, uint64_t now) {
        if (!request || strlen(request) > 240) return false;
        unsigned long long session = 0, sequence = 0;
        unsigned ttl = 0, buttons = 0;
        float trigger = 0, x = 0, y = 0, grip = 0;
        char extra = 0;
        if (!strncmp(request,"tracking ",9)) {
            unsigned valid=0;
            const int fields=sscanf_s(request,"tracking %llu %llu %u %u %c",
                &session,&sequence,&ttl,&valid,&extra,1u);
            if(fields!=4 || session!=session_ || sequence<=sequence_
                || ttl<1 || ttl>1000 || valid>1)return false;
            sequence_=sequence;trackingExpires_=now+ttl;trackingValid_=valid!=0;
            return true;
        }
        if (!strncmp(request,"pose6 ",6)) {
            float px=0,py=0,pz=0,yaw=0,pitch=0,roll=0;
            const int fields=sscanf_s(request,"pose6 %llu %llu %u %f %f %f %f %f %f %c",
                &session,&sequence,&ttl,&px,&py,&pz,&yaw,&pitch,&roll,&extra,1u);
            if(fields!=9||session!=session_||sequence<=sequence_||ttl<1||ttl>1000
                ||!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(pz)
                ||!std::isfinite(yaw)||!std::isfinite(pitch)||!std::isfinite(roll)
                ||std::fabs(px)>2||std::fabs(py)>2||std::fabs(pz)>2
                ||std::fabs(yaw)>3.141593f||std::fabs(pitch)>3.141593f||std::fabs(roll)>3.141593f)return false;
            sequence_=sequence;poseExpires_=now+ttl;pose_={true,px,py,pz,yaw,pitch,roll};return true;
        }
        if (!strncmp(request,"pose ",5)) {
            float px=0,py=0,pz=0,yaw=0;
            const int fields=sscanf_s(request,"pose %llu %llu %u %f %f %f %f %c",
                &session,&sequence,&ttl,&px,&py,&pz,&yaw,&extra,1u);
            if(fields!=7||session!=session_||sequence<=sequence_||ttl<1||ttl>1000
                ||!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(pz)||!std::isfinite(yaw)
                ||std::fabs(px)>2||std::fabs(py)>2||std::fabs(pz)>2||std::fabs(yaw)>3.141593f)return false;
            sequence_=sequence;poseExpires_=now+ttl;pose_={true,px,py,pz,yaw};return true;
        }
        const bool analog=!strncmp(request,"set-grip ",9);
        const int count=analog
            ?sscanf_s(request,"set-grip %llu %llu %u %u %f %f %f %f %c",
                &session,&sequence,&ttl,&buttons,&trigger,&x,&y,&grip,&extra,1u)
            :sscanf_s(request, "set %llu %llu %u %u %f %f %f %c",
                &session, &sequence, &ttl, &buttons, &trigger, &x, &y, &extra, 1u);
        if (count != (analog?8:7) || session != session_ || sequence <= sequence_ ||
            ttl < 1 || ttl > 1000 || buttons > 15 ||
            !std::isfinite(trigger) || !std::isfinite(x) || !std::isfinite(y) ||
            !std::isfinite(grip)||grip<0||grip>1||
            trigger < 0 || trigger > 1 || x < -1 || x > 1 || y < -1 || y > 1) return false;
        sequence_ = sequence;
        expires_ = now + ttl;
        input_ = {buttons, trigger, x, y, analog?grip:((buttons&4)?1.f:0.f)};
        return true;
    }
    Input Read(uint64_t now) const { return now < expires_ ? input_ : Input{}; }
    Pose ReadPose(uint64_t now) const { return now < poseExpires_ ? pose_ : Pose{}; }
    // Loss is leased independently of pose/input. An unattended simulator
    // always restores tracking within one second; ordinary fixtures stay valid.
    bool ReadTracking(uint64_t now) const { return now >= trackingExpires_ || trackingValid_; }
    uint64_t Session() const { return session_; }
    uint64_t Sequence() const { return sequence_; }
private:
    uint64_t session_, sequence_ = 0, expires_ = 0;
    Input input_{};
    uint64_t poseExpires_=0;
    Pose pose_{};
    uint64_t trackingExpires_=0;
    bool trackingValid_=true;
};
}
