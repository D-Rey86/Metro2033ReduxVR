#pragma once
#include <cstdint>

namespace MetroHarness {
// Pure state machine: an issued toggle is NOT a successful action.
enum class Result { Idle, Pending, Passed, Refused, LostSafety, Timeout, Cancelled };
class ChargerCommand {
    uint64_t id_=0,started_=0,stableAt_=0,player_=0;
    bool desired_=false,issued_=false,stable_=false;
    Result result_=Result::Idle;
public:
    bool Begin(uint64_t id,bool desired,uint64_t now,bool safe,uint64_t player) {
        if(!id||id<=id_||result_==Result::Pending)return false;
        id_=id;desired_=desired;started_=now;player_=player;
        issued_=stable_=false;result_=safe&&player?Result::Pending:Result::Refused;
        return true;
    }
    bool Tick(uint64_t now,bool safe,uint64_t player,bool known,bool out) {
        if(result_!=Result::Pending)return false;
        if(!safe||!known||!player||player!=player_){result_=Result::LostSafety;return false;}
        if(now<started_||now-started_>=5000){result_=Result::Timeout;return false;}
        if(out==desired_){
            if(!stable_){stable_=true;stableAt_=now;}
            else if(now-stableAt_>=500)result_=Result::Passed;
            return false;
        }
        stable_=false;
        if(issued_)return false;
        issued_=true;return true;
    }
    void Cancel(){if(result_==Result::Pending)result_=Result::Cancelled;}
    void Refuse(){if(result_==Result::Pending)result_=Result::Refused;}
    uint64_t Id()const{return id_;}
    Result State()const{return result_;}
    bool Issued()const{return issued_;}
};
inline const char* Name(Result r){
    switch(r){case Result::Idle:return "idle";case Result::Pending:return "pending";
    case Result::Passed:return "passed";case Result::Refused:return "refused";
    case Result::LostSafety:return "lost_safety";case Result::Timeout:return "timeout";
    case Result::Cancelled:return "cancelled";}return "invalid";
}
}
